/**
 * @file stm32f407_regs.h
 * @brief STM32F407xx register definitions (minimal, no HAL dependency).
 */

#ifndef STM32F407_REGS_H
#define STM32F407_REGS_H

#include <stdint.h>

/* Base addresses */
#define PERIPH_BASE        0x40000000U
#define APB1PERIPH_BASE    (PERIPH_BASE + 0x00000)
#define APB2PERIPH_BASE    (PERIPH_BASE + 0x10000)
#define AHB1PERIPH_BASE    (PERIPH_BASE + 0x20000)
#define AHB2PERIPH_BASE    (PERIPH_BASE + 0x10000000U)

#define RCC_BASE           (AHB1PERIPH_BASE + 0x3800)
#define GPIOA_BASE         (AHB1PERIPH_BASE + 0x0000)
#define GPIOB_BASE         (AHB1PERIPH_BASE + 0x0400)
#define GPIOC_BASE         (AHB1PERIPH_BASE + 0x0800)
#define GPIOD_BASE         (AHB1PERIPH_BASE + 0x0C00)

#define I2C1_BASE          (APB1PERIPH_BASE + 0x5400)
#define I2C2_BASE          (APB1PERIPH_BASE + 0x5800)
#define I2C3_BASE          (APB1PERIPH_BASE + 0x5C00)

#define SPI1_BASE          (APB2PERIPH_BASE + 0x3000)
#define SPI2_BASE          (APB1PERIPH_BASE + 0x3800)
#define SPI3_BASE          (APB1PERIPH_BASE + 0x3C00)

#define ADC1_BASE          (APB2PERIPH_BASE + 0x2200)
#define ADC2_BASE          (APB2PERIPH_BASE + 0x2300)
#define ADC3_BASE          (APB2PERIPH_BASE + 0x2400)
#define ADC_CCR            (*(volatile uint32_t *)(APB2PERIPH_BASE + 0x2304))

#define TIM2_BASE          (APB1PERIPH_BASE + 0x0000)
#define TIM3_BASE          (APB1PERIPH_BASE + 0x0400)
#define TIM6_BASE          (APB1PERIPH_BASE + 0x1000)
#define TIM7_BASE          (APB1PERIPH_BASE + 0x1400)

#define DMA1_BASE           (AHB1PERIPH_BASE + 0x6000)
#define DMA2_BASE           (AHB1PERIPH_BASE + 0x6400)

#define SYSCFG_BASE        (APB2PERIPH_BASE + 0x3800)
#define EXTI_BASE          (APB2PERIPH_BASE + 0x3C00)
#define NVIC_BASE          0xE000E100U

/* RCC */
#define RCC_CR             (*(volatile uint32_t *)(RCC_BASE + 0x00))
#define RCC_PLLCFGR        (*(volatile uint32_t *)(RCC_BASE + 0x04))
#define RCC_CFGR           (*(volatile uint32_t *)(RCC_BASE + 0x08))
#define RCC_AHB1ENR        (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define RCC_APB1ENR        (*(volatile uint32_t *)(RCC_BASE + 0x40))
#define RCC_APB2ENR        (*(volatile uint32_t *)(RCC_BASE + 0x44))

/* GPIO */
#define GPIO_MODER(port)   (*(volatile uint32_t *)((port) + 0x00))
#define GPIO_OTYPER(port)  (*(volatile uint32_t *)((port) + 0x04))
#define GPIO_OSPEEDR(port) (*(volatile uint32_t *)((port) + 0x08))
#define GPIO_PUPDR(port)   (*(volatile uint32_t *)((port) + 0x0C))
#define GPIO_IDR(port)     (*(volatile uint32_t *)((port) + 0x10))
#define GPIO_ODR(port)     (*(volatile uint32_t *)((port) + 0x14))
#define GPIO_BSRR(port)    (*(volatile uint32_t *)((port) + 0x18))
#define GPIO_AFR(port,n)   (*(volatile uint32_t *)((port) + 0x20 + (n)*4))

