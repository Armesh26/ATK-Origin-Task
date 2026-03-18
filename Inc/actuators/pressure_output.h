/**
 * @file pressure_output.h
 * @brief Proportional pressure regulator output (e.g. SMC ITV2030).
 *
 * Replaces binary solenoid with continuous 0-100% pressure command.
 * Output: PWM → RC filter → 0-5V (or 0-10V) to regulator.
 */

#ifndef PRESSURE_OUTPUT_H
#define PRESSURE_OUTPUT_H

/**
 * @brief Initialize pressure output (PWM channel).
 */
void pressure_output_init(void);

/**
 * @brief Set pressure command (0.0 = min, 1.0 = max).
 * Clamped to safe limits. Rate-limited for smooth transitions.
 */
void set_pressure(float pressure_normalized);

/**
 * @brief Immediately set pressure to zero (e.g. FAULT state).
 */
void pressure_output_disable(void);

#endif /* PRESSURE_OUTPUT_H */
