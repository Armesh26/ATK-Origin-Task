/**
 * @file adc_sensors.h
 * @brief ADC wrappers for pressure and current sensors.
 */

#ifndef ADC_SENSORS_H
#define ADC_SENSORS_H

#include "sensor_types.h"

void adc_sensors_init(void);
void adc_sensors_update(void);  /* DMA read all channels - call once per poll */
void adc_sensors_read_pressure(pressure_sensor_data_t *out);
void adc_sensors_read_current(current_sensor_data_t *out);
void adc_sensors_read_pump_current(float *current_a);

#endif /* ADC_SENSORS_H */
