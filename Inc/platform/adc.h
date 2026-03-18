/**
 * @file adc.h
 * @brief ADC abstraction for STM32F407.
 */

#ifndef PLATFORM_ADC_H
#define PLATFORM_ADC_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ADC_INST_1 = 0,
    ADC_INST_2,
    ADC_INST_3
} adc_inst_t;

bool adc_init(adc_inst_t inst);
void adc_start_conversion(adc_inst_t inst, uint8_t channel);
bool adc_is_ready(adc_inst_t inst);
uint16_t adc_get_value(adc_inst_t inst);
uint16_t adc_read_channel(adc_inst_t inst, uint8_t channel);

/* DMA-based: start sequence, results in buf when complete */
bool adc_dma_init(adc_inst_t inst, uint16_t *buf, uint8_t num_channels);
void adc_dma_start(adc_inst_t inst);
bool adc_dma_ready(adc_inst_t inst);

#endif /* PLATFORM_ADC_H */
