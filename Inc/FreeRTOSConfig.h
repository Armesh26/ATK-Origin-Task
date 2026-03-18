/**
 * @file FreeRTOSConfig.h
 * @brief FreeRTOS configuration for STM32F407.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#define configUSE_PREEMPTION            1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0
#define configUSE_IDLE_HOOK             0
#define configUSE_TICK_HOOK             0
#define configCPU_FREQUENCY_HZ          (168000000UL)
#define configSYSTICK_CLOCK_HZ          (configCPU_FREQUENCY_HZ / 8)
#define configTICK_RATE_HZ              ((TickType_t)1000)
#define configMAX_PRIORITIES            (8)
#define configMINIMAL_STACK_SIZE        ((uint16_t)128)
#define configTOTAL_HEAP_SIZE            ((size_t)(16 * 1024))
#define configMAX_TASK_NAME_LEN         16
#define configUSE_16_BIT_TICKS          0
#define configIDLE_SHOULD_YIELD         1
#define configUSE_MUTEXES               1
#define configUSE_RECURSIVE_MUTEXES     1
#define configUSE_COUNTING_SEMAPHORES    1
#define configUSE_ALTERNATIVE_API       0
#define configUSE_TASK_NOTIFICATIONS    1
#define configUSE_TRACE_FACILITY        0
#define configQUEUE_REGISTRY_SIZE       8
#define configUSE_QUEUE_SETS            0
#define configUSE_TICKLESS_IDLE         0
#define configUSE_TASK_NOTIFICATIONS    1
#define configUSE_TIMERS                1
#define configTIMER_TASK_PRIORITY       (configMAX_PRIORITIES - 2)
#define configTIMER_QUEUE_LENGTH        8
#define configTIMER_TASK_STACK_DEPTH    (configMINIMAL_STACK_SIZE * 2)

#define configUSE_STATS_FORMATTING_FUNCTIONS 0

#define INCLUDE_xTaskDelayUntil         1
#define INCLUDE_vTaskDelay              1

#define configUSE_CO_ROUTINES           0
#define configMAX_CO_ROUTINE_PRIORITIES 2

#define configKERNEL_INTERRUPT_PRIORITY 255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 191

#define configASSERT(x) if((x) == 0) { taskDISABLE_INTERRUPTS(); for(;;); }

#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
/* SysTick_Handler provided by FreeRTOS port */

#endif /* FREERTOS_CONFIG_H */
