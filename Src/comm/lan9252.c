/**
 * @file lan9252.c
 * @brief LAN9252 SPI driver - READ/FASTREAD/WRITE at 30 MHz.
 */

#include "comm/lan9252.h"
#include "platform/spi.h"
#include "platform/gpio.h"
#include "platform/stm32f407_regs.h"
#include <string.h>

#define SPI_CS_PORT GPIOA_BASE
#define SPI_CS_PIN  4
#define BYTE_TEST_VAL 0x87654321
#define INIT_TIMEOUT 1000000

static bool lan9252_cs(bool assert)
{
    gpio_write(SPI_CS_PORT, SPI_CS_PIN, !assert);
    return true;
}

bool lan9252_init(void)
{
    gpio_enable_clock(GPIO_PORT_A);
    gpio_set_mode(SPI_CS_PORT, SPI_CS_PIN, GPIO_MODE_OUTPUT);
    gpio_write(SPI_CS_PORT, SPI_CS_PIN, true);

    spi_init(SPI_INST_1, 30000000, SPI_MODE_0);

    for (uint32_t i = 0; i < INIT_TIMEOUT; i++) {
        uint32_t v = lan9252_read_reg(LAN9252_BYTE_TEST);
        if (v == BYTE_TEST_VAL) break;
        if (i == INIT_TIMEOUT - 1) return false;
    }

    for (uint32_t i = 0; i < INIT_TIMEOUT; i++) {
        uint32_t hw = lan9252_read_reg(LAN9252_HW_CFG);
        if (hw & LAN9252_READY_BIT) return true;
        if (i == INIT_TIMEOUT - 1) return false;
    }
    return true;
}

uint32_t lan9252_read_reg(uint16_t addr)
{
    uint8_t cmd = 0x03;  /* READ */
    uint8_t tx[7] = { cmd, (uint8_t)(addr >> 8), (uint8_t)(addr & 0xFF), 0, 0, 0, 0 };
    uint8_t rx[7];

    lan9252_cs(true);
    spi_transfer_dma(SPI_INST_1, tx, rx, 7);
    lan9252_cs(false);

    return (uint32_t)rx[3] | ((uint32_t)rx[4] << 8) | ((uint32_t)rx[5] << 16) | ((uint32_t)rx[6] << 24);
}

bool lan9252_write_reg(uint16_t addr, uint32_t val)
{
    uint8_t buf[7] = {
        0x02, (uint8_t)(addr >> 8), (uint8_t)(addr & 0xFF),
        (uint8_t)(val & 0xFF), (uint8_t)((val >> 8) & 0xFF),
        (uint8_t)((val >> 16) & 0xFF), (uint8_t)((val >> 24) & 0xFF)
    };

    lan9252_cs(true);
    spi_transfer_dma(SPI_INST_1, buf, NULL, 7);
    lan9252_cs(false);
    return true;
}

bool lan9252_read(uint16_t addr, uint8_t *buf, uint16_t len)
{
    if (!buf) return false;
    for (uint16_t i = 0; i < len; i += 4) {
        uint32_t v = lan9252_read_reg(addr + i);
        uint16_t n = (len - i) < 4 ? (len - i) : 4;
        memcpy(buf + i, &v, n);
    }
    return true;
}

bool lan9252_write(uint16_t addr, const uint8_t *buf, uint16_t len)
{
    if (!buf) return false;
    for (uint16_t i = 0; i < len; i += 4) {
        uint32_t v = 0;
        uint16_t n = (len - i) < 4 ? (len - i) : 4;
        memcpy(&v, buf + i, n);
        lan9252_write_reg(addr + i, v);
    }
    return true;
}
