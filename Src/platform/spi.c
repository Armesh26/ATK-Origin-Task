/**
 * @file spi.c
 * @brief SPI implementation.
 */

#include "platform/spi.h"
#include "platform/stm32f407_regs.h"
#include "platform/gpio.h"
#include <stddef.h>

#define SPI_TIMEOUT 100000U

static const uint32_t spi_bases[] = { SPI1_BASE, SPI2_BASE, SPI3_BASE };
static const uint32_t rcc_apb_spi_en[] = { (1<<12), (1<<14), (1<<15) };

/* SPI1: PA5 SCK, PA6 MISO, PA7 MOSI, PA4 CS - AF5 */
static void spi1_gpio_init(void)
{
    gpio_enable_clock(GPIO_PORT_A);
    gpio_set_mode(GPIOA_BASE, 5, GPIO_MODE_AF);
    gpio_set_mode(GPIOA_BASE, 6, GPIO_MODE_AF);
    gpio_set_mode(GPIOA_BASE, 7, GPIO_MODE_AF);
    gpio_set_mode(GPIOA_BASE, 4, GPIO_MODE_OUTPUT);
    gpio_set_af(GPIOA_BASE, 5, 5);
    gpio_set_af(GPIOA_BASE, 6, 5);
    gpio_set_af(GPIOA_BASE, 7, 5);
    gpio_set_speed(GPIOA_BASE, 5, GPIO_SPEED_HIGH);
    gpio_set_speed(GPIOA_BASE, 6, GPIO_SPEED_HIGH);
    gpio_set_speed(GPIOA_BASE, 7, GPIO_SPEED_HIGH);
    gpio_write(GPIOA_BASE, 4, true);  /* CS high = deselected */
}

static void spi_gpio_init(spi_inst_t inst)
{
    if (inst == SPI_INST_1) spi1_gpio_init();
    /* Add SPI2/3 if needed */
}

static inline uint32_t spi_base(spi_inst_t inst) { return spi_bases[inst]; }

bool spi_init(spi_inst_t inst, uint32_t max_speed_hz, spi_mode_t mode)
{
    if (inst > SPI_INST_3) return false;
    if (inst == SPI_INST_1)
        RCC_APB2ENR |= rcc_apb_spi_en[inst];
    else
        RCC_APB1ENR |= (1 << (14 + inst));
    spi_gpio_init(inst);

    uint32_t base = spi_base(inst);
    uint32_t pclk = (inst == SPI_INST_1) ? 84000000U : 42000000U;
    uint32_t div = 2;
    while (div < 256 && (pclk / div) > max_speed_hz) div *= 2;
    if (div > 256) div = 256;

    /* BR: 0=/2, 1=/4, 2=/8, 3=/16, 4=/32, 5=/64, 6=/128, 7=/256 */
    uint32_t br = 0;
    for (uint32_t d = 2; d < div; d *= 2) br++;
    if (br > 7) br = 7;

    uint32_t cr1 = (1 << 6)  /* SPE */
        | (br << 3)  /* BR */
        | (1 << 2)  /* MSTR */
        | (0 << 1)  /* CPOL from mode */
        | (0 << 0); /* CPHA from mode */
    if (mode == SPI_MODE_1 || mode == SPI_MODE_3) cr1 |= (1 << 0);
    if (mode == SPI_MODE_2 || mode == SPI_MODE_3) cr1 |= (1 << 1);
    SPI_CR1(base) = cr1;
    return true;
}

void spi_set_cs_manual(uint32_t port_base, uint8_t pin, bool assert)
{
    gpio_write(port_base, pin, !assert);  /* Active low */
}

bool spi_transfer(spi_inst_t inst, const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (inst > SPI_INST_3) return false;
    uint32_t base = spi_base(inst);
    for (uint16_t i = 0; i < len; i++) {
        uint8_t out = tx ? tx[i] : 0xFF;
        uint32_t t = 0;
        while (!(SPI_SR(base) & (1 << 1)) && t < SPI_TIMEOUT) t++;  /* TXE */
        if (t >= SPI_TIMEOUT) return false;
        SPI_DR(base) = out;
        t = 0;
        while (!(SPI_SR(base) & (1 << 0)) && t < SPI_TIMEOUT) t++;  /* RXNE */
        if (t >= SPI_TIMEOUT) return false;
        uint8_t in = (uint8_t)SPI_DR(base);
        if (rx) rx[i] = in;
    }
    return true;
}

