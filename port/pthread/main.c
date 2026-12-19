// Faz o main de um programa rodar como a primeira thread, com o escalonador já
// ligado, como no POSIX. Entra na ligação com -Wl,--wrap=main; um programa que
// cria as próprias tarefas não usa este arquivo.
#include <stdlib.h>

#include "FreeRTOS.h"
#include "internal.h"
#include "task.h"

// Pilha, em palavras, da thread do main. É macro para o -D poder trocar.
#ifndef RTOS_MAIN_STACK_DEPTH
#define RTOS_MAIN_STACK_DEPTH 4096
#endif

// Roda o main do programa e encerra com o retorno dele.
static void MainThread(void* parameter) {
    (void)parameter;
    AdoptMainThread();
    exit(__real_main());
}

// Instala o mtvec, cria a thread do main e inicia o escalonador.
int __wrap_main(void) {
    // CSR não tem expressão em C; o porte não instala o mtvec.
    __asm__ volatile("csrw mtvec, %0" ::"r"(freertos_risc_v_trap_handler));
    if (xTaskCreate(MainThread, "main", RTOS_MAIN_STACK_DEPTH, nullptr, 1,
                    nullptr) == pdPASS) {
        vTaskStartScheduler();
    }
    return EXIT_FAILURE;
}
