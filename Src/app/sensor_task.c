/**
 * @file sensor_task.c
 * @brief Sensor task - poll sensors, update fault_inputs.
 */

#include "app/app.h"
#include "sensors/adc_sensors.h"
#include <string.h>
#include "sensors/flow_sensor.h"
#include "sensors/digital_sensors.h"
#include "comm/ecat_comm.h"
#include "app_config.h"

void app_sensor_task(void *pv)
{
    app_ctx_t *ctx = (app_ctx_t *)pv;
    if (!ctx) return;

    TickType_t last = xTaskGetTickCount();
    fault_inputs_t local;

    for (;;) {
        ctx->tick_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        as5600_read(&ctx->as5600_ctx, NULL, NULL);
        as5600_update_speed(&ctx->as5600_ctx, (float)SENSOR_POLL_PERIOD_MS / 1000.0f);
        encoder_data_t enc;
        as5600_get_result(&ctx->as5600_ctx, &enc);
        local.tape_speed_rpm = enc.speed_rpm;

        hx711_start_read(&ctx->hx711_ctx, HX711_APPLICATOR, NULL, NULL);
        while (hx711_busy()) vTaskDelay(pdMS_TO_TICKS(1));
        int32_t raw_force;
        hx711_get_raw(&ctx->hx711_ctx, HX711_APPLICATOR, &raw_force);
        local.contact_force_n = hx711_raw_to_force(raw_force, 0.0001f, 0.0f);
        local.force_loadcell_ok = hx711_channel_valid(&ctx->hx711_ctx, HX711_APPLICATOR);

        hx711_start_read(&ctx->hx711_ctx, HX711_CONTAINER, NULL, NULL);
        while (hx711_busy()) vTaskDelay(pdMS_TO_TICKS(1));
        int32_t raw_container;
        hx711_get_raw(&ctx->hx711_ctx, HX711_CONTAINER, &raw_container);
        local.compound_mass_kg = hx711_raw_to_force(raw_container, HX711_CONTAINER_SCALE, 0.0f);
        local.compound_loadcell_ok = hx711_channel_valid(&ctx->hx711_ctx, HX711_CONTAINER);

        hx711_start_read(&ctx->hx711_ctx, HX711_TENSION, NULL, NULL);
        while (hx711_busy()) vTaskDelay(pdMS_TO_TICKS(1));
        int32_t raw_tension;
        hx711_get_raw(&ctx->hx711_ctx, HX711_TENSION, &raw_tension);
        local.tape_tension_n = hx711_raw_to_force(raw_tension, HX711_TENSION_SCALE, 0.0f);
        local.tension_loadcell_ok = hx711_channel_valid(&ctx->hx711_ctx, HX711_TENSION);

        vl53l1x_start_measure(&ctx->vl53_ctx, NULL, NULL);
        if (vl53l1x_poll_and_read(&ctx->vl53_ctx) == ASYNC_OK)
            local.wall_distance_mm = ctx->vl53_ctx.distance_mm;

        icm42688_read(&ctx->icm_ctx, NULL, NULL);
        local.encoder_ok = enc.valid;
        local.hx711_ok = local.force_loadcell_ok && local.compound_loadcell_ok && local.tension_loadcell_ok;
        local.distance_sensor_ok = ctx->vl53_ctx.valid;
        local.imu_ok = ctx->icm_ctx.valid;

        adc_sensors_update();
        pressure_sensor_data_t p;
        adc_sensors_read_pressure(&p);
        local.pressure_kpa = p.pressure_kpa;
        local.pressure_sensor_ok = p.valid;

        current_sensor_data_t c;
        adc_sensors_read_current(&c);
        adc_sensors_read_pump_current(&local.pump_motor_current_a);
        local.tape_motor_current_a = c.current_a;
        local.current_sensor_ok = c.valid;

        flow_sensor_data_t f;
        flow_sensor_update(&f, ctx->tick_ms);
        local.flow_rate_ml_min = f.flow_ml_min;
        local.flow_sensor_ok = f.valid;

        tape_presence_data_t tape;
        digital_sensors_read(&tape, &local.e_stop_active);
        local.tape_present = tape.present;
        local.tape_presence_ok = tape.valid;

        local.tape_motor_active = (fsm_get_state(&ctx->fsm_ctx) == FSM_STATE_TAPING);
        local.comm_ok = comm_get_ok(ctx->tick_ms);

        if (xSemaphoreTake(ctx->fault_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            memcpy(&ctx->fault_inputs, &local, sizeof(fault_inputs_t));
            xSemaphoreGive(ctx->fault_mutex);
        }

        ctx->health_sensor = 1;

        vTaskDelayUntil(&last, pdMS_TO_TICKS(SENSOR_POLL_PERIOD_MS));
    }
}
