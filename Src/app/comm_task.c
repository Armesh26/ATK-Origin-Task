/**
 * @file comm_task.c
 * @brief Comm task - EtherCAT cycle.
 */

#include "app/app.h"
#include "comm/ecat_comm.h"
#include "app_config.h"

void app_comm_task(void *pv)
{
    app_ctx_t *ctx = (app_ctx_t *)pv;
    TickType_t last = xTaskGetTickCount();

    for (;;) {
        comm_cycle();
        if (ctx) ctx->health_comm = 1;
        vTaskDelayUntil(&last, pdMS_TO_TICKS(COMM_CYCLE_PERIOD_MS));
    }
}
