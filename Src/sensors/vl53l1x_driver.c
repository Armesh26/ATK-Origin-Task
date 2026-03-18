/**
 * @file vl53l1x_driver.c
 * @brief VL53L1X ToF distance sensor - minimal I2C driver.
 *
 * Uses 16-bit register index. Full init requires firmware load (ST API).
 * This minimal version does basic init and single-shot ranging.
 */

#include "sensors/vl53l1x_driver.h"
#include "sensors/sensor_types.h"
#include "platform/i2c.h"
#include "app_config.h"
#include <string.h>

/* VL53L1X key registers (16-bit) */
#define VL53L1X_SOFT_RESET          0x0000
#define VL53L1X_MODULE_ID           0x010F
#define VL53L1X_SYSTEM_MODE_START   0x002D
#define VL53L1X_RESULT_INT_STATUS   0x0007
#define VL53L1X_RESULT_FINAL_RANGE  0x0086

static i2c_inst_t vl53_i2c = I2C_INST_1;

async_result_t vl53l1x_init(vl53l1x_ctx_t *ctx, void *i2c_handle)
{
    (void)i2c_handle;
    if (!ctx) return ASYNC_ERR_PARAM;
    memset(ctx, 0, sizeof(vl53l1x_ctx_t));

    i2c_init(vl53_i2c, I2C_SPEED_HZ);

    uint8_t id[2];
    if (!i2c_read_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_MODULE_ID, id, 2))
        return ASYNC_ERR_NACK;

    if (id[0] != 0xE8) return ASYNC_ERR_HW;  /* Expected 0xE8 for VL53L1X */

    ctx->initialized = true;
    return ASYNC_OK;
}

async_result_t vl53l1x_start_measure(vl53l1x_ctx_t *ctx, async_cb_fn cb, void *cb_ctx)
{
    if (!ctx || !ctx->initialized) return ASYNC_ERR_PARAM;

    /* Start measurement: write 0x40 to SYSTEM__MODE_START */
    if (!i2c_write_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_SYSTEM_MODE_START, 0x40)) {
        if (cb) cb(cb_ctx, ASYNC_ERR_NACK);
        return ASYNC_ERR_NACK;
    }
    if (cb) cb(cb_ctx, ASYNC_OK);
    return ASYNC_OK;
}

void vl53l1x_get_result(const vl53l1x_ctx_t *ctx, distance_sensor_data_t *out)
{
    if (!ctx || !out) return;
    out->distance_mm = ctx->distance_mm;
    out->valid = ctx->valid;
}

async_result_t vl53l1x_poll_and_read(vl53l1x_ctx_t *ctx)
{
    if (!ctx || !ctx->initialized) return ASYNC_ERR_PARAM;

    uint8_t status;
    if (!i2c_read_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_RESULT_INT_STATUS, &status, 1))
        return ASYNC_ERR_NACK;

    if (!(status & 0x07)) return ASYNC_BUSY;  /* Not ready */

    uint8_t range_buf[2];
    if (!i2c_read_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_RESULT_FINAL_RANGE, range_buf, 2))
        return ASYNC_ERR_NACK;

    ctx->distance_mm = (float)((range_buf[0] << 8) | range_buf[1]);
    ctx->valid = true;

    /* Clear interrupt and start next */
    (void)i2c_write_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_SYSTEM_MODE_START, 0x40);
    return ASYNC_OK;
}

async_result_t vl53l1x_ping(vl53l1x_ctx_t *ctx, async_cb_fn cb, void *cb_ctx)
{
    if (!ctx) return ASYNC_ERR_PARAM;
    uint8_t id[2];
    if (!i2c_read_reg16(vl53_i2c, VL53L1X_I2C_ADDR, VL53L1X_MODULE_ID, id, 2)) {
        if (cb) cb(cb_ctx, ASYNC_ERR_NACK);
        return ASYNC_ERR_NACK;
    }
    if (cb) cb(cb_ctx, ASYNC_OK);
    return ASYNC_OK;
}
