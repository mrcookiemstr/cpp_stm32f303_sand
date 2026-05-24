#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

// Minimal FreeRTOS config for STM32F303K8 (Cortex-M4F).
//   Clock: HSI 8 MHz, no PLL (matches the project's clock_init()).
//   SRAM is only 12 KB, so the heap is kept small.

#define configCPU_CLOCK_HZ                      ( 8000000UL )
#define configTICK_RATE_HZ                      ( 1000 )

#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_TIMERS                        0
#define configUSE_MUTEXES                       1
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

#define configMAX_PRIORITIES                    ( 5 )
#define configMINIMAL_STACK_SIZE                ( 128 )   // words (512 B)
#define configTOTAL_HEAP_SIZE                   ( 4096 )  // bytes (heap_4)
#define configMAX_TASK_NAME_LEN                 ( 16 )

#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configCHECK_FOR_STACK_OVERFLOW          0
#define configUSE_MALLOC_FAILED_HOOK            0

// Optional API — only what the exercise needs.
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskGetSchedulerState          1

// ---- Cortex-M interrupt priorities -----------------------------------------
// STM32 implements 4 priority bits. Values are the *priority number*; the port
// shifts them into the high bits of the 8-bit NVIC priority field.
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY        15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY   5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

// ---- Hook the FreeRTOS handlers onto the CMSIS vector-table names -----------
// startup_stm32f303x8.s declares these weak, so the port's definitions win.
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

#define configASSERT( x ) \
    if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif  // FREERTOS_CONFIG_H
