/**
 * @file tb6612.c
 * @brief TB6612FNG implementation.
 */

#include "actuators/tb6612.h"
#include "platform/gpio.h"
#include "platform/pwm.h"
#include "platform/stm32f407_regs.h"

/* IN1=PB0, IN2=PB1, STBY=PB2, PWMA=TIM2_CH1 */
void tb6612_init(void)
{
    gpio_enable_clock(GPIO_PORT_B);
    gpio_set_mode(GPIOB_BASE, 0, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOB_BASE, 1, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOB_BASE, 2, GPIO_MODE_OUTPUT);
    gpio_write(GPIOB_BASE, 0, false);
    gpio_write(GPIOB_BASE, 1, false);
    gpio_write(GPIOB_BASE, 2, false); /* STBY low = standby (safe default on reset) */

    pwm_init(PWM_TIM_TAPE, 20000);    /* 20 kHz */
    pwm_set_duty(PWM_TIM_TAPE, 1, 0);
}

void tb6612_set_drive(tb6612_dir_t dir, float duty_0_100)
{
    if (duty_0_100 < 0.0f) duty_0_100 = 0.0f;
    if (duty_0_100 > 100.0f) duty_0_100 = 100.0f;

    switch (dir) {
    case TB6612_DIR_CW:
        gpio_write(GPIOB_BASE, 0, true);
        gpio_write(GPIOB_BASE, 1, false);
        break;
    case TB6612_DIR_CCW:
        gpio_write(GPIOB_BASE, 0, false);
        gpio_write(GPIOB_BASE, 1, true);
        break;
    case TB6612_DIR_STOP:
        gpio_write(GPIOB_BASE, 0, false);
        gpio_write(GPIOB_BASE, 1, false);
        duty_0_100 = 0;
        break;
    }
    pwm_set_duty(PWM_TIM_TAPE, 1, duty_0_100);
}

void tb6612_standby(bool standby)
{
    gpio_write(GPIOB_BASE, 2, !standby);  /* STBY: low=standby, high=active */
}
