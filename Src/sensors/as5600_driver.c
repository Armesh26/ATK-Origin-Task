/**
 * @file as5600_driver.c
 * @brief AS5600 magnetic encoder driver.
 */

#include "sensors/as5600_driver.h"
#include "sensors/sensor_types.h"
#include "platform/i2c.h"
#include "app_config.h"
#include <string.h>

#define AS5600_RAW_ANGLE_H  0x0CU
#define AS5600_RAW_ANGLE_L  0x0DU
#define AS5600_ANGLE_H      0x0EU
#define AS5600_ANGLE_L      0x0FU

static i2c_inst_t as5600_i2c = I2C_INST_1;

void as5600_init(as5600_ctx_t *ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(as5600_ctx_t));
    i2c_init(as5600_i2c, I2C_SPEED_HZ);
    ctx->initialized = true;
}

async_result_t as5600_read(as5600_ctx_t *ctx, async_cb_fn cb, void *cb_ctx)
{
    (void)cb_ctx;
    as5600_ctx_t *c = ctx;
    if (!c || !c->initialized) return ASYNC_ERR_PARAM;

    uint8_t buf[2];
    if (!i2c_read_regs(as5600_i2c, AS5600_I2C_ADDR, AS5600_RAW_ANGLE_H, buf, 2)) {
        if (cb) cb(cb_ctx, ASYNC_ERR_NACK);
        return ASYNC_ERR_NACK;
    }
    c->raw_angle = ((uint16_t)buf[0] << 8) | buf[1];
    c->angle_deg = (c->raw_angle / 4096.0f) * 360.0f;
    if (cb) cb(cb_ctx, ASYNC_OK);
    return ASYNC_OK;
}

void as5600_get_result(const as5600_ctx_t *ctx, encoder_data_t *out)
{
    if (!ctx || !out) return;
    const as5600_ctx_t *c = ctx;
    out->angle_deg = c->angle_deg;
    out->speed_rpm = c->speed_rpm;
    out->valid = c->initialized;
}

void as5600_update_speed(as5600_ctx_t *ctx, float dt_s)
{
    as5600_ctx_t *c = ctx;
    if (!c || dt_s <= 0.0f) return;
    int16_t delta = (int16_t)(c->raw_angle - c->prev_angle);
    if (delta > 2048) delta -= 4096;
    if (delta < -2048) delta += 4096;
    float rev = delta / 4096.0f;
    c->speed_rpm = (rev / dt_s) * 60.0f;
    c->prev_angle = c->raw_angle;
}
