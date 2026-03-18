/**
 * @file timer_irq.c
 * @brief TIM6/TIM7 IRQ handlers - override weak symbols.
 */

#include "platform/timer.h"

void TIM6_DAC_IRQHandler(void)
{
    tim_basic_irq_handler(TIM_BASIC_6);
}

void TIM7_IRQHandler(void)
{
    tim_basic_irq_handler(TIM_BASIC_7);
}
