/**
 * @file solenoids.c
 * @brief Cutter solenoid (binary). Applicator replaced by proportional pressure regulator.
 */

#include "actuators/solenoids.h"
#include "platform/gpio.h"
#include "platform/stm32f407_regs.h"

void solenoids_init(void)
{
    gpio_enable_clock(GPIO_PORT_B);
    gpio_set_mode(GPIOB_BASE, 10, GPIO_MODE_OUTPUT);
    gpio_write(GPIOB_BASE, 10, false);
}

void solenoid_cutter(bool on)
{
    gpio_write(GPIOB_BASE, 10, on);
}