/* I2C */
#define I2C_CR1(i2c)       (*(volatile uint32_t *)((i2c) + 0x00))
#define I2C_CR2(i2c)       (*(volatile uint32_t *)((i2c) + 0x04))
#define I2C_OAR1(i2c)      (*(volatile uint32_t *)((i2c) + 0x08))
#define I2C_SR1(i2c)       (*(volatile uint32_t *)((i2c) + 0x14))
#define I2C_SR2(i2c)       (*(volatile uint32_t *)((i2c) + 0x18))
#define I2C_DR(i2c)        (*(volatile uint32_t *)((i2c) + 0x10))
#define I2C_CCR(i2c)       (*(volatile uint32_t *)((i2c) + 0x1C))
#define I2C_TRISE(i2c)     (*(volatile uint32_t *)((i2c) + 0x20))

/* SPI */
#define SPI_CR1(spi)        (*(volatile uint32_t *)((spi) + 0x00))
#define SPI_CR2(spi)       (*(volatile uint32_t *)((spi) + 0x04))
#define SPI_SR(spi)        (*(volatile uint32_t *)((spi) + 0x08))
#define SPI_DR(spi)        (*(volatile uint32_t *)((spi) + 0x0C))

/* ADC */
#define ADC_SR(adc)        (*(volatile uint32_t *)((adc) + 0x00))
#define ADC_CR1(adc)       (*(volatile uint32_t *)((adc) + 0x04))
#define ADC_CR2(adc)       (*(volatile uint32_t *)((adc) + 0x08))
#define ADC_SMPR1(adc)     (*(volatile uint32_t *)((adc) + 0x0C))
#define ADC_SMPR2(adc)     (*(volatile uint32_t *)((adc) + 0x10))
#define ADC_SQR1(adc)      (*(volatile uint32_t *)((adc) + 0x2C))
#define ADC_SQR2(adc)      (*(volatile uint32_t *)((adc) + 0x30))
#define ADC_SQR3(adc)      (*(volatile uint32_t *)((adc) + 0x34))
#define ADC_DR(adc)        (*(volatile uint32_t *)((adc) + 0x4C))

/* TIM */
#define TIM_CR1(tim)       (*(volatile uint32_t *)((tim) + 0x00))
#define TIM_CR2(tim)       (*(volatile uint32_t *)((tim) + 0x04))
#define TIM_PSC(tim)       (*(volatile uint32_t *)((tim) + 0x28))
#define TIM_ARR(tim)       (*(volatile uint32_t *)((tim) + 0x2C))
#define TIM_CCR1(tim)      (*(volatile uint32_t *)((tim) + 0x34))
#define TIM_CCMR1(tim)     (*(volatile uint32_t *)((tim) + 0x18))
#define TIM_CCER(tim)      (*(volatile uint32_t *)((tim) + 0x20))
#define TIM_BDTR(tim)      (*(volatile uint32_t *)((tim) + 0x44))
#define TIM_DIER(tim)      (*(volatile uint32_t *)((tim) + 0x0C))
#define TIM_EGR(tim)       (*(volatile uint32_t *)((tim) + 0x14))
#define TIM_SR(tim)        (*(volatile uint32_t *)((tim) + 0x10))

/* DMA - Stream n base: dma + 0x10 + n*0x18. SxCR=+0, NDTR=+4, PAR=+8, M0AR=+0xC */
#define DMA_STR_BASE(dma,s)  ((uint32_t)((dma) + 0x10 + (s)*0x18))
#define DMA_SxCR(dma,s)     (*(volatile uint32_t *)(DMA_STR_BASE(dma,s) + 0x00))
#define DMA_SxNDTR(dma,s)   (*(volatile uint32_t *)(DMA_STR_BASE(dma,s) + 0x04))
#define DMA_SxPAR(dma,s)    (*(volatile uint32_t *)(DMA_STR_BASE(dma,s) + 0x08))
#define DMA_SxM0AR(dma,s)   (*(volatile uint32_t *)(DMA_STR_BASE(dma,s) + 0x0C))
#define DMA_LISR(dma)       (*(volatile uint32_t *)((dma) + 0x00))
#define DMA_HISR(dma)       (*(volatile uint32_t *)((dma) + 0x04))
#define DMA_LIFCR(dma)      (*(volatile uint32_t *)((dma) + 0x08))
#define DMA_HIFCR(dma)      (*(volatile uint32_t *)((dma) + 0x0C))
/* DMA request mapping: ADC1=DM2S0Ch0, SPI1_RX=DM2S1Ch3, SPI1_TX=DM2S2Ch3, I2C1_TX=DM1S6Ch1, I2C1_RX=DM1S5Ch1 */
#define DMA2_Stream0_IRQn   56
#define DMA2_Stream1_IRQn   57
#define DMA2_Stream2_IRQn   58
#define DMA1_Stream5_IRQn   47
#define DMA1_Stream6_IRQn   48

