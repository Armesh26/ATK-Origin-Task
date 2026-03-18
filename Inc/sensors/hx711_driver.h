/**
 * @file hx711_driver.h
 * @brief HX711 load cell amplifier driver - non-blocking bit-bang.
 *
 * Requires: HX711 datasheet. Uses timer-based state machine for serial read.
 * No blocking delays; completion via callback.
 */

#ifndef HX711_DRIVER_H
#define HX711_DRIVER_H

#include "sensor_types.h"
#include "async_result.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    HX711_APPLICATOR = 0,
    HX711_CONTAINER,
    HX711_TENSION,
    HX711_CHANNEL_COUNT
} hx711_channel_t;

typedef struct hx711_ctx {
    int32_t raw[HX711_CHANNEL_COUNT];
    bool valid[HX711_CHANNEL_COUNT];  /* false if read timed out (DOUT never ready) */
    bool initialized;
} hx711_ctx_t;

/**
 * @brief Initialize all HX711 channels. Configures GPIO.
 */
void hx711_init(hx711_ctx_t *ctx);

/**
 * @brief Start conversion for one channel. Non-blocking.
 * Uses timer interrupt to shift bits; callback when done.
 */
async_result_t hx711_start_read(hx711_ctx_t *ctx, hx711_channel_t ch,
                                async_cb_fn cb, void *cb_ctx);

/**
 * @brief Get raw count (convert to N using calibration in app layer).
 */
void hx711_get_raw(const hx711_ctx_t *ctx, hx711_channel_t ch, int32_t *raw);

/**
 * @brief True if a read is currently in progress (async).
 */
bool hx711_busy(void);

/**
 * @brief True if last read for channel succeeded (DOUT went ready, no timeout).
 */
bool hx711_channel_valid(const hx711_ctx_t *ctx, hx711_channel_t ch);

/**
 * @brief Convert raw to force (N) using calibration factors.
 */
float hx711_raw_to_force(int32_t raw, float scale, float offset);

#endif /* HX711_DRIVER_H */
