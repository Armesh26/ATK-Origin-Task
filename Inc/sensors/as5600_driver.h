/**
 * @file as5600_driver.h
 * @brief AS5600 magnetic encoder driver - non-blocking I2C.
 *
 * Requires: AS5600 datasheet for register map.
 */

#ifndef AS5600_DRIVER_H
#define AS5600_DRIVER_H

#include "sensor_types.h"
#include "async_result.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct as5600_ctx {
    uint16_t raw_angle;
    float angle_deg;
    float speed_rpm;
    uint16_t prev_angle;
    uint32_t prev_tick_ms;
    bool initialized;
} as5600_ctx_t;

/**
 * @brief Initialize driver.
 */
void as5600_init(as5600_ctx_t *ctx);

/**
 * @brief Start angle/speed read. Non-blocking.
 * Speed computed from delta angle / dt (caller provides timing).
 */
async_result_t as5600_read(as5600_ctx_t *ctx, async_cb_fn cb, void *cb_ctx);

/**
 * @brief Get last result.
 */
void as5600_get_result(const as5600_ctx_t *ctx, encoder_data_t *out);

/**
 * @brief Update speed from angle delta. Call every control tick with dt.
 */
void as5600_update_speed(as5600_ctx_t *ctx, float dt_s);

#endif /* AS5600_DRIVER_H */
