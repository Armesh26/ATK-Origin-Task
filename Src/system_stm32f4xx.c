/**
 * @file system_stm32f4xx.c
 * @brief System init: clock config, minimal for 168 MHz.
 */

#include <stdint.h>
#include "platform/stm32f407_regs.h"

void SystemInit(void)
{
    /* Enable FPU */
    __asm volatile (
        "ldr r0, =0xE000ED88\n"
        "ldr r1, [r0]\n"
        "orr r1, r1, #(0xF << 20)\n"
        "str r1, [r0]\n"
        "dsb\n"
        "isb\n"
        ::: "r0", "r1"
    );

    /* RCC_CR: enable HSE, wait ready */
    RCC_CR |= (1 << 16);  /* HSEON */
    while (!(RCC_CR & (1 << 17))) { }  /* HSERDY */

    /* RCC_PLLCFGR: PLL src HSE, PLLM=8, PLLN=336, PLLP=2 -> 168 MHz */
    RCC_PLLCFGR = (8 << 0) | (336 << 6) | (0 << 16) | (1 << 22);  /* PLLM=8, PLLN=336, PLLSRC=HSE, PLLP=2 */

    /* RCC_CR: enable PLL */
    RCC_CR |= (1 << 24);
    while (!(RCC_CR & (1 << 25))) { }  /* PLLRDY */

    /* RCC_CFGR: switch to PLL */
    RCC_CFGR &= ~0x3;
    RCC_CFGR |= 2;  /* SW = PLL */
    while ((RCC_CFGR & 0xC) != 8) { }  /* SWS = PLL */
}
