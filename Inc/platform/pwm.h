/**
 * @file pwm.h
 * @brief PWM abstraction for TIM2/TIM3.
 */

#ifndef PLATFORM_PWM_H
#define PLATFORM_PWM_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    PWM_TIM_TAPE = 0,   /* TIM2 CH1 - tape motor */
    PWM_TIM_PUMP,       /* TIM3 CH1 - pressure regulator (PB4); pump uses DRV8313 GPIO */
    PWM_TIM_COUNT
} pwm_tim_t;

bool pwm_init(pwm_tim_t tim, uint32_t freq_hz);
void pwm_set_duty(pwm_tim_t tim, uint8_t ch, float duty_0_100);
void pwm_enable(pwm_tim_t tim, bool en);

#endif /* PLATFORM_PWM_H */
