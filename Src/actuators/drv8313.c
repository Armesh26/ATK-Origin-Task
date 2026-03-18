/**
 * @file drv8313.c
 * @brief DRV8313 BLDC driver – open-loop 6-step commutation.
 */

#include "actuators/drv8313.h"
#include "platform/gpio.h"
#include "app_config.h"

/* 6-step commutation table (CW). EN1/2/3, IN1/2/3 per step. */
static const struct {
    uint8_t en1, en2, en3;
    uint8_t in1, in2, in3;
} step_table[6] = {
    {1, 1, 0, 1, 0, 0},  /* A+ B- C off */
    {1, 0, 1, 1, 0, 0},  /* A+ C- B off */
    {0, 1, 1, 0, 1, 0},  /* B+ C- A off */
    {1, 1, 0, 0, 1, 0},  /* B+ A- C off */
    {1, 0, 1, 0, 0, 1},  /* C+ A- B off */
    {0, 1, 1, 0, 0, 1},  /* C+ B- A off */
};

#define DRV_IN1_BASE   gpio_port_base(GPIO_DRV8313_IN1_PORT)
#define DRV_IN1_PIN    GPIO_DRV8313_IN1_PIN
#define DRV_IN2_BASE   gpio_port_base(GPIO_DRV8313_IN2_PORT)
#define DRV_IN2_PIN    GPIO_DRV8313_IN2_PIN
#define DRV_IN3_BASE   gpio_port_base(GPIO_DRV8313_IN3_PORT)
#define DRV_IN3_PIN    GPIO_DRV8313_IN3_PIN
#define DRV_EN1_BASE   gpio_port_base(GPIO_DRV8313_EN1_PORT)
#define DRV_EN1_PIN    GPIO_DRV8313_EN1_PIN
#define DRV_EN2_BASE   gpio_port_base(GPIO_DRV8313_EN2_PORT)
#define DRV_EN2_PIN    GPIO_DRV8313_EN2_PIN
#define DRV_EN3_BASE   gpio_port_base(GPIO_DRV8313_EN3_PORT)
#define DRV_EN3_PIN    GPIO_DRV8313_EN3_PIN
#define DRV_NSLEEP_BASE gpio_port_base(GPIO_DRV8313_NSLEEP_PORT)
#define DRV_NSLEEP_PIN  GPIO_DRV8313_NSLEEP_PIN
#define DRV_NRESET_BASE gpio_port_base(GPIO_DRV8313_NRESET_PORT)
#define DRV_NRESET_PIN  GPIO_DRV8313_NRESET_PIN
#define DRV_NFAULT_BASE gpio_port_base(GPIO_DRV8313_NFAULT_PORT)
#define DRV_NFAULT_PIN  GPIO_DRV8313_NFAULT_PIN

static uint8_t step_idx;
static float current_duty;
static uint32_t step_counter;
static uint32_t step_interval;  /* Ticks per step; 0 = stopped */

/* Step rate: duty 0–100 maps to ~0–60 steps/sec (tune for pump) */
#define STEPS_PER_REV        6U
#define MAX_STEPS_PER_SEC    120U
#define CONTROL_TICKS_PER_SEC 1000U

static void apply_step(void)
{
    const uint8_t s = step_idx % 6;
    gpio_write(DRV_EN1_BASE, DRV_EN1_PIN, step_table[s].en1);
    gpio_write(DRV_EN2_BASE, DRV_EN2_PIN, step_table[s].en2);
    gpio_write(DRV_EN3_BASE, DRV_EN3_PIN, step_table[s].en3);
    gpio_write(DRV_IN1_BASE, DRV_IN1_PIN, step_table[s].in1);
    gpio_write(DRV_IN2_BASE, DRV_IN2_PIN, step_table[s].in2);
    gpio_write(DRV_IN3_BASE, DRV_IN3_PIN, step_table[s].in3);
}

