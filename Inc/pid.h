/**
 * @file pid.h
 * @brief Discrete PID controller with anti-windup and output saturation.
 *
 * Deterministic, fixed-point friendly. No dynamic allocation.
 */

#ifndef PID_H
#define PID_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float kp;
    float ki;
    float kd;
    float dt;           /* Sampling period (s) */
    float out_min;
    float out_max;
    float integral_max; /* Anti-windup limit */
} pid_params_t;

typedef struct {
    pid_params_t params;
    float integral;
    float prev_error;
    float prev_measurement;
    bool  derivative_on_measurement; /* True = filter derivative on measurement */
} pid_ctx_t;

/**
 * @brief Initialize PID context.
 */
void pid_init(pid_ctx_t *ctx, const pid_params_t *params);

/**
 * @brief Reset integral and previous values.
 */
void pid_reset(pid_ctx_t *ctx);

/**
 * @brief Compute control output. Call at fixed dt.
 * @param setpoint Target value
 * @param measurement Current value
 * @return Control output (clamped to out_min..out_max)
 */
float pid_compute(pid_ctx_t *ctx, float setpoint, float measurement);

/**
 * @brief Set output limits.
 */
void pid_set_limits(pid_ctx_t *ctx, float out_min, float out_max);

#endif /* PID_H */
