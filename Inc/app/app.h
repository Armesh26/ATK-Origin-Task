/**
 * @file app.h
 * @brief Application layer - init, context, task creation.
 *
 * Owns all shared state; main.c only bootstraps.
 */

#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "semphr.h"
#include "sensors/as5600_driver.h"
#include "sensors/hx711_driver.h"
#include "sensors/vl53l1x_driver.h"
#include "sensors/icm42688_driver.h"
#include "sensors/sensor_types.h"
#include "fsm.h"
#include "fault.h"
#include "pid.h"

typedef struct app_ctx {
    uint32_t tick_ms;

    /* Watchdog health: each task sets every cycle; control feeds IWDG only when all set */
    volatile uint8_t health_control;
    volatile uint8_t health_sensor;
    volatile uint8_t health_comm;

    as5600_ctx_t as5600_ctx;
    hx711_ctx_t hx711_ctx;
    vl53l1x_ctx_t vl53_ctx;
    icm42688_ctx_t icm_ctx;

    fsm_ctx_t fsm_ctx;
    fault_ctx_t fault_ctx;
    fault_inputs_t fault_inputs;
    fault_status_t fault_status;
    SemaphoreHandle_t fault_mutex;

    pid_ctx_t pid_force;
    pid_ctx_t pid_speed;
    pid_ctx_t pid_tension;   /* Tension trim: adds to speed_ref for slack/stretch correction */
    pid_ctx_t pid_flow;
    pid_ctx_t pid_current_tape;   /* Inner loop: current → duty */
    pid_ctx_t pid_current_pump;  /* Inner loop: current → duty */
} app_ctx_t;

/**
 * @brief Initialize platform, sensors, actuators, FSM, fault, comm, PID.
 */
void app_init(app_ctx_t *ctx);

/**
 * @brief Create FreeRTOS tasks and start scheduler.
 */
void app_run(app_ctx_t *ctx);

#endif /* APP_H */
