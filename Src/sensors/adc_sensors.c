/**
 * @file adc_sensors.c
 * @brief ADC wrappers for pressure (MPX5010) and current (ACS712 x2) - DMA.
 */

#include "sensors/sensor_types.h"
#include "platform/adc.h"
#include "app_config.h"

static uint16_t adc_dma_buf[ADC_NUM_CHANNELS];
static bool adc_dma_inited;
static float last_pressure_kpa;
static float last_tape_current_a;
static float last_pump_current_a;
static bool last_valid;

void adc_sensors_init(void)
{
    if (!adc_dma_inited) {
        adc_dma_init(ADC_INST_1, adc_dma_buf, ADC_NUM_CHANNELS);
        adc_dma_inited = true;
    }
}

/* Call once per poll cycle - DMA reads all channels in one transfer */
void adc_sensors_update(void)
{
    if (!adc_dma_inited) adc_sensors_init();
    adc_dma_start(ADC_INST_1);
    while (!adc_dma_ready(ADC_INST_1)) { }
    float v0 = (float)adc_dma_buf[0] / 4095.0f * 3.3f;
    float v1 = (float)adc_dma_buf[1] / 4095.0f * 3.3f;
    last_pressure_kpa = (v0 - 0.2f) / 0.45f;
    last_tape_current_a = (v1 - 1.65f) / 0.1f;
    if (ADC_NUM_CHANNELS >= 3) {
        float v2 = (float)adc_dma_buf[2] / 4095.0f * 3.3f;
        last_pump_current_a = (v2 - 1.65f) / 0.1f;
    } else {
        last_pump_current_a = 0.0f;
    }
    last_valid = true;
}

/* MPX5010: P_kPa = (Vout - 0.2) / 0.45 */
void adc_sensors_read_pressure(pressure_sensor_data_t *out)
{
    if (!out) return;
    if (!last_valid) adc_sensors_update();
    out->pressure_kpa = last_pressure_kpa;
    out->valid = last_valid;
}

/* ACS712 20A: I = (Vout - VCC/2) / 0.1 - tape motor current */
void adc_sensors_read_current(current_sensor_data_t *out)
{
    if (!out) return;
    if (!last_valid) adc_sensors_update();
    out->current_a = last_tape_current_a;
    out->valid = last_valid;
}

/* Pump motor current (for cascaded flow control) */
void adc_sensors_read_pump_current(float *current_a)
{
    if (!current_a) return;
    if (!last_valid) adc_sensors_update();
    *current_a = last_pump_current_a;
}
