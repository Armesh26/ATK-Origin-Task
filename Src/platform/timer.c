/**
 * @file timer.c
 * @brief Timer implementation (TIM6/TIM7).
 */

#include "platform/timer.h"
#include "platform/stm32f407_regs.h"
#include <stddef.h>

static const uint32_t tim_bases[] = { TIM6_BASE, TIM7_BASE };
static const uint32_t rcc_tim_en[] = { (1<<4), (1<<5) };
static timer_cb_fn tim_cbs[2];
static void *tim_ctxs[2];

#define APB1_TIM_CLK 84000000U

bool tim_basic_init(tim_basic_t tim, uint32_t freq_hz)
{
    if (tim > TIM_BASIC_7) return false;
    RCC_APB1ENR |= rcc_tim_en[tim];
    uint32_t base = tim_bases[tim];
    uint32_t arr = APB1_TIM_CLK / freq_hz;
    if (arr < 2) arr = 2;
    if (arr > 65535) arr = 65535;
    TIM_PSC(base) = 0;
    TIM_ARR(base) = arr - 1;
    TIM_CR1(base) = 0;
    tim_cbs[tim] = NULL;
    tim_ctxs[tim] = NULL;
    return true;
}

void tim_basic_start(tim_basic_t tim)
{
    TIM_CR1(tim_bases[tim]) |= 1;
}

void tim_basic_stop(tim_basic_t tim)
{
    TIM_CR1(tim_bases[tim]) &= ~1;
}

void tim_basic_set_callback(tim_basic_t tim, timer_cb_fn cb, void *ctx)
{
    tim_cbs[tim] = cb;
    tim_ctxs[tim] = ctx;
}

void tim_basic_enable_irq(tim_basic_t tim)
{
    uint32_t base = tim_bases[tim];
    TIM_DIER(base) |= 1;  /* UIE - update interrupt enable */
    if (tim == TIM_BASIC_6) {
        NVIC_ISER(1) |= (1 << (54 - 32));  /* TIM6_DAC irq 54 */
    } else {
        NVIC_ISER(1) |= (1 << (55 - 32));  /* TIM7 irq 55 */
    }
}

void tim_basic_irq_handler(tim_basic_t tim)
{
    uint32_t base = tim_bases[tim];
    if (TIM_SR(base) & 1) {  /* UIF */
        TIM_SR(base) &= ~1;
        if (tim_cbs[tim]) tim_cbs[tim](tim_ctxs[tim]);
    }
}
