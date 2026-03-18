/**
 * @file timer.h
 * @brief Timer abstraction for STM32F407 (TIM6/TIM7 for HX711, etc.).
 */

#ifndef PLATFORM_TIMER_H
#define PLATFORM_TIMER_H

#include <stdint.h>
#include <stdbool.h>

typedef void (*timer_cb_fn)(void *ctx);

typedef enum {
    TIM_BASIC_6 = 0,
    TIM_BASIC_7
} tim_basic_t;

bool tim_basic_init(tim_basic_t tim, uint32_t freq_hz);
void tim_basic_start(tim_basic_t tim);
void tim_basic_stop(tim_basic_t tim);
void tim_basic_set_callback(tim_basic_t tim, timer_cb_fn cb, void *ctx);
void tim_basic_enable_irq(tim_basic_t tim);
void tim_basic_irq_handler(tim_basic_t tim);

#endif /* PLATFORM_TIMER_H */
