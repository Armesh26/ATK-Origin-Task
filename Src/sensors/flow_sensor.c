/**
 * @file flow_sensor.c
 * @brief YF-S201 flow sensor - pulse counting.
 *
 * Flow (ml/min) = (pulse_count / dt_s) * (1000/11)
 * K=11 for YF-S201: F_Hz = 11 * Q_L_per_min
 *
 * EXTI on PC1 counts pulses in flow_sensor_pulse_inc().
 */

#include "sensors/flow_sensor.h"
#include "platform/gpio.h"
#include "platform/stm32f407_regs.h"
#include "app_config.h"
#include <string.h>

#define FLOW_PORT  gpio_port_base(GPIO_FLOW_SENSOR_PORT)
#define FLOW_PIN   GPIO_FLOW_SENSOR_PIN

static volatile uint32_t flow_pulse_count;
static uint32_t flow_last_count;
static uint32_t flow_last_tick_ms;

void flow_sensor_init(void)
{
    gpio_enable_clock(GPIO_PORT_C);
    gpio_set_mode(FLOW_PORT, FLOW_PIN, GPIO_MODE_INPUT);
    gpio_set_pupd(FLOW_PORT, FLOW_PIN, GPIO_PUPD_UP);
    flow_pulse_count = 0;
    flow_last_count = 0;
    flow_last_tick_ms = 0;

    /* EXTI1 on PC1 for pulse counting */
    RCC_APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG_EXTICR1 = (SYSCFG_EXTICR1 & ~(0xF << 4)) | SYSCFG_EXTICR1_EXTI1_PC;
    EXTI_RTSR |= EXTI_LINE1;
    EXTI_IMR |= EXTI_LINE1;
    NVIC_ISER(EXTI1_IRQn / 32) = (1U << (EXTI1_IRQn % 32));
}

void EXTI1_IRQHandler(void)
{
    if (EXTI_PR & EXTI_LINE1) {
        EXTI_PR = EXTI_LINE1;
        flow_sensor_pulse_inc();
    }
}

void flow_sensor_pulse_inc(void)
{
    flow_pulse_count++;
}

void flow_sensor_update(flow_sensor_data_t *out, uint32_t tick_ms)
{
    if (!out) return;
    uint32_t count = flow_pulse_count;
    uint32_t dt_ms = tick_ms - flow_last_tick_ms;
    flow_last_tick_ms = tick_ms;

    if (dt_ms == 0) {
        out->valid = false;
        return;
    }
    float dt_s = (float)dt_ms / 1000.0f;
    uint32_t pulses = count - flow_last_count;
    flow_last_count = count;

    float freq_hz = (float)pulses / dt_s;
    float flow_L_per_min = freq_hz / 11.0f;
    out->flow_ml_min = flow_L_per_min * 1000.0f;
    out->pulse_count = count;
    out->valid = true;
}
