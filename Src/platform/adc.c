/**
 * @file adc.c
 * @brief ADC implementation with DMA support.
 */

#include "platform/adc.h"
#include "platform/stm32f407_regs.h"
#include "platform/gpio.h"

static const uint32_t adc_bases[] = { ADC1_BASE, ADC2_BASE, ADC3_BASE };
#define ADC_DMA_STREAM  0
#define ADC_DMA_CHAN    0

static uint16_t *adc_dma_buf;
static uint8_t adc_dma_count;

/* ADC1: PA0 Ch0, PA1 Ch1, PA2 Ch2 - analog */
static void adc1_gpio_init(void)
{
    gpio_enable_clock(GPIO_PORT_A);
    gpio_set_mode(GPIOA_BASE, 0, GPIO_MODE_ANALOG);
    gpio_set_mode(GPIOA_BASE, 1, GPIO_MODE_ANALOG);
    gpio_set_mode(GPIOA_BASE, 2, GPIO_MODE_ANALOG);
}

static inline uint32_t adc_base(adc_inst_t inst) { return adc_bases[inst]; }

bool adc_init(adc_inst_t inst)
{
    if (inst > ADC_INST_3) return false;
    RCC_APB2ENR |= RCC_APB2ENR_ADC1EN;
    if (inst == ADC_INST_1) adc1_gpio_init();

    uint32_t base = adc_base(inst);
    ADC_CR2(base) |= 1;   /* ADON */
    for (volatile int i = 0; i < 1000; i++) { }
    ADC_CR2(base) |= (1 << 2);  /* CAL */
    while (ADC_CR2(base) & (1 << 2)) { }
    ADC_SMPR2(base) = (7 << 0) | (7 << 3) | (7 << 6);  /* 480 cycles for Ch0, Ch1, Ch2 */
    return true;
}

bool adc_dma_init(adc_inst_t inst, uint16_t *buf, uint8_t num_channels)
{
    if (inst != ADC_INST_1 || !buf || num_channels == 0 || num_channels > 16) return false;
    adc_init(inst);

    RCC_AHB1ENR |= RCC_AHB1ENR_DMA2EN;
    adc_dma_buf = buf;
    adc_dma_count = num_channels;

    /* DMA2 Stream0 Ch0 = ADC1. Disable stream first */
    DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) = 0;
    while (DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) & 1) { }
    DMA_LIFCR(DMA2_BASE) = 0x3FU;  /* Clear all flags for stream 0 */

    DMA_SxPAR(DMA2_BASE, ADC_DMA_STREAM) = (uint32_t)&ADC_DR(ADC1_BASE);
    DMA_SxM0AR(DMA2_BASE, ADC_DMA_STREAM) = (uint32_t)buf;
    DMA_SxNDTR(DMA2_BASE, ADC_DMA_STREAM) = num_channels;

    /* CHSEL=0, MSIZE=01 16bit, PSIZE=01 16bit, DIR=0 periph-to-mem, CIRC=0, MINC=1, PINC=0, EN=0 */
    uint32_t cr = (ADC_DMA_CHAN << 25) | (1 << 13) | (1 << 11) | (1 << 10);
    DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) = cr;

    uint32_t base = adc_base(inst);
    ADC_CR2(base) |= (1 << 8);   /* DMA enable */
    ADC_CR2(base) &= ~(1 << 1);  /* Single conversion mode (trigger each) */
    ADC_SQR1(base) = (num_channels - 1) << 20;  /* L = num-1 */
    if (num_channels == 2) {
        ADC_SQR3(base) = (1U << 5) | 0U;  /* SQ2=Ch1, SQ1=Ch0 */
    } else if (num_channels >= 3) {
        ADC_SQR3(base) = (2U << 10) | (1U << 5) | 0U;  /* SQ3=Ch2, SQ2=Ch1, SQ1=Ch0 */
    }
    return true;
}

void adc_dma_start(adc_inst_t inst)
{
    if (inst != ADC_INST_1) return;
    DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) &= ~1;  /* Disable */
    while (DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) & 1) { }
    DMA_LIFCR(DMA2_BASE) = (1 << 5);  /* Clear TCIF0 */
    DMA_SxNDTR(DMA2_BASE, ADC_DMA_STREAM) = adc_dma_count;
    DMA_SxCR(DMA2_BASE, ADC_DMA_STREAM) |= 1;   /* Enable */
    ADC_CR2(ADC1_BASE) |= (1 << 30);            /* SWSTART */
}

bool adc_dma_ready(adc_inst_t inst)
{
    if (inst != ADC_INST_1) return false;
    return (DMA_LISR(DMA2_BASE) & (1 << 5)) != 0;  /* TCIF0 */
}

void adc_start_conversion(adc_inst_t inst, uint8_t channel)
{
    uint32_t base = adc_base(inst);
    ADC_SQR3(base) = channel;
    ADC_SQR1(base) = 0;  /* 1 conversion */
    ADC_CR2(base) |= (1 << 30);  /* SWSTART */
}

bool adc_is_ready(adc_inst_t inst)
{
    return (ADC_SR(adc_base(inst)) & 1) != 0;  /* EOC */
}

uint16_t adc_get_value(adc_inst_t inst)
{
    return (uint16_t)ADC_DR(adc_base(inst));
}

uint16_t adc_read_channel(adc_inst_t inst, uint8_t channel)
{
    adc_start_conversion(inst, channel);
    while (!adc_is_ready(inst)) { }
    return adc_get_value(inst);
}
