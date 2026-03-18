/**
 * @file spi.h
 * @brief SPI abstraction for STM32F407.
 */

#ifndef PLATFORM_SPI_H
#define PLATFORM_SPI_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SPI_INST_1 = 0,
    SPI_INST_2,
    SPI_INST_3
} spi_inst_t;

typedef enum {
    SPI_MODE_0,  /* CPOL=0, CPHA=0 */
    SPI_MODE_1,
    SPI_MODE_2,
    SPI_MODE_3
} spi_mode_t;

bool spi_init(spi_inst_t inst, uint32_t max_speed_hz, spi_mode_t mode);
void spi_set_cs_manual(uint32_t port_base, uint8_t pin, bool assert);
bool spi_transfer(spi_inst_t inst, const uint8_t *tx, uint8_t *rx, uint16_t len);
uint8_t spi_transfer_byte(spi_inst_t inst, uint8_t byte);

/* DMA transfer - blocking until complete. Use for larger transfers. */
bool spi_transfer_dma(spi_inst_t inst, const uint8_t *tx, uint8_t *rx, uint16_t len);

#endif /* PLATFORM_SPI_H */
