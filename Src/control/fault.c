/**
 * @file fault.c
 * @brief Fault evaluation and priority ordering.
 */

#include "fault.h"
#include "app_config.h"
#include <string.h>

/* Bit indices in priority order (highest first) */
static const uint8_t fault_priority[] = {
    10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,   /* E11-E01 */
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29  /* E20-E29 */
};

void fault_init(fault_ctx_t *ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(fault_ctx_t));
}

bool fault_evaluate(fault_ctx_t *ctx, const fault_inputs_t *inputs, fault_status_t *status,
                   uint32_t tick_ms)
{
    if (!ctx || !inputs || !status) return false;

    uint32_t faults = 0;
    uint32_t warnings = 0;

    /* Critical faults */
    if (inputs->e_stop_active) faults |= FAULT_E11_EMERGENCY_STOP;
    if (!inputs->comm_ok) faults |= FAULT_E10_COMM_LOSS;
    if (!inputs->tape_present && inputs->tape_motor_active) faults |= FAULT_E01_TAPE_BREAK;
    if (inputs->tape_motor_current_a >= MOTOR_CURRENT_FAULT_A) faults |= FAULT_E07_MOTOR_OVERCURRENT;
#if PUMP_CURRENT_SENSOR_AVAILABLE
    if (inputs->pump_motor_current_a >= MOTOR_CURRENT_FAULT_A) faults |= FAULT_E07_MOTOR_OVERCURRENT;
#endif
    if (inputs->pressure_kpa < PRESSURE_MIN_KPA && inputs->tape_motor_active)
        faults |= FAULT_E06_LOW_PRESSURE;
    /* E04 flow handled below with timeout */

    /* Tape jam: motor on, encoder ok, but speed near zero */
    if (inputs->tape_motor_active && inputs->encoder_ok &&
        inputs->tape_speed_rpm < TAPE_JAM_SPEED_RPM && inputs->tape_speed_rpm >= 0.0f)
        faults |= FAULT_E02_TAPE_JAM;

    /* Compound empty */
    if (inputs->compound_mass_kg < COMPOUND_EMPTY_KG && inputs->tape_motor_active)
        faults |= FAULT_E03_COMPOUND_EMPTY;

    /* Loss of contact: timeout while taping with low force */
    if (inputs->tape_motor_active && inputs->contact_force_n < CONTACT_LOSS_FORCE_N) {
        if (ctx->contact_loss_t0_ms == 0) ctx->contact_loss_t0_ms = tick_ms;
        if ((tick_ms - ctx->contact_loss_t0_ms) >= CONTACT_LOSS_TIMEOUT_MS)
            faults |= FAULT_E05_LOSS_OF_CONTACT;
    } else {
        ctx->contact_loss_t0_ms = 0;
    }

    /* Flow low timeout (more precise than instant check) */
    if (inputs->tape_motor_active && inputs->flow_rate_ml_min < 1.0f) {
        if (ctx->flow_low_t0_ms == 0) ctx->flow_low_t0_ms = tick_ms;
        if ((tick_ms - ctx->flow_low_t0_ms) >= FLOW_TIMEOUT_MS)
            faults |= FAULT_E04_NO_FLOW;
    } else {
        ctx->flow_low_t0_ms = 0;
    }

    /* E09 Sync error: tape speed vs flow rate - expected flow = k * rpm when taping */
    if (inputs->tape_motor_active && inputs->encoder_ok && inputs->flow_sensor_ok &&
        inputs->tape_speed_rpm >= SYNC_MIN_RPM && inputs->flow_rate_ml_min > 1.0f) {
        float expected_flow = (inputs->tape_speed_rpm / TAPE_SPEED_TARGET_RPM) * FLOW_TARGET_ML_MIN;
        float ratio = inputs->flow_rate_ml_min / (expected_flow > 0.1f ? expected_flow : 0.1f);
        if (ratio < (1.0f - SYNC_FAULT_RATIO_TOL) || ratio > (1.0f + SYNC_FAULT_RATIO_TOL))
            faults |= FAULT_E09_SYNC_ERROR;
    }

    /* Sensor status faults (E20-E29) */
    if (!inputs->distance_sensor_ok) faults |= FAULT_E20_DISTANCE_SENSOR;
    if (!inputs->encoder_ok) faults |= FAULT_E21_ENCODER;
    if (!inputs->imu_ok) faults |= FAULT_E22_IMU;
    if (!inputs->force_loadcell_ok) faults |= FAULT_E23_FORCE_LOADCELL;
    if (!inputs->hx711_ok) faults |= FAULT_E24_HX711;
    if (!inputs->pressure_sensor_ok) faults |= FAULT_E25_PRESSURE_SENSOR;
    if (!inputs->current_sensor_ok) faults |= FAULT_E26_CURRENT_SENSOR;
    if (!inputs->tape_presence_ok) faults |= FAULT_E27_TAPE_PRESENCE;
    if (!inputs->flow_sensor_ok) faults |= FAULT_E28_FLOW_SENSOR;
    if (!inputs->compound_loadcell_ok) faults |= FAULT_E29_COMPOUND_LOADCELL;

    /* Warnings */
    if (inputs->tape_present && inputs->tape_motor_active && inputs->tape_speed_rpm < 20.0f)
        warnings |= WARN_W01_TAPE_LOW;
    if (inputs->compound_mass_kg < 0.5f && inputs->compound_mass_kg > COMPOUND_EMPTY_KG)
        warnings |= WARN_W02_COMPOUND_LOW;
    if (inputs->tape_motor_active && inputs->flow_sensor_ok &&
        inputs->flow_rate_ml_min > 1.0f &&
        (inputs->flow_rate_ml_min < FLOW_TARGET_ML_MIN * 0.7f ||
         inputs->flow_rate_ml_min > FLOW_TARGET_ML_MIN * 1.3f))
        warnings |= WARN_W03_FLOW_DEVIATION;
    if (inputs->tape_motor_active && inputs->contact_force_n > 0.0f &&
        (inputs->contact_force_n < FORCE_TARGET_N * 0.5f || inputs->contact_force_n > FORCE_TARGET_N * 1.5f))
        warnings |= WARN_W04_CONTACT_INSTABLE;
    if (inputs->tape_motor_current_a > MOTOR_CURRENT_FAULT_A * 0.7f && inputs->tape_motor_current_a < MOTOR_CURRENT_FAULT_A)
        warnings |= WARN_W05_HIGH_MOTOR_LOAD;

    status->fault_flags = faults;
    status->warning_flags = warnings;
    fault_build_list(faults, warnings, status->fault_list, &status->fault_count);
    ctx->prev_faults = faults;

    return (faults & 0x7FF) != 0;  /* Critical faults */
}

void fault_clear(fault_ctx_t *ctx)
{
    if (!ctx) return;
    ctx->prev_faults = 0;
    ctx->contact_loss_t0_ms = 0;
    ctx->flow_low_t0_ms = 0;
}

void fault_build_list(uint32_t fault_flags, uint32_t warning_flags,
                     uint8_t *list, uint8_t *count)
{
    if (!list || !count) return;
    *count = 0;
    for (size_t i = 0; i < sizeof(fault_priority) && *count < FAULT_LIST_MAX; i++) {
        uint8_t idx = fault_priority[i];
        uint32_t bit = 1U << idx;
        if (fault_flags & bit) {
            list[(*count)++] = idx;
        }
    }
}
