/**
 * @file iwdg.h
 * @brief Independent Watchdog API.
 */

#ifndef IWDG_H
#define IWDG_H

#include <stdint.h>

/**
 * @brief Initialize IWDG. Call once at boot, before scheduler.
 * @param timeout_ms Reset timeout in ms (100–32767). Control task must feed within this.
 */
void iwdg_init(uint32_t timeout_ms);

/**
 * @brief Feed watchdog. Call from control task every loop.
 */
void iwdg_feed(void);

#endif /* IWDG_H */
