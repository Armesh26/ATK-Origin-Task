/**
 * @file i2c.c
 * @brief I2C implementation (blocking).
 */

#include "platform/i2c.h"
#include "platform/stm32f407_regs.h"
#include "platform/gpio.h"
#include <stddef.h>

#define I2C_TIMEOUT 100000U

static const uint32_t i2c_bases[] = { I2C1_BASE, I2C2_BASE, I2C3_BASE };
static const uint32_t rcc_apb1_i2c_en[] = { (1<<21), (1<<22), (1<<23) };

/* I2C1: PB6 SCL, PB7 SDA - AF4 */
/* I2C2: PB10 SCL, PB11 SDA - AF4 */
/* I2C3: PA8 SCL, PC9 SDA - AF4 (or other) - check schematic */

static void i2c_gpio_init(i2c_inst_t inst)
{
    if (inst == I2C_INST_1) {
        gpio_enable_clock(GPIO_PORT_B);
        gpio_set_mode(GPIOB_BASE, 6, GPIO_MODE_AF);
        gpio_set_mode(GPIOB_BASE, 7, GPIO_MODE_AF);
        gpio_set_af(GPIOB_BASE, 6, 4);
        gpio_set_af(GPIOB_BASE, 7, 4);
        gpio_set_speed(GPIOB_BASE, 6, GPIO_SPEED_FAST);
        gpio_set_speed(GPIOB_BASE, 7, GPIO_SPEED_FAST);
        gpio_set_pupd(GPIOB_BASE, 6, GPIO_PUPD_UP);
        gpio_set_pupd(GPIOB_BASE, 7, GPIO_PUPD_UP);
    }
    /* Add I2C2/3 if needed */
}

static inline uint32_t i2c_base(i2c_inst_t inst) { return i2c_bases[inst]; }

static bool i2c_wait_flag(uint32_t base, uint32_t flag, uint32_t status)
{
    for (uint32_t i = 0; i < I2C_TIMEOUT; i++) {
        if ((I2C_SR1(base) & flag) != 0) return (status != 0);
    }
    return false;
}

bool i2c_init(i2c_inst_t inst, uint32_t speed_hz)
{
    if (inst > I2C_INST_3) return false;
    RCC_APB1ENR |= rcc_apb1_i2c_en[inst];
    i2c_gpio_init(inst);

    uint32_t base = i2c_base(inst);
    I2C_CR1(base) &= ~1;  /* PE=0 */
    /* CCR: 400kHz @ 42MHz APB1 -> CCR=105, TRISE=43 */
    uint32_t pclk = 42000000U;
    uint32_t ccr = pclk / (speed_hz * 2);
    if (ccr < 4) ccr = 4;
    I2C_CCR(base) = ccr;
    I2C_TRISE(base) = (pclk / 1000000) + 1;
    I2C_CR1(base) |= 1;   /* PE=1 */
    return true;
}

bool i2c_write(i2c_inst_t inst, uint8_t addr, const uint8_t *data, uint16_t len)
{
    if (!data || inst > I2C_INST_3) return false;
    uint32_t base = i2c_base(inst);

    I2C_CR1(base) |= (1 << 8);   /* START */
    if (!i2c_wait_flag(base, (1 << 0), 1)) return false;  /* SB */
    (void)I2C_SR1(base);
    I2C_DR(base) = (addr << 1) & 0xFE;
    if (!i2c_wait_flag(base, (1 << 1), 1)) return false;  /* ADDR */
    (void)I2C_SR1(base);
    (void)I2C_SR2(base);

    for (uint16_t i = 0; i < len; i++) {
        if (!i2c_wait_flag(base, (1 << 7), 1)) return false;  /* TXE */
        I2C_DR(base) = data[i];
    }
    if (!i2c_wait_flag(base, (1 << 7), 1)) return false;
    I2C_CR1(base) |= (1 << 9);   /* STOP */
    return true;
}

bool i2c_read(i2c_inst_t inst, uint8_t addr, uint8_t *data, uint16_t len)
{
    if (!data || inst > I2C_INST_3) return false;
    uint32_t base = i2c_base(inst);

    I2C_CR1(base) |= (1 << 8);   /* START */
    if (!i2c_wait_flag(base, (1 << 0), 1)) return false;
    (void)I2C_SR1(base);
    I2C_DR(base) = (addr << 1) | 1;
    if (!i2c_wait_flag(base, (1 << 1), 1)) return false;
    (void)I2C_SR1(base);
    (void)I2C_SR2(base);

    if (len == 1) {
        I2C_CR1(base) &= ~(1 << 10);  /* ACK=0 */
        I2C_CR1(base) |= (1 << 9);   /* STOP */
    } else {
        I2C_CR1(base) |= (1 << 10);  /* ACK=1 */
    }

    for (uint16_t i = 0; i < len; i++) {
        if (!i2c_wait_flag(base, (1 << 6), 1)) return false;  /* RXNE */
        data[i] = (uint8_t)I2C_DR(base);
        if (i == len - 2) {
            I2C_CR1(base) &= ~(1 << 10);
            I2C_CR1(base) |= (1 << 9);
        }
    }
    return true;
}

bool i2c_write_reg(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { reg, val };
    return i2c_write(inst, addr, buf, 2);
}

bool i2c_read_reg(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t *val)
{
    if (!val) return false;
    if (!i2c_write(inst, addr, &reg, 1)) return false;
    return i2c_read(inst, addr, val, 1);
}

bool i2c_read_regs(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (!buf) return false;
    if (!i2c_write(inst, addr, &reg, 1)) return false;
    return i2c_read(inst, addr, buf, len);
}

bool i2c_write_reg16(i2c_inst_t inst, uint8_t addr, uint16_t reg, uint8_t val)
{
    uint8_t buf[3] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF), val };
    return i2c_write(inst, addr, buf, 3);
}

bool i2c_read_reg16(i2c_inst_t inst, uint8_t addr, uint16_t reg, uint8_t *buf, uint16_t len)
{
    if (!buf) return false;
    uint8_t reg_buf[2] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF) };
    if (!i2c_write(inst, addr, reg_buf, 2)) return false;
    return i2c_read(inst, addr, buf, len);
}