/* NVIC */
#define NVIC_ISER(n)       (*(volatile uint32_t *)(NVIC_BASE + 0x000 + (n)*4))
#define NVIC_ICER(n)       (*(volatile uint32_t *)(NVIC_BASE + 0x080 + (n)*4))
#define NVIC_IPR(n)        (*(volatile uint32_t *)(NVIC_BASE + 0x400 + (n)*4))

/* SysTick */
#define SYSTICK_BASE       0xE000E010U
#define SYSTICK_CTRL       (*(volatile uint32_t *)(SYSTICK_BASE + 0x00))
#define SYSTICK_LOAD       (*(volatile uint32_t *)(SYSTICK_BASE + 0x04))
#define SYSTICK_VAL        (*(volatile uint32_t *)(SYSTICK_BASE + 0x08))

/* Bit definitions */
#define RCC_AHB1ENR_GPIOAEN   (1<<0)
#define RCC_AHB1ENR_GPIOBEN   (1<<1)
#define RCC_AHB1ENR_GPIOCEN   (1<<2)
#define RCC_APB1ENR_I2C1EN    (1<<21)
#define RCC_APB1ENR_TIM2EN    (1<<0)
#define RCC_APB1ENR_TIM3EN    (1<<1)
#define RCC_APB1ENR_TIM6EN    (1<<4)
#define RCC_AHB1ENR_DMA1EN    (1<<21)
#define RCC_AHB1ENR_DMA2EN    (1<<22)
#define RCC_APB2ENR_SYSCFGEN  (1<<14)
#define RCC_APB2ENR_SPI1EN    (1<<12)
#define RCC_APB2ENR_ADC1EN    (1<<8)

/* SYSCFG - EXTI line source selection. EXTICR1: EXTI3-0, EXTICR2: EXTI7-4, EXTICR3: EXTI11-8 */
#define SYSCFG_EXTICR1        (*(volatile uint32_t *)(SYSCFG_BASE + 0x08))
#define SYSCFG_EXTICR1_EXTI1_PC  (2U << 4)
#define SYSCFG_EXTICR1_EXTI2_PC  (2U << 8)
#define SYSCFG_EXTICR3        (*(volatile uint32_t *)(SYSCFG_BASE + 0x10))
#define SYSCFG_EXTICR3_EXTI8_PA  (0U << 0)  /* Port A = 0 */

/* EXTI */
#define EXTI_IMR              (*(volatile uint32_t *)(EXTI_BASE + 0x00))
#define EXTI_EMR              (*(volatile uint32_t *)(EXTI_BASE + 0x04))
#define EXTI_RTSR             (*(volatile uint32_t *)(EXTI_BASE + 0x08))
#define EXTI_FTSR             (*(volatile uint32_t *)(EXTI_BASE + 0x0C))
#define EXTI_PR               (*(volatile uint32_t *)(EXTI_BASE + 0x14))
#define EXTI_LINE1            (1U << 1)
#define EXTI_LINE2            (1U << 2)
#define EXTI_LINE8            (1U << 8)

#define EXTI1_IRQn            7
#define EXTI2_IRQn            8
#define EXTI9_5_IRQn          23

/* IWDG - Independent Watchdog (LSI ~32 kHz) */
#define IWDG_BASE            (APB1PERIPH_BASE + 0x3000)
#define IWDG_KR              (*(volatile uint32_t *)(IWDG_BASE + 0x00))
#define IWDG_PR              (*(volatile uint32_t *)(IWDG_BASE + 0x04))
#define IWDG_RLR             (*(volatile uint32_t *)(IWDG_BASE + 0x08))
#define IWDG_SR              (*(volatile uint32_t *)(IWDG_BASE + 0x0C))
#define IWDG_KR_RELOAD       0xAAAAU
#define IWDG_KR_ENABLE_WRITE 0x5555U
#define IWDG_KR_START        0xCCCCU

#define GPIO_MODER_INPUT  0U
#define GPIO_MODER_OUTPUT 1U
#define GPIO_MODER_AF     2U
#define GPIO_MODER_ANALOG 3U

#endif /* STM32F407_REGS_H */
