/**
 * @file esc_hw.c
 * @brief SOES ESC hardware layer for LAN9252 on STM32.
 *
 * Implements ESC_read, ESC_write, ESC_init for SOES stack.
 * Uses CSR (0x000-0xFFF) and PRAM (0x1000+) access per LAN9252 datasheet.
 */

#include "comm/lan9252.h"
#include "platform/stm32f407_regs.h"
#include <string.h>

#define BIT(x) (1U << (x))

/* LAN9252 direct register access - same as lan9252_read_reg/write_reg */
#define ESC_CSR_DATA_REG   0x0300
#define ESC_CSR_CMD_REG    0x0304
#define ESC_PRAM_RD_FIFO       0x0000
#define ESC_PRAM_WR_FIFO       0x0020
#define ESC_PRAM_RD_ADDR_LEN   0x0308
#define ESC_PRAM_RD_CMD_REG    0x030C
#define ESC_PRAM_WR_ADDR_LEN   0x0310
#define ESC_PRAM_WR_CMD_REG    0x0314

#define ESC_CSR_CMD_BUSY   BIT(31)
#define ESC_CSR_CMD_READ   (BIT(31) | BIT(30))
#define ESC_CSR_CMD_WRITE  BIT(31)
#define ESC_CSR_CMD_SIZE(x) ((uint32_t)(x) << 16)

#define ESC_PRAM_CMD_BUSY  BIT(31)
#define ESC_PRAM_CMD_ABORT BIT(30)
#define ESC_PRAM_CMD_CNT(x) (((x) >> 8) & 0x1F)
#define ESC_PRAM_CMD_AVAIL BIT(0)
#define ESC_PRAM_SIZE(x)   ((uint32_t)(x) << 16)
#define ESC_PRAM_ADDR(x)   ((uint32_t)(x) & 0xFFFF)

static void ESC_read_csr(uint16_t address, void *buf, uint16_t len)
{
    uint32_t value = ESC_CSR_CMD_READ | ESC_CSR_CMD_SIZE(len) | address;
    lan9252_write_reg(ESC_CSR_CMD_REG, value);

    while (lan9252_read_reg(ESC_CSR_CMD_REG) & ESC_CSR_CMD_BUSY)
        ;

    value = lan9252_read_reg(ESC_CSR_DATA_REG);
    memcpy(buf, &value, len);
}

static void ESC_write_csr(uint16_t address, const void *buf, uint16_t len)
{
    uint32_t value = 0;
    memcpy(&value, buf, len);
    lan9252_write_reg(ESC_CSR_DATA_REG, value);
    lan9252_write_reg(ESC_CSR_CMD_REG, ESC_CSR_CMD_WRITE | ESC_CSR_CMD_SIZE(len) | address);

    while (lan9252_read_reg(ESC_CSR_CMD_REG) & ESC_CSR_CMD_BUSY)
        ;
}

static void ESC_read_pram(uint16_t address, void *buf, uint16_t len)
{
    lan9252_write_reg(ESC_PRAM_RD_CMD_REG, ESC_PRAM_CMD_ABORT);
    while (lan9252_read_reg(ESC_PRAM_RD_CMD_REG) & ESC_PRAM_CMD_BUSY)
        ;

    lan9252_write_reg(ESC_PRAM_RD_ADDR_LEN, ESC_PRAM_SIZE(len) | ESC_PRAM_ADDR(address));
    lan9252_write_reg(ESC_PRAM_RD_CMD_REG, ESC_PRAM_CMD_BUSY);

    uint8_t *dst = (uint8_t *)buf;
    uint16_t remaining = len;
    uint8_t first_off = address & 3;

    while (remaining > 0) {
        while (!(lan9252_read_reg(ESC_PRAM_RD_CMD_REG) & ESC_PRAM_CMD_AVAIL))
            ;
        uint32_t val = lan9252_read_reg(ESC_PRAM_RD_FIFO);
        uint16_t n = (first_off > 0) ? (4 - first_off) : 4;
        if (n > remaining) n = remaining;
        memcpy(dst, (uint8_t *)&val + first_off, n);
        dst += n;
        remaining -= n;
        first_off = 0;
    }
}

static void ESC_write_pram(uint16_t address, const void *buf, uint16_t len)
{
    lan9252_write_reg(ESC_PRAM_WR_CMD_REG, ESC_PRAM_CMD_ABORT);
    while (lan9252_read_reg(ESC_PRAM_WR_CMD_REG) & ESC_PRAM_CMD_BUSY)
        ;

    lan9252_write_reg(ESC_PRAM_WR_ADDR_LEN, ESC_PRAM_SIZE(len) | ESC_PRAM_ADDR(address));
    lan9252_write_reg(ESC_PRAM_WR_CMD_REG, ESC_PRAM_CMD_BUSY);

    const uint8_t *src = (const uint8_t *)buf;
    uint16_t remaining = len;
    uint8_t first_off = address & 3;

    while (remaining > 0) {
        while (!(lan9252_read_reg(ESC_PRAM_WR_CMD_REG) & ESC_PRAM_CMD_AVAIL))
            ;
        uint32_t val = 0;
        uint16_t n = (first_off > 0) ? (4 - first_off) : 4;
        if (n > remaining) n = remaining;
        memcpy((uint8_t *)&val + first_off, src, n);
        lan9252_write_reg(ESC_PRAM_WR_FIFO, val);
        src += n;
        remaining -= n;
        first_off = 0;
    }
}

void ESC_read(uint16_t address, void *buf, uint16_t len)
{
    if (address >= 0x1000) {
        ESC_read_pram(address, buf, len);
    } else {
        uint8_t *p = (uint8_t *)buf;
        while (len > 0) {
            uint16_t size = (len > 4) ? 4 : len;
            if (address & BIT(0)) size = 1;
            else if (address & BIT(1)) size = (size & BIT(0)) ? 1 : 2;
            else if (size == 3) size = 1;
            ESC_read_csr(address, p, size);
            len -= size;
            p += size;
            address += size;
        }
    }
}

void ESC_write(uint16_t address, const void *buf, uint16_t len)
{
    if (address >= 0x1000) {
        ESC_write_pram(address, buf, len);
    } else {
        const uint8_t *p = (const uint8_t *)buf;
        while (len > 0) {
            uint16_t size = (len > 4) ? 4 : len;
            if (address & BIT(0)) size = 1;
            else if (address & BIT(1)) size = (size & BIT(0)) ? 1 : 2;
            else if (size == 3) size = 1;
            ESC_write_csr(address, p, size);
            len -= size;
            p += size;
            address += size;
        }
    }
}

void ESC_reset(void)
{
}

void ESC_init(const void *config)
{
    (void)config;
    /* LAN9252 already initialized in lan9252_init() before SOES */
}
