/**
 * @file pressure_output.c
 * @brief Proportional pressure regulator - PWM output for 0-5V/10V.
 */

#include "actuators/pressure_output.h"
#include "platform/pwm.h"
#include "app_config.h"
#include <stdbool.h>

/* PWM_TIM_PRESSURE = TIM3 CH1 on PB4. RC filter for analog output. */
#define PRESSURE_PWM_FREQ_HZ  1000U   /* Low freq for easy RC filtering */

static float last_pressure;
static bool inited;

static void write_pressure_output(float duty_pct)
{
    if (duty_pct < 0.0f) duty_pct = 0.0f;
    if (duty_pct > 100.0f) duty_pct = 100.0f;
    pwm_set_duty(PWM_TIM_PUMP, 1, duty_pct);
}

void pressure_output_init(void)
{
    if (inited) return;
    pwm_init(PWM_TIM_PUMP, PRESSURE_PWM_FREQ_HZ);  /* TIM3 CH1 PB4 → pressure regulator */
    pwm_set_duty(PWM_TIM_PUMP, 1, 0.0f);
    last_pressure = 0.0f;
    inited = true;
}

void set_pressure(float pressure_normalized)
{
    if (!inited) pressure_output_init();

    /* Clamp to safe limits */
    if (pressure_normalized < 0.0f) pressure_normalized = 0.0f;
    if (pressure_normalized > 1.0f) pressure_normalized = 1.0f;

    /* Rate limit for smooth ramp-down (e.g. HOLD, RETRACT) */
    float dt = (float)CONTROL_LOOP_PERIOD_MS / 1000.0f;
    float max_delta = PRESSURE_RAMP_MAX_PER_SEC * dt;
    float delta = pressure_normalized - last_pressure;
    if (delta > max_delta) delta = max_delta;
    else if (delta < -max_delta) delta = -max_delta;
    last_pressure += delta;

    /* Map 0-1 to 0-100% PWM. voltage = duty/100 * VCC (3.3V); external circuit for 5V/10V. */
    float duty_pct = last_pressure * 100.0f;
    write_pressure_output(duty_pct);
}

void pressure_output_disable(void)
{
    last_pressure = 0.0f;
    write_pressure_output(0.0f);
}
