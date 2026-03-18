/**
 * @file hx711_driver.c
 * @brief HX711 load cell driver - timer-based non-blocking bit-bang.
 *
 * Uses TIM6 at 100 kHz to drive state machine: wait DOUT low, shift 24 bits,
 * 25th pulse. No blocking delays; completion via callback.
 */

#include "sensors/hx711_driver.h"
#include "sensors/sensor_types.h"
#include "platform/gpio.h"
#include "platform/timer.h"
#include "platform/stm32f407_regs.h"
#include <string.h>

#define HX711_TIM_FREQ_HZ    100000U   /* 10 µs tick */
#define HX711_WAIT_TIMEOUT  10000U    /* 100 ms at 100 Hz check rate */
#define HX711_WAIT_CHECK_EVERY 10U    /* Check DOUT every 10 ticks = 100 µs */

static const struct {
    uint32_t sck_port;
    uint8_t sck_pin;
    uint32_t dout_port;
    uint8_t dout_pin;
} hx711_pins[HX711_CHANNEL_COUNT] = {
    { GPIOC_BASE, 3, GPIOC_BASE, 4 },
    { GPIOC_BASE, 5, GPIOC_BASE, 6 },
    { GPIOC_BASE, 7, GPIOC_BASE, 8 },
};

typedef enum {
    HX711_STATE_IDLE,
    HX711_STATE_WAIT_DOUT,
    HX711_STATE_SHIFT_HIGH,
    HX711_STATE_SHIFT_LOW,
    HX711_STATE_PULSE25_HIGH,
    HX711_STATE_PULSE25_LOW,
    HX711_STATE_DONE
} hx711_state_t;

static struct {
    hx711_ctx_t *ctx;
    hx711_channel_t ch;
    hx711_state_t state;
    uint32_t timeout;
    uint8_t bit_idx;
    uint32_t val;
    async_cb_fn cb;
    void *cb_ctx;
    bool timer_inited;
} hx711_async;

static void hx711_timer_cb(void *ctx)
{
    (void)ctx;
    if (!hx711_async.ctx || hx711_async.state == HX711_STATE_IDLE)
        return;

    uint32_t sck_port = hx711_pins[hx711_async.ch].sck_port;
    uint8_t sck_pin = hx711_pins[hx711_async.ch].sck_pin;
    uint32_t dout_port = hx711_pins[hx711_async.ch].dout_port;
    uint8_t dout_pin = hx711_pins[hx711_async.ch].dout_pin;

    switch (hx711_async.state) {
    case HX711_STATE_WAIT_DOUT:
        if (!gpio_read(dout_port, dout_pin)) {
            hx711_async.state = HX711_STATE_SHIFT_HIGH;
            hx711_async.bit_idx = 0;
            hx711_async.val = 0;
        } else {
            hx711_async.timeout++;
            if (hx711_async.timeout >= HX711_WAIT_TIMEOUT) {
                hx711_async.ctx->valid[hx711_async.ch] = false;
                hx711_async.state = HX711_STATE_DONE;
            }
        }
        break;

    case HX711_STATE_SHIFT_HIGH:
        gpio_write(sck_port, sck_pin, true);
        hx711_async.state = HX711_STATE_SHIFT_LOW;
        break;

    case HX711_STATE_SHIFT_LOW:
        hx711_async.val = (hx711_async.val << 1) | (gpio_read(dout_port, dout_pin) ? 1 : 0);
        gpio_write(sck_port, sck_pin, false);
        hx711_async.bit_idx++;
        if (hx711_async.bit_idx >= 24) {
            hx711_async.state = HX711_STATE_PULSE25_HIGH;
        } else {
            hx711_async.state = HX711_STATE_SHIFT_HIGH;
        }
        break;

    case HX711_STATE_PULSE25_HIGH:
        gpio_write(sck_port, sck_pin, true);
        hx711_async.state = HX711_STATE_PULSE25_LOW;
        break;

    case HX711_STATE_PULSE25_LOW:
        gpio_write(sck_port, sck_pin, false);
        if (hx711_async.val & 0x800000)
            hx711_async.val |= 0xFF000000;
        hx711_async.ctx->raw[hx711_async.ch] = (int32_t)hx711_async.val;
        hx711_async.ctx->valid[hx711_async.ch] = true;
        hx711_async.state = HX711_STATE_DONE;
        break;

    case HX711_STATE_DONE:
    case HX711_STATE_IDLE:
        break;
    }

    if (hx711_async.state == HX711_STATE_DONE) {
        tim_basic_stop(TIM_BASIC_6);
        hx711_async.state = HX711_STATE_IDLE;
        async_cb_fn cb = hx711_async.cb;
        void *cb_ctx = hx711_async.cb_ctx;
        if (cb)
            cb(cb_ctx, ASYNC_OK);
    }
}

static void hx711_timer_init(void)
{
    if (hx711_async.timer_inited)
        return;
    tim_basic_init(TIM_BASIC_6, HX711_TIM_FREQ_HZ);
    tim_basic_set_callback(TIM_BASIC_6, hx711_timer_cb, NULL);
    tim_basic_enable_irq(TIM_BASIC_6);
    hx711_async.timer_inited = true;
}

void hx711_init(hx711_ctx_t *ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(hx711_ctx_t));
    gpio_enable_clock(GPIO_PORT_C);
    for (int ch = 0; ch < HX711_CHANNEL_COUNT; ch++) {
        gpio_set_mode(hx711_pins[ch].sck_port, hx711_pins[ch].sck_pin, GPIO_MODE_OUTPUT);
        gpio_set_mode(hx711_pins[ch].dout_port, hx711_pins[ch].dout_pin, GPIO_MODE_INPUT);
        gpio_write(hx711_pins[ch].sck_port, hx711_pins[ch].sck_pin, false);
    }
    hx711_timer_init();
    ctx->initialized = true;
}

async_result_t hx711_start_read(hx711_ctx_t *ctx, hx711_channel_t ch,
                                async_cb_fn cb, void *cb_ctx)
{
    if (!ctx || ch >= HX711_CHANNEL_COUNT) return ASYNC_ERR_PARAM;
    if (hx711_async.state != HX711_STATE_IDLE)
        return ASYNC_BUSY;

    hx711_async.ctx = ctx;
    hx711_async.ch = ch;
    hx711_async.cb = cb;
    hx711_async.cb_ctx = cb_ctx;
    hx711_async.state = HX711_STATE_WAIT_DOUT;
    hx711_async.timeout = 0;

    tim_basic_start(TIM_BASIC_6);
    return ASYNC_OK;  /* Started; callback when done */
}

bool hx711_busy(void)
{
    return hx711_async.state != HX711_STATE_IDLE;
}

bool hx711_channel_valid(const hx711_ctx_t *ctx, hx711_channel_t ch)
{
    if (!ctx || ch >= HX711_CHANNEL_COUNT) return false;
    return ctx->valid[ch];
}

void hx711_get_raw(const hx711_ctx_t *ctx, hx711_channel_t ch, int32_t *raw)
{
    if (!ctx || !raw || ch >= HX711_CHANNEL_COUNT) return;
    *raw = ctx->raw[ch];
}

float hx711_raw_to_force(int32_t raw, float scale, float offset)
{
    return (float)raw * scale + offset;
}
