/**
 * @file iwdg.c
 * @brief Independent Watchdog - MCU reset if control loop stalls.
 *
 * Industrial safety: feed from control task every tick. If control task hangs
 * (e.g. deadlock, infinite loop), MCU resets to safe state.
 */

#include "platform/iwdg.h"
#include "platform/stm32f407_regs.h"

void iwdg_init(uint32_t timeout_ms)
{
    /* Enable write access to IWDG registers */
    IWDG_KR = IWDG_KR_ENABLE_WRITE;

    /* Prescaler 32 -> 1 kHz (LSI ~32 kHz). PR=4 -> div 32 */
    IWDG_PR = 4;

    /* Reload: 1 kHz * RLR = timeout. 500 -> 500 ms */
    if (timeout_ms < 100) timeout_ms = 100;
    if (timeout_ms > 32767) timeout_ms = 32767;
    IWDG_RLR = (uint16_t)timeout_ms;

    /* Start watchdog */
    IWDG_KR = IWDG_KR_START;
}

void iwdg_feed(void)
{
    IWDG_KR = IWDG_KR_RELOAD;
}