void drv8313_init(void)
{
    gpio_enable_clock(GPIO_DRV8313_IN1_PORT);
    gpio_enable_clock(GPIO_DRV8313_NSLEEP_PORT);
    gpio_enable_clock(GPIO_DRV8313_NFAULT_PORT);

    gpio_set_mode(DRV_IN1_BASE, DRV_IN1_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_IN2_BASE, DRV_IN2_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_IN3_BASE, DRV_IN3_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_EN1_BASE, DRV_EN1_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_EN2_BASE, DRV_EN2_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_EN3_BASE, DRV_EN3_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_NSLEEP_BASE, DRV_NSLEEP_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_NRESET_BASE, DRV_NRESET_PIN, GPIO_MODE_OUTPUT);
    gpio_set_mode(DRV_NFAULT_BASE, DRV_NFAULT_PIN, GPIO_MODE_INPUT);
    gpio_set_pupd(DRV_NFAULT_BASE, DRV_NFAULT_PIN, GPIO_PUPD_UP);

    gpio_write(DRV_IN1_BASE, DRV_IN1_PIN, false);
    gpio_write(DRV_IN2_BASE, DRV_IN2_PIN, false);
    gpio_write(DRV_IN3_BASE, DRV_IN3_PIN, false);
    gpio_write(DRV_EN1_BASE, DRV_EN1_PIN, false);
    gpio_write(DRV_EN2_BASE, DRV_EN2_PIN, false);
    gpio_write(DRV_EN3_BASE, DRV_EN3_PIN, false);
    gpio_write(DRV_NSLEEP_BASE, DRV_NSLEEP_PIN, false);  /* Sleep = safe default */
    gpio_write(DRV_NRESET_BASE, DRV_NRESET_PIN, true);  /* Not in reset */

    step_idx = 0;
    current_duty = 0.0f;
    step_counter = 0;
    step_interval = 0;
}

void drv8313_set_speed(float duty_0_100)
{
    if (duty_0_100 < 0.0f) duty_0_100 = 0.0f;
    if (duty_0_100 > 100.0f) duty_0_100 = 100.0f;
    current_duty = duty_0_100;

    if (duty_0_100 < 1.0f) {
        gpio_write(DRV_NSLEEP_BASE, DRV_NSLEEP_PIN, false);
        step_interval = 0;
        return;
    }

    gpio_write(DRV_NSLEEP_BASE, DRV_NSLEEP_PIN, true);

    /* Map duty to step interval: duty 100% -> ~8 ticks/step (~120 steps/s) */
    uint32_t steps_per_sec = (uint32_t)((duty_0_100 / 100.0f) * (float)MAX_STEPS_PER_SEC);
    if (steps_per_sec < 1) steps_per_sec = 1;
    step_interval = CONTROL_TICKS_PER_SEC / (STEPS_PER_REV * steps_per_sec);
    if (step_interval < 1) step_interval = 1;
}

/**
 * @brief Call from control task every 1 ms. Advances 6-step when interval elapsed.
 */
void drv8313_tick(uint32_t tick_ms)
{
    (void)tick_ms;
    if (step_interval == 0) return;

    step_counter++;
    if (step_counter >= step_interval) {
        step_counter = 0;
        step_idx++;
        apply_step();
    }
}

void drv8313_disable(void)
{
    current_duty = 0.0f;
    step_interval = 0;
    gpio_write(DRV_NSLEEP_BASE, DRV_NSLEEP_PIN, false);
    gpio_write(DRV_EN1_BASE, DRV_EN1_PIN, false);
    gpio_write(DRV_EN2_BASE, DRV_EN2_PIN, false);
    gpio_write(DRV_EN3_BASE, DRV_EN3_PIN, false);
    gpio_write(DRV_IN1_BASE, DRV_IN1_PIN, false);
    gpio_write(DRV_IN2_BASE, DRV_IN2_PIN, false);
    gpio_write(DRV_IN3_BASE, DRV_IN3_PIN, false);
}

bool drv8313_fault(void)
{
    return !gpio_read(DRV_NFAULT_BASE, DRV_NFAULT_PIN);  /* nFAULT active low */
}
