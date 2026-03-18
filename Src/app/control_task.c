/**
 * @file control_task.c
 * @brief Control task - fault eval, FSM, actuator output.
 */

#include "app/app.h"
#include "actuators/tb6612.h"
#include "actuators/solenoids.h"
#include "actuators/drv8313.h"
#include "actuators/pressure_output.h"
#include "sensors/digital_sensors.h"
#include "comm/ecat_comm.h"
#include "platform/iwdg.h"
#include "app_config.h"
#include <string.h>

void app_control_task(void *pv)
{
    app_ctx_t *ctx = (app_ctx_t *)pv;
    if (!ctx) return;

    TickType_t last = xTaskGetTickCount();
    fault_inputs_t inputs_copy;

    for (;;) {
        ctx->tick_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        if (xSemaphoreTake(ctx->fault_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            memcpy(&inputs_copy, &ctx->fault_inputs, sizeof(fault_inputs_t));
            xSemaphoreGive(ctx->fault_mutex);
        }
        if (digital_sensors_e_stop_triggered())
            inputs_copy.e_stop_active = true;

        fault_evaluate(&ctx->fault_ctx, &inputs_copy, &ctx->fault_status, ctx->tick_ms);
        if (ctx->fault_status.fault_flags & 0x7FF)
            fsm_fault(&ctx->fsm_ctx, ctx->fault_status.fault_flags);

        comm_clear_param_error();

        fsm_cmd_t cmd = comm_get_cmd();
        if (!comm_get_ok(ctx->tick_ms))
            cmd = CMD_NONE;  /* Comm loss: ignore commands, fault will force FAULT state */
        else if (cmd == CMD_RESET_FAULT && inputs_copy.e_stop_active)
            cmd = CMD_NONE;
        else if (cmd == CMD_ENGAGE) {
            /* Block ENGAGE unless wall distance sensor says we're close enough */
            fsm_state_t s_pre = fsm_get_state(&ctx->fsm_ctx);
            if ((s_pre == FSM_STATE_READY || s_pre == FSM_STATE_PRIMING) &&
                (!inputs_copy.distance_sensor_ok ||
                 inputs_copy.wall_distance_mm > WALL_DISTANCE_ENGAGE_MAX_MM))
                cmd = CMD_NONE;
        }

        bool corner_signal = comm_get_corner_signal();
        fsm_tick(&ctx->fsm_ctx, cmd, ctx->tick_ms, inputs_copy.tape_present,
                 corner_signal);

        fsm_state_t s = fsm_get_state(&ctx->fsm_ctx);
        float force_target = comm_get_force_target_n();
        if (force_target <= 0.0f) force_target = FORCE_TARGET_N;
        bool force_reached = (s == FSM_STATE_ENGAGE &&
                              inputs_copy.contact_force_n >= force_target * FORCE_ENGAGE_OK_RATIO);
        comm_set_status(s, ctx->fault_status.fault_flags, force_reached);
        fsm_taping_substate_t taping_sub;
        fsm_end_substate_t end_sub;
        fsm_get_substate(&ctx->fsm_ctx, &taping_sub, &end_sub);

        if (s == FSM_STATE_FAULT) {
            tb6612_standby(true);
            solenoid_cutter(false);
            pressure_output_disable();
            drv8313_disable();
        } else if (s == FSM_STATE_END) {
            tb6612_standby(false);
            if (end_sub == FSM_END_CUT) {
                solenoid_cutter(true);
                pressure_output_disable();
                tb6612_set_drive(TB6612_DIR_STOP, 0.0f);
                drv8313_disable();
            } else if (end_sub == FSM_END_CLEANING) {
                solenoid_cutter(false);
                set_pressure(pid_compute(&ctx->pid_force, force_target, inputs_copy.contact_force_n));
                tb6612_set_drive(TB6612_DIR_CW, 30.0f);
                float flow_target = comm_get_flow_target_ml_min();
                if (flow_target <= 0.0f) flow_target = FLOW_TARGET_ML_MIN;
                float pump_duty;
                if (PUMP_CURRENT_SENSOR_AVAILABLE) {
                    float sp = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                    if (sp < 0.0f) sp = 0.0f;
                    pump_duty = pid_compute(&ctx->pid_current_pump, sp, inputs_copy.pump_motor_current_a);
                } else {
                    pump_duty = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                }
                if (pump_duty < 0.0f) pump_duty = 0.0f;
                if (pump_duty > 100.0f) pump_duty = 100.0f;
                drv8313_set_speed(pump_duty);
            } else {
                solenoid_cutter(false);
                pressure_output_disable();
                tb6612_set_drive(TB6612_DIR_CCW, 40.0f);
                drv8313_disable();
            }
        } else if (s == FSM_STATE_PRIMING) {
            tb6612_standby(false);
            tb6612_set_drive(TB6612_DIR_STOP, 0.0f);  /* No tape motor during priming */
            set_pressure(PRIMING_PRESSURE_NORMALIZED);
            solenoid_cutter(false);
            float flow_target = comm_get_flow_target_ml_min();
            if (flow_target <= 0.0f) flow_target = FLOW_TARGET_ML_MIN;
            float pump_duty;
            if (PUMP_CURRENT_SENSOR_AVAILABLE) {
                float sp = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                if (sp < 0.0f) sp = 0.0f;
                pump_duty = pid_compute(&ctx->pid_current_pump, sp, inputs_copy.pump_motor_current_a);
            } else {
                pump_duty = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
            }
            if (pump_duty < 0.0f) pump_duty = 0.0f;
            if (pump_duty > 100.0f) pump_duty = 100.0f;
            drv8313_set_speed(pump_duty);
        } else {
            tb6612_standby(false);
            if (s == FSM_STATE_TAPING) {
                /* Tape motor: speed_ref = robot_velocity + tension_trim, cascaded to current → duty */
                float robot_velocity = comm_get_speed_target_rpm();
                if (robot_velocity <= 0.0f)
                    robot_velocity = (taping_sub == FSM_TAPING_CORNER)
                        ? TAPE_SPEED_CORNER_RPM : TAPE_SPEED_TARGET_RPM;
                else if (taping_sub == FSM_TAPING_CORNER)
                    robot_velocity = (robot_velocity > TAPE_SPEED_CORNER_RPM)
                        ? TAPE_SPEED_CORNER_RPM : robot_velocity;
                /* Tension trim: low tension (slack) → reduce RPM; high tension → increase RPM */
                float tension_correction = 0.0f;
                if (inputs_copy.tension_loadcell_ok) {
                    tension_correction = pid_compute(&ctx->pid_tension, TAPE_TENSION_TARGET_N,
                                                     inputs_copy.tape_tension_n);
                }
                float speed_ref = robot_velocity - tension_correction;
                if (speed_ref < 0.0f) speed_ref = 0.0f;
                if (speed_ref > SPEED_PARAM_MAX_RPM) speed_ref = SPEED_PARAM_MAX_RPM;
                float current_setpoint = pid_compute(&ctx->pid_speed, speed_ref,
                                                    inputs_copy.tape_speed_rpm);
                float duty = pid_compute(&ctx->pid_current_tape, current_setpoint,
                                        inputs_copy.tape_motor_current_a);
                if (duty >= 0.0f)
                    tb6612_set_drive(TB6612_DIR_CW, duty > 100.0f ? 100.0f : duty);
                else
                    tb6612_set_drive(TB6612_DIR_CCW, (-duty) > 100.0f ? 100.0f : -duty);
                /* Pump: cascaded flow→current→duty, or single-loop flow→duty */
                float flow_target = comm_get_flow_target_ml_min();
                if (flow_target <= 0.0f) flow_target = FLOW_TARGET_ML_MIN;
                float pump_duty;
                if (PUMP_CURRENT_SENSOR_AVAILABLE) {
                    float sp = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                    if (sp < 0.0f) sp = 0.0f;
                    pump_duty = pid_compute(&ctx->pid_current_pump, sp, inputs_copy.pump_motor_current_a);
                } else {
                    pump_duty = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                }
                if (pump_duty < 0.0f) pump_duty = 0.0f;
                if (pump_duty > 100.0f) pump_duty = 100.0f;
                drv8313_set_speed(pump_duty);
                set_pressure(pid_compute(&ctx->pid_force, force_target, inputs_copy.contact_force_n));
            } else if (s == FSM_STATE_ENGAGE) {
                /* ENGAGE: no tape motor, ramp pressure via PID to reach force */
                tb6612_set_drive(TB6612_DIR_STOP, 0.0f);
                set_pressure(pid_compute(&ctx->pid_force, force_target, inputs_copy.contact_force_n));
                float flow_target = comm_get_flow_target_ml_min();
                if (flow_target <= 0.0f) flow_target = FLOW_TARGET_ML_MIN;
                float pump_duty;
                if (PUMP_CURRENT_SENSOR_AVAILABLE) {
                    float sp = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                    if (sp < 0.0f) sp = 0.0f;
                    pump_duty = pid_compute(&ctx->pid_current_pump, sp, inputs_copy.pump_motor_current_a);
                } else {
                    pump_duty = pid_compute(&ctx->pid_flow, flow_target, inputs_copy.flow_rate_ml_min);
                }
                if (pump_duty < 0.0f) pump_duty = 0.0f;
                if (pump_duty > 100.0f) pump_duty = 100.0f;
                drv8313_set_speed(pump_duty);
            } else {
                /* READY, HOLD, BOOT: ramp down pressure, stop motors */
                tb6612_set_drive(TB6612_DIR_STOP, 0.0f);
                solenoid_cutter(false);
                set_pressure(0.0f);
                drv8313_disable();
            }
        }

        drv8313_tick(ctx->tick_ms);

        if (ctx->health_control && ctx->health_sensor && ctx->health_comm) {
            iwdg_feed();
        }
        ctx->health_control = 0;
        ctx->health_sensor = 0;
        ctx->health_comm = 0;
        ctx->health_control = 1;

        vTaskDelayUntil(&last, pdMS_TO_TICKS(CONTROL_LOOP_PERIOD_MS));
    }
}
