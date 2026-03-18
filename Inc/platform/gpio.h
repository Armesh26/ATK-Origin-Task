/**
 * @file gpio.h
 * @brief GPIO abstraction for STM32F407.
 */

#ifndef PLATFORM_GPIO_H
#define PLATFORM_GPIO_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f407_regs.h"

typedef enum {
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_COUNT
} gpio_port_t;

typedef enum {
    GPIO_MODE_INPUT,
    GPIO_MODE_OUTPUT,
    GPIO_MODE_AF,
    GPIO_MODE_ANALOG
} gpio_mode_t;

typedef enum {
    GPIO_SPEED_LOW,
    GPIO_SPEED_MED,
    GPIO_SPEED_FAST,
    GPIO_SPEED_HIGH
} gpio_speed_t;

typedef enum {
    GPIO_PUPD_NONE,
    GPIO_PUPD_UP,
    GPIO_PUPD_DOWN
} gpio_pupd_t;

static inline uint32_t gpio_port_base(gpio_port_t port)
{
    static const uint32_t bases[] = { GPIOA_BASE, GPIOB_BASE, GPIOC_BASE, GPIOD_BASE };
    return bases[port];
}

void gpio_enable_clock(gpio_port_t port);
void gpio_set_mode(uint32_t port_base, uint8_t pin, gpio_mode_t mode);
void gpio_set_af(uint32_t port_base, uint8_t pin, uint8_t af);
void gpio_set_speed(uint32_t port_base, uint8_t pin, gpio_speed_t speed);
void gpio_set_pupd(uint32_t port_base, uint8_t pin, gpio_pupd_t pupd);

void gpio_write(uint32_t port_base, uint8_t pin, bool high);
bool gpio_read(uint32_t port_base, uint8_t pin);
void gpio_toggle(uint32_t port_base, uint8_t pin);

#endif /* PLATFORM_GPIO_H */
