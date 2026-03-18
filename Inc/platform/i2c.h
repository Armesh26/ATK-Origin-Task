/**
 * @file i2c.h
 * @brief I2C abstraction for STM32F407 (blocking, for sensor init).
 */

#ifndef PLATFORM_I2C_H
#define PLATFORM_I2C_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    I2C_INST_1 = 0,
    I2C_INST_2,
    I2C_INST_3
} i2c_inst_t;

bool i2c_init(i2c_inst_t inst, uint32_t speed_hz);
bool i2c_write(i2c_inst_t inst, uint8_t addr, const uint8_t *data, uint16_t len);
bool i2c_read(i2c_inst_t inst, uint8_t addr, uint8_t *data, uint16_t len);
bool i2c_write_reg(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t val);
bool i2c_read_reg(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t *val);
bool i2c_read_regs(i2c_inst_t inst, uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len);
bool i2c_write_reg16(i2c_inst_t inst, uint8_t addr, uint16_t reg, uint8_t val);
bool i2c_read_reg16(i2c_inst_t inst, uint8_t addr, uint16_t reg, uint8_t *buf, uint16_t len);

#endif /* PLATFORM_I2C_H */
