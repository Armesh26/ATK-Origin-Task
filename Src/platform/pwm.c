/**
 * @file pwm.c
 * @brief PWM implementation for TIM2/TIM3.
 */

#include "platform/pwm.h"
#include "platform/stm32f407_regs.h"
#include "platform/gpio.h"

#define APB1_TIM_CLK 84000000U

static const uint32_t tim_bases[] = { TIM2_BASE, TIM3_BASE };
static const uint32_t rcc_tim_en[] = { (1<<0), (1<<1) };

/* TIM2 CH1: PA15 AF1 */
/* TIM3 CH1: PB4 AF2 */
static void pwm_gpio_init(pwm_tim_t tim)
{
    if (tim == PWM_TIM_TAPE) {
        gpio_enable_clock(GPIO_PORT_A);
        gpio_set_mode(GPIOA_BASE, 15, GPIO_MODE_AF);
        gpio_set_af(GPIOA_BASE, 15, 1);
        gpio_set_speed(GPIOA_BASE, 15, GPIO_SPEED_HIGH);
    } else {
        gpio_enable_clock(GPIO_PORT_B);
        gpio_set_mode(GPIOB_BASE, 4, GPIO_MODE_AF);
        gpio_set_af(GPIOB_BASE, 4, 2);
        gpio_set_speed(GPIOB_BASE, 4, GPIO_SPEED_HIGH);
    }
}

bool pwm_init(pwm_tim_t tim, uint32_t freq_hz)
{
    if (tim >= PWM_TIM_COUNT) return false;
    RCC_APB1ENR |= rcc_tim_en[tim];
    pwm_gpio_init(tim);

    uint32_t base = tim_bases[tim];
    uint32_t arr = APB1_TIM_CLK / freq_hz;
    if (arr < 2) arr = 2;
    if (arr > 65535) arr = 65535;

    TIM_PSC(base) = 0;
    TIM_ARR(base) = arr - 1;
    TIM_CCR1(base) = 0;

    /* CH1: PWM mode 1, preload enabled */
    TIM_CCMR1(base) = (6 << 4) | (1 << 3);  /* OC1M=110 (PWM mode 1), OC1PE=1 */
    TIM_CCER(base) = 1;   /* CC1E */
    TIM_CR1(base) = (1 << 7) | 1;  /* ARPE, CEN */
    return true;
}

void pwm_set_duty(pwm_tim_t tim, uint8_t ch, float duty_0_100)
{
    if (tim >= PWM_TIM_COUNT || ch != 1) return;
    if (duty_0_100 < 0.0f) duty_0_100 = 0.0f;
    if (duty_0_100 > 100.0f) duty_0_100 = 100.0f;
    uint32_t base = tim_bases[tim];
    uint32_t arr = TIM_ARR(base) + 1;
    uint32_t ccr = (uint32_t)((duty_0_100 / 100.0f) * (float)arr);
    if (ccr > arr) ccr = arr;
    TIM_CCR1(base) = ccr;
}

void pwm_enable(pwm_tim_t tim, bool en)
{
    if (tim >= PWM_TIM_COUNT) return;
    uint32_t base = tim_bases[tim];
    if (en)
        TIM_CCER(base) |= 1;
    else
        TIM_CCER(base) &= ~1;
}
