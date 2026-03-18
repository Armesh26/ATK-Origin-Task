/**
 * @file digital_sensors.h
 * @brief Tape presence and E-stop.
 */

#ifndef DIGITAL_SENSORS_H
#define DIGITAL_SENSORS_H

#include "sensor_types.h"
#include <stdbool.h>

void digital_sensors_init(void);
void digital_sensors_read(tape_presence_data_t *tape, bool *e_stop_active);

/** @brief True if E-stop was triggered by EXTI (fast path). Cleared when sensor task observes it. */
bool digital_sensors_e_stop_triggered(void);

#endif /* DIGITAL_SENSORS_H */
