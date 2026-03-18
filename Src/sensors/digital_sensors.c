/**
 * @file digital_sensors.c
 * @brief Tape presence (PC0) and E-stop (PC2).
 *
 * E-stop uses EXTI2 for microsecond response; also polled for redundancy.
 */

#include "sensors/digital_sensors.h"
#include "sensors/sensor_types.h"
#include "platform/gpio.h"
#include "platform/stm32f407_regs.h"
#include "app_config.h"

#define TAPE_PORT  gpio_port_base(GPIO_TAPE_PRESENCE_PORT)
#define TAPE_PIN   GPIO_TAPE_PRESENCE_PIN
#define ESTOP_PORT gpio_port_base(GPIO_EMERGENCY_STOP_PORT)
#define ESTOP_PIN  GPIO_EMERGENCY_STOP_PIN

static volatile bool e_stop_isr_flag;

void digital_sensors_init(void)
{
    gpio_enable_clock(GPIO_PORT_C);
    gpio_set_mode(TAPE_PORT, TAPE_PIN, GPIO_MODE_INPUT);
    gpio_set_mode(ESTOP_PORT, ESTOP_PIN, GPIO_MODE_INPUT);
    gpio_set_pupd(TAPE_PORT, TAPE_PIN, GPIO_PUPD_UP);
    gpio_set_pupd(ESTOP_PORT, ESTOP_PIN, GPIO_PUPD_UP);

    /* EXTI2 on PC2 for E-stop (active low - trigger on falling edge) */
    RCC_APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG_EXTICR1 = (SYSCFG_EXTICR1 & ~(0xF << 8)) | SYSCFG_EXTICR1_EXTI2_PC;
    EXTI_FTSR |= EXTI_LINE2;
    EXTI_IMR |= EXTI_LINE2;
    NVIC_ISER(EXTI2_IRQn / 32) = (1U << (EXTI2_IRQn % 32));
}

void EXTI2_IRQHandler(void)
{
    if (EXTI_PR & EXTI_LINE2) {
        EXTI_PR = EXTI_LINE2;
        e_stop_isr_flag = true;
    }
}

bool digital_sensors_e_stop_triggered(void)
{
    return e_stop_isr_flag;
}

void digital_sensors_read(tape_presence_data_t *tape, bool *e_stop_active)
{
    if (tape) {
        tape->present = gpio_read(TAPE_PORT, TAPE_PIN);
        tape->valid = true;
    }
    if (e_stop_active) {
        *e_stop_active = !gpio_read(ESTOP_PORT, ESTOP_PIN);  /* Active low */
        if (*e_stop_active)
            e_stop_isr_flag = false;  /* Sensor saw it; no longer need ISR latch */
    }
}