uint8_t spi_transfer_byte(spi_inst_t inst, uint8_t byte)
{
    uint8_t buf;
    spi_transfer(inst, &byte, &buf, 1);
    return buf;
}

/* SPI1: DMA2 Stream2 (TX) Ch3, Stream1 (RX) Ch3 */
#define SPI1_DMA_TX_STR  2
#define SPI1_DMA_RX_STR  1
#define SPI1_DMA_CH      3
#define SPI_DMA_TIMEOUT  100000U
#define SPI_DMA_FF_BUF_SIZE 256
static uint8_t spi_dma_ff_buf[SPI_DMA_FF_BUF_SIZE];  /* 0xFF for read-only */
static uint8_t spi_dma_dummy_buf[SPI_DMA_FF_BUF_SIZE];  /* discard RX when write-only */

/* DMA2: S0,S1,S2,S3 in LISR. TCIF0=5, TCIF1=11, TCIF2=21, TCIF3=27 */
#define DMA2_TCIF1  (1U << 11)
#define DMA2_TCIF2  (1U << 21)

static void spi1_dma_wait_tx(void)
{
    for (uint32_t i = 0; i < SPI_DMA_TIMEOUT; i++) {
        if (DMA_LISR(DMA2_BASE) & DMA2_TCIF2) return;
    }
}

static void spi1_dma_wait_rx(void)
{
    for (uint32_t i = 0; i < SPI_DMA_TIMEOUT; i++) {
        if (DMA_LISR(DMA2_BASE) & DMA2_TCIF1) return;
    }
}

bool spi_transfer_dma(spi_inst_t inst, const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (inst != SPI_INST_1 || len == 0) return false;
    if (!tx && len > SPI_DMA_FF_BUF_SIZE) return spi_transfer(inst, NULL, rx, len);
    uint32_t base = spi_base(inst);

    if (!tx) {
        for (uint16_t i = 0; i < len && i < SPI_DMA_FF_BUF_SIZE; i++) spi_dma_ff_buf[i] = 0xFF;
        tx = spi_dma_ff_buf;
    }

    RCC_AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    DMA_SxCR(DMA2_BASE, SPI1_DMA_TX_STR) &= ~1;
    DMA_SxCR(DMA2_BASE, SPI1_DMA_RX_STR) &= ~1;
    while (DMA_SxCR(DMA2_BASE, SPI1_DMA_TX_STR) & 1) { }
    while (DMA_SxCR(DMA2_BASE, SPI1_DMA_RX_STR) & 1) { }

    DMA_LIFCR(DMA2_BASE) = (0x3FU << (SPI1_DMA_TX_STR * 6)) | (0x3FU << (SPI1_DMA_RX_STR * 6));

    DMA_SxPAR(DMA2_BASE, SPI1_DMA_TX_STR) = (uint32_t)&SPI_DR(base);
    DMA_SxM0AR(DMA2_BASE, SPI1_DMA_TX_STR) = (uint32_t)tx;
    DMA_SxNDTR(DMA2_BASE, SPI1_DMA_TX_STR) = len;
    DMA_SxCR(DMA2_BASE, SPI1_DMA_TX_STR) = (SPI1_DMA_CH << 25) | (0 << 13) | (1 << 10) | (1 << 8);

    /* RX: periph-to-mem, 8bit, inc mem */
    DMA_SxPAR(DMA2_BASE, SPI1_DMA_RX_STR) = (uint32_t)&SPI_DR(base);
    DMA_SxM0AR(DMA2_BASE, SPI1_DMA_RX_STR) = (uint32_t)(rx ? rx : spi_dma_dummy_buf);
    DMA_SxNDTR(DMA2_BASE, SPI1_DMA_RX_STR) = len;
    DMA_SxCR(DMA2_BASE, SPI1_DMA_RX_STR) = (SPI1_DMA_CH << 25) | (1 << 13) | (1 << 10) | (1 << 8);

    SPI_CR2(base) |= (1 << 1) | (1 << 0);  /* TXDMAEN, RXDMAEN */

    DMA_SxCR(DMA2_BASE, SPI1_DMA_RX_STR) |= 1;
    DMA_SxCR(DMA2_BASE, SPI1_DMA_TX_STR) |= 1;

    spi1_dma_wait_tx();
    spi1_dma_wait_rx();

    DMA_SxCR(DMA2_BASE, SPI1_DMA_TX_STR) &= ~1;
    DMA_SxCR(DMA2_BASE, SPI1_DMA_RX_STR) &= ~1;
    SPI_CR2(base) &= ~((1 << 1) | (1 << 0));
    return true;
}
