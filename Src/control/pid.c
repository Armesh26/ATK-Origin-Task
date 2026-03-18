/**
 * @file pid.c
 * @brief Discrete PID with anti-windup.
 */

#include "pid.h"
#include <string.h>

void pid_init(pid_ctx_t *ctx, const pid_params_t *params)
{
    if (!ctx || !params) return;
    memcpy(&ctx->params, params, sizeof(pid_params_t));
    ctx->integral = 0.0f;
    ctx->prev_error = 0.0f;
    ctx->prev_measurement = 0.0f;
}

void pid_reset(pid_ctx_t *ctx)
{
    if (!ctx) return;
    ctx->integral = 0.0f;
    ctx->prev_error = 0.0f;
    ctx->prev_measurement = 0.0f;
}

float pid_compute(pid_ctx_t *ctx, float setpoint, float measurement)
{
    if (!ctx) return 0.0f;

    float error = setpoint - measurement;
    float dt = ctx->params.dt;
    if (dt <= 0.0f) dt = 0.001f;

    ctx->integral += error * dt;
    if (ctx->integral > ctx->params.integral_max)
        ctx->integral = ctx->params.integral_max;
    else if (ctx->integral < -ctx->params.integral_max)
        ctx->integral = -ctx->params.integral_max;

    float derivative;
    if (ctx->derivative_on_measurement)
        derivative = -(measurement - ctx->prev_measurement) / dt;
    else
        derivative = (error - ctx->prev_error) / dt;

    ctx->prev_error = error;
    ctx->prev_measurement = measurement;

    float out = ctx->params.kp * error + ctx->params.ki * ctx->integral +
                ctx->params.kd * derivative;

    if (out <= ctx->params.out_min) return ctx->params.out_min;
    if (out >= ctx->params.out_max) return ctx->params.out_max;
    return out;
}

void pid_set_limits(pid_ctx_t *ctx, float out_min, float out_max)
{
    if (!ctx) return;
    ctx->params.out_min = out_min;
    ctx->params.out_max = out_max;
}
