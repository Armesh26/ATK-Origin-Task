/**
 * @file drv8313.h
 * @brief DRV8313 BLDC motor driver for compound pump.
 *
 * Open-loop 6-step commutation. Speed controlled by step rate.
 */

#ifndef DRV8313_H
#define DRV8313_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize DRV8313 (GPIO, nSLEEP high, nRESET high).
 */
void drv8313_init(void);

/**
 * @brief Set pump speed (0–100%). 0 = stopped.
 * @param duty_0_100 Duty 0–100; maps to step rate for open-loop BLDC.
 */
void drv8313_set_speed(float duty_0_100);

/**
 * @brief Advance 6-step commutation. Call every 1 ms from control task.
 */
void drv8313_tick(uint32_t tick_ms);

/**
 * @brief Disable pump (nSLEEP low, all phases off).
 */
void drv8313_disable(void);

/**
 * @brief True if nFAULT is low (fault condition).
 */
bool drv8313_fault(void);

#endif /* DRV8313_H */
