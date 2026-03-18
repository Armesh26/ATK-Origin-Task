/**
 * @file tb6612.h
 * @brief TB6612FNG DC motor driver for tape motor.
 */

#ifndef TB6612_H
#define TB6612_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    TB6612_DIR_CW,
    TB6612_DIR_CCW,
    TB6612_DIR_STOP
} tb6612_dir_t;

void tb6612_init(void);
void tb6612_set_drive(tb6612_dir_t dir, float duty_0_100);
void tb6612_standby(bool standby);

#endif /* TB6612_H */
