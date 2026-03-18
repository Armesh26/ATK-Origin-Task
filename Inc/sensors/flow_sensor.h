/**
 * @file flow_sensor.h
 * @brief YF-S201 flow sensor - pulse counting.
 */

#ifndef FLOW_SENSOR_H
#define FLOW_SENSOR_H

#include "sensor_types.h"
#include <stdint.h>

void flow_sensor_init(void);
void flow_sensor_pulse_inc(void);
void flow_sensor_update(flow_sensor_data_t *out, uint32_t tick_ms);

#endif /* FLOW_SENSOR_H */
