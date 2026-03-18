/**
 * @file icm42688_driver.h
 * @brief ICM-42688 6-axis IMU driver - non-blocking SPI.
 *
 * Requires: ICM-42688 datasheet. SPI preferred for speed.
 */

#ifndef ICM42688_DRIVER_H
#define ICM42688_DRIVER_H

#include "sensor_types.h"
#include "async_result.h"
#include <stdint.h>

typedef struct icm42688_ctx {
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    bool valid;
    bool initialized;
} icm42688_ctx_t;

/**
 * @brief Initialize driver (SPI or I2C handle).
 */
async_result_t icm42688_init(icm42688_ctx_t *ctx, void *spi_handle);

/**
 * @brief Start read. Non-blocking.
 */
async_result_t icm42688_read(icm42688_ctx_t *ctx, async_cb_fn cb, void *cb_ctx);

/**
 * @brief Get last result.
 */
void icm42688_get_result(const icm42688_ctx_t *ctx, imu_data_t *out);

#endif /* ICM42688_DRIVER_H */
