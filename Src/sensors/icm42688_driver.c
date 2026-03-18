/**
 * @file icm42688_driver.c
 * @brief ICM-42688 6-axis IMU driver - I2C.
 */

#include "sensors/icm42688_driver.h"
#include "sensors/sensor_types.h"
#include "platform/i2c.h"
#include "app_config.h"
#include <string.h>

#define ICM_WHO_AM_I       0x75
#define ICM_REG_BANK_SEL   0x76
#define ICM_PWR_MGMT0      0x4E
#define ICM_GYRO_CONFIG0   0x4F
#define ICM_ACCEL_CONFIG0  0x50
#define ICM_ACCEL_DATA_X1  0x1F
#define ICM_GYRO_DATA_X1   0x25

static i2c_inst_t icm_i2c = I2C_INST_1;

static void icm_set_bank(uint8_t bank)
{
    i2c_write_reg(icm_i2c, ICM42688_I2C_ADDR, ICM_REG_BANK_SEL, bank << 4);
}

async_result_t icm42688_init(icm42688_ctx_t *ctx, void *spi_handle)
{
    (void)spi_handle;
    if (!ctx) return ASYNC_ERR_PARAM;
    memset(ctx, 0, sizeof(icm42688_ctx_t));

    i2c_init(icm_i2c, I2C_SPEED_HZ);
    icm_set_bank(0);

    uint8_t who;
    if (!i2c_read_reg(icm_i2c, ICM42688_I2C_ADDR, ICM_WHO_AM_I, &who))
        return ASYNC_ERR_NACK;
    if (who != 0x47) return ASYNC_ERR_HW;

    /* PWR_MGMT0: accel low noise, gyro low noise */
    if (!i2c_write_reg(icm_i2c, ICM42688_I2C_ADDR, ICM_PWR_MGMT0, 0x0F))
        return ASYNC_ERR_NACK;
    /* GYRO_CONFIG0: 2000dps, 1kHz ODR */
    if (!i2c_write_reg(icm_i2c, ICM42688_I2C_ADDR, ICM_GYRO_CONFIG0, 0x0D))
        return ASYNC_ERR_NACK;
    /* ACCEL_CONFIG0: 16g, 1kHz ODR */
    if (!i2c_write_reg(icm_i2c, ICM42688_I2C_ADDR, ICM_ACCEL_CONFIG0, 0x0D))
        return ASYNC_ERR_NACK;

    ctx->initialized = true;
    return ASYNC_OK;
}

async_result_t icm42688_read(icm42688_ctx_t *ctx, async_cb_fn cb, void *cb_ctx)
{
    if (!ctx || !ctx->initialized) return ASYNC_ERR_PARAM;

    icm_set_bank(0);
    uint8_t buf[12];
    if (!i2c_read_regs(icm_i2c, ICM42688_I2C_ADDR, ICM_ACCEL_DATA_X1, buf, 12)) {
        if (cb) cb(cb_ctx, ASYNC_ERR_NACK);
        return ASYNC_ERR_NACK;
    }

    /* 16-bit, MSB first. Scale: 16g = 2048 LSB/g, 2000dps = 16.4 LSB/dps */
    int16_t ax = (int16_t)((buf[0] << 8) | buf[1]);
    int16_t ay = (int16_t)((buf[2] << 8) | buf[3]);
    int16_t az = (int16_t)((buf[4] << 8) | buf[5]);
    int16_t gx = (int16_t)((buf[6] << 8) | buf[7]);
    int16_t gy = (int16_t)((buf[8] << 8) | buf[9]);
    int16_t gz = (int16_t)((buf[10] << 8) | buf[11]);

    ctx->accel_x = (float)ax / 2048.0f;
    ctx->accel_y = (float)ay / 2048.0f;
    ctx->accel_z = (float)az / 2048.0f;
    ctx->gyro_x = (float)gx / 16.4f;
    ctx->gyro_y = (float)gy / 16.4f;
    ctx->gyro_z = (float)gz / 16.4f;
    ctx->valid = true;

    if (cb) cb(cb_ctx, ASYNC_OK);
    return ASYNC_OK;
}

void icm42688_get_result(const icm42688_ctx_t *ctx, imu_data_t *out)
{
    if (!ctx || !out) return;
    out->accel_x = ctx->accel_x;
    out->accel_y = ctx->accel_y;
    out->accel_z = ctx->accel_z;
    out->gyro_x = ctx->gyro_x;
    out->gyro_y = ctx->gyro_y;
    out->gyro_z = ctx->gyro_z;
    out->valid = ctx->valid;
}
