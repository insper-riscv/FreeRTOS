// Travas da picolibc (malloc, atexit, ambiente, fuso) sobre o FreeRTOS. A
// picolibc traz travas vazias, para um programa de uma só linha de execução, e
// o programa com várias tarefas tem de fornecer todas. Uma trava única basta: o
// escalonador fica suspenso, com as interrupções ligadas, e a suspensão aninha.
// Uma rotina de interrupção não pode chamar estas funções.
#include <sys/lock.h>

#include "FreeRTOS.h"
#include "task.h"

// O tipo e a trava estática têm os nomes que a picolibc declara.
// NOLINTBEGIN(readability-identifier-naming)
struct __lock {
    char unused;
};

struct __lock __lock___libc_recursive_mutex;

void __retarget_lock_init(_LOCK_T* lock) { (void)lock; }

void __retarget_lock_init_recursive(_LOCK_T* lock) { (void)lock; }

void __retarget_lock_close(_LOCK_T lock) { (void)lock; }

void __retarget_lock_close_recursive(_LOCK_T lock) { (void)lock; }

void __retarget_lock_acquire(_LOCK_T lock) {
    (void)lock;
    vTaskSuspendAll();
}

void __retarget_lock_acquire_recursive(_LOCK_T lock) {
    (void)lock;
    vTaskSuspendAll();
}

void __retarget_lock_release(_LOCK_T lock) {
    (void)lock;
    (void)xTaskResumeAll();
}

void __retarget_lock_release_recursive(_LOCK_T lock) {
    (void)lock;
    (void)xTaskResumeAll();
}
// NOLINTEND(readability-identifier-naming)
