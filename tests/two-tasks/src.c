// RV32_EXT: M, Zicsr
//
// Duas tarefas e um temporizador de software no FreeRTOS. Cada tarefa conta
// suas execuções e dorme um tick; o temporizador confere as contagens e encerra
// o programa com sucesso.
#include <stdint.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

// Execuções mínimas de cada tarefa para o teste passar.
static constexpr uint32_t kMinRuns = 10;
// Período do temporizador, em ticks.
static constexpr TickType_t kTimerPeriod = 5;

// Contagens das tarefas A e B.
static volatile uint32_t count_a;
static volatile uint32_t count_b;

// Corpo de uma tarefa: soma 1 em *counter e dorme um tick.
static void TaskBody(void* parameter) {
    volatile uint32_t* counter = (volatile uint32_t*)parameter;
    for (;;) {
        *counter += 1;
        vTaskDelay(1);
    }
}

// Confere as contagens; com as duas tarefas ativas, termina com código 0.
static void TimerCallback(TimerHandle_t) {
    if (count_a >= kMinRuns && count_b >= kMinRuns) {
        portDISABLE_INTERRUPTS();
        exit(0);
    }
}

// Gancho exigido pelo núcleo, chamado quando o heap acaba; trava para a
// simulação estourar o limite de tempo.
// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo
// do FreeRTOS.
void vApplicationMallocFailedHook(void) {
    portDISABLE_INTERRUPTS();
    for (;;) {
    }
}

// Gancho exigido pelo núcleo, chamado no estouro de pilha de uma tarefa.
// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo
// do FreeRTOS.
void vApplicationStackOverflowHook(TaskHandle_t, char*) {
    portDISABLE_INTERRUPTS();
    for (;;) {
    }
}

// Rotina do porte (nome exigido por ele) que recebe exceções e interrupções; o
// mtvec precisa apontar para ela antes do escalonador, porque nem o crt0 nem o
// porte a instalam. NOLINTNEXTLINE(readability-identifier-naming)
extern void freertos_risc_v_trap_handler(void);

int main(void) {
    __asm__ volatile("csrw mtvec, %0" ::"r"(freertos_risc_v_trap_handler));
    xTaskCreate(TaskBody, "A", configMINIMAL_STACK_SIZE, (void*)&count_a, 1,
                nullptr);
    xTaskCreate(TaskBody, "B", configMINIMAL_STACK_SIZE, (void*)&count_b, 1,
                nullptr);
    TimerHandle_t timer =
        xTimerCreate("T", kTimerPeriod, pdTRUE, nullptr, TimerCallback);
    xTimerStart(timer, 0);
    vTaskStartScheduler();
    return 1;
}
