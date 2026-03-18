/**
 * @file gpio.c
 * @brief GPIO implementation.
 */

#include "platform/gpio.h"

static const uint32_t rcc_ahb1_gpio_en[] = {
    RCC_AHB1ENR_GPIOAEN, RCC_AHB1ENR_GPIOBEN, RCC_AHB1ENR_GPIOCEN,
    (1 << 3)  /* GPIOD */
};

void gpio_enable_clock(gpio_port_t port)
{
    if (port >= GPIO_PORT_COUNT) return;
    RCC_AHB1ENR |= rcc_ahb1_gpio_en[port];
}

void gpio_set_mode(uint32_t port_base, uint8_t pin, gpio_mode_t mode)
{
    if (pin > 15) return;
    uint32_t *moder = (uint32_t *)port_base;
    uint32_t v = *moder;
    v &= ~(3U << (pin * 2));
    v |= ((uint32_t)mode << (pin * 2));
    *moder = v;
}

void gpio_set_af(uint32_t port_base, uint8_t pin, uint8_t af)
{
    if (pin > 15) return;
    uint32_t *afr = (uint32_t *)(port_base + 0x20 + (pin / 8) * 4);
    uint32_t v = *afr;
    v &= ~(0xFU << ((pin % 8) * 4));
    v |= ((uint32_t)af << ((pin % 8) * 4));
    *afr = v;
}

void gpio_set_speed(uint32_t port_base, uint8_t pin, gpio_speed_t speed)
{
    if (pin > 15) return;
    uint32_t *ospeedr = (uint32_t *)(port_base + 0x08);
    uint32_t v = *ospeedr;
    v &= ~(3U << (pin * 2));
    v |= ((uint32_t)speed << (pin * 2));
    *ospeedr = v;
}

void gpio_set_pupd(uint32_t port_base, uint8_t pin, gpio_pupd_t pupd)
{
    if (pin > 15) return;
    uint32_t *pupdr = (uint32_t *)(port_base + 0x0C);
    uint32_t v = *pupdr;
    v &= ~(3U << (pin * 2));
    v |= ((uint32_t)pupd << (pin * 2));
    *pupdr = v;
}

void gpio_write(uint32_t port_base, uint8_t pin, bool high)
{
    if (pin > 15) return;
    volatile uint32_t *bsrr = (volatile uint32_t *)(port_base + 0x18);
    if (high)
        *bsrr = (1U << pin);
    else
        *bsrr = (1U << (pin + 16));
}

bool gpio_read(uint32_t port_base, uint8_t pin)
{
    if (pin > 15) return false;
    volatile uint32_t *idr = (volatile uint32_t *)(port_base + 0x10);
    return (*idr & (1U << pin)) != 0;
}

void gpio_toggle(uint32_t port_base, uint8_t pin)
{
    if (pin > 15) return;
    volatile uint32_t *odr = (volatile uint32_t *)(port_base + 0x14);
    *odr ^= (1U << pin);
}
