// Apoio dos programas no Spike: saída de texto e fim do programa pelo HTIF, e
// o relatório de uma exceção do processador, para separar um erro do programa
// de uma falha do hardware.
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "task.h"

// Caixas de mensagem do HTIF, que o Spike acha pelo nome.

alignas(8) volatile uint32_t tohost[2];
alignas(8) volatile uint32_t fromhost[2];

// Número da chamada write no HTIF.
static constexpr uint64_t kSysWrite = 64;

// Escreve um caractere na saída padrão do Spike, com as interrupções
// desligadas para duas tarefas não dividirem a caixa de mensagem.
static int PutChar(char c, FILE* file) {
    (void)file;
    alignas(64) static volatile uint64_t request[8];
    static char buffer;
    uintptr_t status;
    __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(status));
    buffer = c;
    request[0] = kSysWrite;
    request[1] = 1;
    request[2] = (uintptr_t)&buffer;
    request[3] = 1;
    __asm__ volatile("fence" ::: "memory");
    tohost[0] = (uint32_t)(uintptr_t)request;
    while (fromhost[0] == 0) {
    }
    fromhost[0] = 0;
    __asm__ volatile("csrs mstatus, %0" ::"r"(status & 8));
    return (unsigned char)c;
}

static FILE console =
    FDEV_SETUP_STREAM(PutChar, nullptr, nullptr, _FDEV_SETUP_WRITE);
FILE* const stdout = &console;
FILE* const stderr = &console;

// Encerra a simulação com o código de saída.
void _exit(int status) {
    for (;;) {
        tohost[0] = ((uint32_t)status << 1) | 1U;
    }
}

// Chamada pelo configASSERT de spike/assert.h.
void SpikeAssertFailed(const char* file, int line) {
    printf("ASSERT %s:%d\n", file, line);
    _exit(6);
}

// Entropia e leitura, que a libstdc++ pede pelo std::random_device: os
// construtores de std::runtime_error já puxam esse objeto, e o Spike não tem
// fonte de entropia, então as duas falham.
int getentropy(void* buffer, size_t length) {
    (void)buffer;
    (void)length;
    errno = ENOSYS;
    return -1;
}

ssize_t read(int file, void* buffer, size_t length) {
    (void)file;
    (void)buffer;
    (void)length;
    errno = ENOSYS;
    return -1;
}

// Rotina do porte para exceções do processador (instrução ilegal, acesso
// inválido): mostra a causa, o endereço da instrução e o valor do erro. O
// endereço é lido no fonte com addr2line ou no GDB.
void freertos_risc_v_application_exception_handler(uintptr_t mcause) {
    uintptr_t mepc;
    uintptr_t mtval;
    __asm__ volatile("csrr %0, mepc" : "=r"(mepc));
    __asm__ volatile("csrr %0, mtval" : "=r"(mtval));
    printf("EXCEPTION mcause=%lx mepc=%lx mtval=%lx\n", (unsigned long)mcause,
           (unsigned long)mepc, (unsigned long)mtval);
    _exit(3);
}

// Ganchos do núcleo para os programas que não trazem os próprios.
[[gnu::weak]] void vApplicationMallocFailedHook(void) {
    printf("malloc failed\n");
    _exit(4);
}

[[gnu::weak]] void vApplicationStackOverflowHook(TaskHandle_t task,
                                                 char* name) {
    (void)task;
    printf("stack overflow %s\n", name);
    _exit(5);
}
