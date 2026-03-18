/**
 * @file lan9252.h
 * @brief LAN9252 EtherCAT SPI driver.
 */

#ifndef LAN9252_H
#define LAN9252_H

#include <stdint.h>
#include <stdbool.h>

#define LAN9252_BYTE_TEST    0x64
#define LAN9252_HW_CFG       0x74
#define LAN9252_READY_BIT    (1 << 0)

bool lan9252_init(void);
bool lan9252_read(uint16_t addr, uint8_t *buf, uint16_t len);
bool lan9252_write(uint16_t addr, const uint8_t *buf, uint16_t len);
uint32_t lan9252_read_reg(uint16_t addr);
bool lan9252_write_reg(uint16_t addr, uint32_t val);

#endif /* LAN9252_H */
