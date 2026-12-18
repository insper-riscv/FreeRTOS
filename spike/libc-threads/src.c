// Estado da biblioteca C entre tarefas com preempção: cada tarefa escreve o
// próprio errno e dorme, e várias usam malloc ao mesmo tempo. O programa
// termina com código 0 quando nenhuma tarefa vê o errno ou a memória de outra.
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

// Tarefas e voltas de cada uma.
static constexpr uint32_t kTasks = 4;
static constexpr uint32_t kRounds = 400;

static volatile uint32_t done;
static volatile uint32_t errno_errors;
static volatile uint32_t heap_errors;

// Corpo de uma tarefa: o parâmetro é o número dela, de 1 a kTasks.
static void TaskBody(void* parameter) {
    uintptr_t id = (uintptr_t)parameter;
    for (uint32_t round = 0; round < kRounds; round++) {
        errno = (int)id;
        size_t size = 16 + (((round * 37) + (id * 101)) % 480);
        unsigned char* block = malloc(size);
        if (block == nullptr) {
            heap_errors++;
            continue;
        }
        memset(block, (int)id, size);
        if ((round % 16) == 0) {
            taskYIELD();
        }
        for (size_t i = 0; i < size; i++) {
            if (block[i] != id) {
                heap_errors++;
                break;
            }
        }
        free(block);
        if (errno != (int)id) {
            errno_errors++;
        }
    }
    done++;
    vTaskDelete(nullptr);
}

// Espera as tarefas e informa o resultado.
static void Check(void* parameter) {
    (void)parameter;
    while (done < kTasks) {
        vTaskDelay(1);
    }
    printf("errno errors %u, heap errors %u\n", (unsigned)errno_errors,
           (unsigned)heap_errors);
    portDISABLE_INTERRUPTS();
    _Exit((errno_errors + heap_errors) == 0 ? 0 : 1);
}

// Ganchos exigidos pelo núcleo.
// NOLINTNEXTLINE(readability-identifier-naming)
void vApplicationMallocFailedHook(void) { _Exit(4); }

// NOLINTNEXTLINE(readability-identifier-naming)
void vApplicationStackOverflowHook(TaskHandle_t task, char* name) {
    (void)task;
    printf("stack overflow %s\n", name);
    _Exit(5);
}

// NOLINTNEXTLINE(readability-identifier-naming)
extern void freertos_risc_v_trap_handler(void);

int main(void) {
    __asm__ volatile("csrw mtvec, %0" ::"r"(freertos_risc_v_trap_handler));
    for (uintptr_t id = 1; id <= kTasks; id++) {
        xTaskCreate(TaskBody, "w", 512, (void*)id, 1, nullptr);
    }
    xTaskCreate(Check, "check", 512, nullptr, 2, nullptr);
    vTaskStartScheduler();
    return 1;
}
