/**
 * @file vl53l1x_driver.h
 * @brief VL53L1X ToF distance sensor driver - non-blocking I2C.
 *
 * Requires: VL53L1X datasheet for register map.
 * Uses DMA I2C where available; callback on completion.
 */

#ifndef VL53L1X_DRIVER_H
#define VL53L1X_DRIVER_H

#include "sensor_types.h"
#include "async_result.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct vl53l1x_ctx {
    float distance_mm;
    bool valid;
    bool initialized;
} vl53l1x_ctx_t;

/**
 * @brief Poll for data ready and read result. Call after start_measure.
 */
async_result_t vl53l1x_poll_and_read(vl53l1x_ctx_t *ctx);

/**
 * @brief Initialize driver. Call once after I2C ready.
 * @param ctx Driver context
 * @param i2c_handle HAL I2C handle (cast from void* for portability)
 * @return ASYNC_OK or error
 */
async_result_t vl53l1x_init(vl53l1x_ctx_t *ctx, void *i2c_handle);

/**
 * @brief Start distance measurement. Non-blocking.
 * @param ctx Driver context
 * @param cb Completion callback
 * @param cb_ctx Callback context
 * @return ASYNC_OK if started, ASYNC_BUSY if measurement in progress
 */
async_result_t vl53l1x_start_measure(vl53l1x_ctx_t *ctx,
                                    async_cb_fn cb, void *cb_ctx);

/**
 * @brief Get last result. Valid after callback with ASYNC_OK.
 */
void vl53l1x_get_result(const vl53l1x_ctx_t *ctx, distance_sensor_data_t *out);

/**
 * @brief Check if sensor responds (I2C ping).
 */
async_result_t vl53l1x_ping(vl53l1x_ctx_t *ctx, async_cb_fn cb, void *cb_ctx);

#endif /* VL53L1X_DRIVER_H */
