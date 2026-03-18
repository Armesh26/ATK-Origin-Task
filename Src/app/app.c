/**
 * @file app.c
 * @brief Application init and task creation.
 */

#include "app/app.h"
#include "platform/gpio.h"
#include "platform/iwdg.h"
#include "platform/i2c.h"
#include "platform/adc.h"
#include "sensors/adc_sensors.h"
#include "sensors/flow_sensor.h"
#include "sensors/digital_sensors.h"
#include "actuators/tb6612.h"
#include "actuators/solenoids.h"
#include "actuators/drv8313.h"
#include "actuators/pressure_output.h"
#include "comm/ecat_comm.h"
#include "app_config.h"
#include <string.h>

extern void app_control_task(void *pv);
extern void app_sensor_task(void *pv);
extern void app_comm_task(void *pv);

#define CONTROL_STACK  512
#define SENSOR_STACK   384
#define COMM_STACK     512

static void platform_init(void)
{
    gpio_enable_clock(GPIO_PORT_A);
    gpio_enable_clock(GPIO_PORT_B);
    gpio_enable_clock(GPIO_PORT_C);
}

static void sensors_init(app_ctx_t *ctx)
{
    i2c_init(I2C_INST_1, I2C_SPEED_HZ);
    as5600_init(&ctx->as5600_ctx);
    hx711_init(&ctx->hx711_ctx);
    vl53l1x_init(&ctx->vl53_ctx, NULL);
    icm42688_init(&ctx->icm_ctx, NULL);
    adc_init(ADC_INST_1);
    flow_sensor_init();
    digital_sensors_init();
}

static void actuators_init(void)
{
    tb6612_init();
    solenoids_init();
    drv8313_init();
    pressure_output_init();
}

void app_init(app_ctx_t *ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(app_ctx_t));

    platform_init();
    iwdg_init(IWDG_TIMEOUT_MS);
    sensors_init(ctx);
    actuators_init();
    fsm_init(&ctx->fsm_ctx);
    fault_init(&ctx->fault_ctx);
    comm_init();

    ctx->fault_mutex = xSemaphoreCreateMutex();
    configASSERT(ctx->fault_mutex != NULL);

    /* Outer loop: speed → current setpoint (A). Negative = CCW. */
    pid_params_t pid_speed_params = {
        .kp = 2.0f, .ki = 0.5f, .kd = 0.05f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = -TAPE_CURRENT_SETPOINT_MAX_A, .out_max = TAPE_CURRENT_SETPOINT_MAX_A,
        .integral_max = TAPE_CURRENT_SETPOINT_MAX_A * 0.8f
    };
    /* Tension trim: output = RPM correction. Low tension (slack) → +RPM, high tension → -RPM. */
    pid_params_t pid_tension_params = {
        .kp = 1.0f, .ki = 0.2f, .kd = 0.0f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = -TENSION_TRIM_MAX_RPM, .out_max = TENSION_TRIM_MAX_RPM,
        .integral_max = TENSION_TRIM_MAX_RPM * 0.8f
    };
    pid_params_t pid_force_params = {
        .kp = 1.0f, .ki = 0.2f, .kd = 0.0f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = 0.0f, .out_max = 1.0f,
        .integral_max = 0.5f
    };
    /* Outer loop: flow → current setpoint (A) when cascaded, or duty (0-100) when single-loop */
    pid_params_t pid_flow_params = {
        .kp = 1.5f, .ki = 0.3f, .kd = 0.0f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = 0.0f,
        .out_max = PUMP_CURRENT_SENSOR_AVAILABLE ? PUMP_CURRENT_SETPOINT_MAX_A : 100.0f,
        .integral_max = PUMP_CURRENT_SENSOR_AVAILABLE ? (PUMP_CURRENT_SETPOINT_MAX_A * 0.8f) : 50.0f
    };
    /* Inner loops: fast current control (torque). Output = duty -100..100 (sign = direction). */
    pid_params_t pid_current_tape_params = {
        .kp = 15.0f, .ki = 5.0f, .kd = 0.1f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = -100.0f, .out_max = 100.0f,
        .integral_max = 80.0f
    };
    pid_params_t pid_current_pump_params = {
        .kp = 12.0f, .ki = 4.0f, .kd = 0.1f,
        .dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f,
        .out_min = 0.0f, .out_max = 100.0f,
        .integral_max = 80.0f
    };
    pid_init(&ctx->pid_speed, &pid_speed_params);
    pid_init(&ctx->pid_tension, &pid_tension_params);
    pid_init(&ctx->pid_force, &pid_force_params);
    pid_init(&ctx->pid_flow, &pid_flow_params);
    pid_init(&ctx->pid_current_tape, &pid_current_tape_params);
    pid_init(&ctx->pid_current_pump, &pid_current_pump_params);
}

void app_run(app_ctx_t *ctx)
{
    if (!ctx) return;

    xTaskCreate(app_control_task, "ctrl", CONTROL_STACK, ctx, 2, NULL);
    xTaskCreate(app_sensor_task, "sensor", SENSOR_STACK, ctx, 1, NULL);
    xTaskCreate(app_comm_task, "comm", COMM_STACK, ctx, 1, NULL);

    vTaskStartScheduler();
}
