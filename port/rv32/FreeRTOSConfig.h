// Configuração do FreeRTOS para o núcleo RV32 de um hart, sem a extensão A, na
// plataforma modular.
#ifndef FREERTOS_CONFIG_H_
#define FREERTOS_CONFIG_H_

// O mtime do CLINT conta um tick por ciclo do núcleo (10 MHz na simulação
// modular). Outra plataforma redefine o relógio, o CLINT e o heap com -D.
#ifndef configCPU_CLOCK_HZ
#define configCPU_CLOCK_HZ ((unsigned long)10000000)
#endif
#define configTICK_RATE_HZ ((TickType_t)1000)

// Endereços do CLINT no leiaute da SiFive, conforme o platform.yaml.
#ifndef configMTIME_BASE_ADDRESS
#define configMTIME_BASE_ADDRESS (0xE000BFF8UL)
#endif
#ifndef configMTIMECMP_BASE_ADDRESS
#define configMTIMECMP_BASE_ADDRESS (0xE0004000UL)
#endif

// Pilha das interrupções, em palavras, alocada pelo porte.
#define configISR_STACK_SIZE_WORDS 256

#define configUSE_PREEMPTION 1
#define configUSE_TIME_SLICING 1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE 0
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configMAX_PRIORITIES 5
#define configMINIMAL_STACK_SIZE ((unsigned short)256)
#define configMAX_TASK_NAME_LEN 12
#define configUSE_16_BIT_TICKS 0
#define configIDLE_SHOULD_YIELD 1
#define configUSE_MUTEXES 1
#ifndef configUSE_RECURSIVE_MUTEXES
#define configUSE_RECURSIVE_MUTEXES 0
#endif
#define configUSE_COUNTING_SEMAPHORES 0
#define configQUEUE_REGISTRY_SIZE 0
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK 1
#define configENABLE_BACKWARD_COMPATIBILITY 0

// A picolibc guarda errno e o estado da libc em TLS, um bloco por tarefa.
#define configUSE_PICOLIBC_TLS 1

// Memória dinâmica: heap_4 sobre um vetor do próprio programa. Na simulação, a
// zeragem do .bss custa cerca de 8 ciclos por byte antes do main, então o heap
// fica pequeno.
#define configSUPPORT_STATIC_ALLOCATION 0
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#ifndef configTOTAL_HEAP_SIZE
#define configTOTAL_HEAP_SIZE ((size_t)(16 * 1024))
#endif

// Temporizadores de software.
#define configUSE_TIMERS 1
#define configTIMER_TASK_PRIORITY (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH 4
#define configTIMER_TASK_STACK_DEPTH configMINIMAL_STACK_SIZE

#ifndef configASSERT
#define configASSERT(x) \
    if ((x) == 0) {     \
        for (;;) {      \
        }               \
    }
#endif

#define INCLUDE_vTaskDelay 1
#define INCLUDE_vTaskDelete 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_xTaskGetSchedulerState 1
#define INCLUDE_xTimerPendFunctionCall 1

#endif  // FREERTOS_CONFIG_H_
