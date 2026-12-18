// Operações atômicas de 4 bytes para um hart sem a extensão A: o GCC chama
// __atomic_*, e sem libatomic elas são feitas com as interrupções desligadas.
// Só serve em um hart e em modo M.
#include <stdint.h>

#ifndef __riscv_atomic
static inline uintptr_t Enter(void) {
    uintptr_t status;
    __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(status)::"memory");
    return status;
}

static inline void Leave(uintptr_t status) {
    __asm__ volatile("csrs mstatus, %0" ::"r"(status & 8) : "memory");
}

// NOLINTBEGIN(readability-identifier-naming): nomes da libatomic.
unsigned FetchAdd4(volatile void* target, unsigned value,
                   int order) __asm__("__atomic_fetch_add_4");

unsigned FetchAdd4(volatile void* target, unsigned value, int order) {
    (void)order;
    uintptr_t status = Enter();
    unsigned old = *(volatile uint32_t*)target;
    *(volatile uint32_t*)target = old + value;
    Leave(status);
    return old;
}

unsigned Exchange4(volatile void* target, unsigned value,
                   int order) __asm__("__atomic_exchange_4");

unsigned Exchange4(volatile void* target, unsigned value, int order) {
    (void)order;
    uintptr_t status = Enter();
    unsigned old = *(volatile uint32_t*)target;
    *(volatile uint32_t*)target = value;
    Leave(status);
    return old;
}

bool CompareExchange4(volatile void* target, void* expected, unsigned desired,
                      bool weak, int success,
                      int failure) __asm__("__atomic_compare_exchange_4");

bool CompareExchange4(volatile void* target, void* expected, unsigned desired,
                      bool weak, int success, int failure) {
    (void)weak;
    (void)success;
    (void)failure;
    uintptr_t status = Enter();
    unsigned old = *(volatile uint32_t*)target;
    bool equal = old == *(uint32_t*)expected;
    if (equal) {
        *(volatile uint32_t*)target = desired;
    } else {
        *(uint32_t*)expected = old;
    }
    Leave(status);
    return equal;
}
// NOLINTEND(readability-identifier-naming)
#endif
