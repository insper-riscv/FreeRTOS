// Travas, variáveis de condição e travas de leitura e escrita do pthread sobre
// os semáforos do FreeRTOS. Nenhuma pode ser usada numa rotina de interrupção.
#include <errno.h>
#include <pthread.h>

#include "FreeRTOS.h"
#include "internal.h"
#include "semphr.h"
#include "task.h"

#if !configUSE_RECURSIVE_MUTEXES
#error "o pthread pede configUSE_RECURSIVE_MUTEXES=1"
#endif

// O wrapper de Rust (rust/freertos-threads) repete estes leiautes.
static_assert(sizeof(pthread_mutex_t) == 2 * sizeof(void*));
static_assert(sizeof(pthread_cond_t) == sizeof(void*));

// Uma thread na fila de uma variável de condição; vive na pilha dela.
struct PosixWaiter {
    struct PosixWaiter* next;
    SemaphoreHandle_t wake;
};

// Semáforo com que a thread corrente espera, criado na primeira espera.
static __thread SemaphoreHandle_t waker;

// Apaga o semáforo de espera da thread corrente.
void ReleaseWaker(void) {
    if (waker != nullptr) {
        vSemaphoreDelete(waker);
        waker = nullptr;
    }
}

// Atributos padrão: trava normal.
int pthread_mutexattr_init(pthread_mutexattr_t* attr) {
    attr->kind = PTHREAD_MUTEX_NORMAL;
    return 0;
}

// Os atributos não alocam nada.
int pthread_mutexattr_destroy(pthread_mutexattr_t* attr) {
    (void)attr;
    return 0;
}

// Escolhe entre trava normal e recursiva.
int pthread_mutexattr_settype(pthread_mutexattr_t* attr, int kind) {
    attr->kind = kind;
    return 0;
}

// Prepara a trava; o semáforo nasce no primeiro uso.
int pthread_mutex_init(pthread_mutex_t* mutex,
                       const pthread_mutexattr_t* attr) {
    mutex->handle = nullptr;
    mutex->kind = attr != nullptr ? attr->kind : PTHREAD_MUTEX_NORMAL;
    return 0;
}

// Devolve o semáforo da trava, criado no primeiro uso.
static SemaphoreHandle_t Handle(pthread_mutex_t* mutex) {
    vTaskSuspendAll();
    if (mutex->handle == nullptr) {
        mutex->handle = mutex->kind == PTHREAD_MUTEX_RECURSIVE
                            ? xSemaphoreCreateRecursiveMutex()
                            : xSemaphoreCreateMutex();
    }
    (void)xTaskResumeAll();
    configASSERT(mutex->handle != nullptr);
    return mutex->handle;
}

// Antes do escalonador há uma só linha de execução, e as travas não fazem nada.
static bool Take(pthread_mutex_t* mutex, TickType_t wait) {
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        return true;
    }
    SemaphoreHandle_t handle = Handle(mutex);
    BaseType_t taken = mutex->kind == PTHREAD_MUTEX_RECURSIVE
                           ? xSemaphoreTakeRecursive(handle, wait)
                           : xSemaphoreTake(handle, wait);
    return taken == pdTRUE;
}

// Espera a trava.
int pthread_mutex_lock(pthread_mutex_t* mutex) {
    return Take(mutex, portMAX_DELAY) ? 0 : EDEADLK;
}

// Pega a trava só se estiver livre.
int pthread_mutex_trylock(pthread_mutex_t* mutex) {
    return Take(mutex, 0) ? 0 : EBUSY;
}

// Espera a trava até o instante when.
int pthread_mutex_timedlock(pthread_mutex_t* mutex,
                            const struct timespec* when) {
    return Take(mutex, TicksUntil(when)) ? 0 : ETIMEDOUT;
}

// Solta a trava.
int pthread_mutex_unlock(pthread_mutex_t* mutex) {
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        return 0;
    }
    SemaphoreHandle_t handle = Handle(mutex);
    BaseType_t given = mutex->kind == PTHREAD_MUTEX_RECURSIVE
                           ? xSemaphoreGiveRecursive(handle)
                           : xSemaphoreGive(handle);
    return given == pdTRUE ? 0 : EPERM;
}

// Apaga o semáforo da trava.
int pthread_mutex_destroy(pthread_mutex_t* mutex) {
    if (mutex->handle != nullptr) {
        vSemaphoreDelete(mutex->handle);
        mutex->handle = nullptr;
    }
    return 0;
}

// Prepara a variável com a fila vazia.
int pthread_cond_init(pthread_cond_t* cond, const void* attr) {
    (void)attr;
    cond->head = nullptr;
    return 0;
}

// EBUSY quando há quem espere.
int pthread_cond_destroy(pthread_cond_t* cond) {
    return cond->head == nullptr ? 0 : EBUSY;
}

// Tira da fila e acorda quem chegou primeiro; o escalonador fica suspenso.
static void WakeFirst(pthread_cond_t* cond) {
    struct PosixWaiter* first = cond->head;
    if (first != nullptr) {
        cond->head = first->next;
        (void)xSemaphoreGive(first->wake);
    }
}

// Acorda quem espera há mais tempo.
int pthread_cond_signal(pthread_cond_t* cond) {
    vTaskSuspendAll();
    WakeFirst(cond);
    (void)xTaskResumeAll();
    return 0;
}

// Acorda todos os que esperam.
int pthread_cond_broadcast(pthread_cond_t* cond) {
    vTaskSuspendAll();
    while (cond->head != nullptr) {
        WakeFirst(cond);
    }
    (void)xTaskResumeAll();
    return 0;
}

// Tira node da fila; devolve false quando um aviso já o tirou.
static bool Withdraw(pthread_cond_t* cond, const struct PosixWaiter* node) {
    vTaskSuspendAll();
    struct PosixWaiter** link = &cond->head;
    while (*link != nullptr && *link != node) {
        link = &(*link)->next;
    }
    bool queued = *link != nullptr;
    if (queued) {
        *link = node->next;
    }
    (void)xTaskResumeAll();
    return queued;
}

// Espera um aviso por até wait ticks.
static int Wait(pthread_cond_t* cond, pthread_mutex_t* mutex, TickType_t wait) {
    if (waker == nullptr) {
        waker = xSemaphoreCreateBinary();
        configASSERT(waker != nullptr);
    }
    struct PosixWaiter node = {.next = nullptr, .wake = waker};
    vTaskSuspendAll();
    struct PosixWaiter** link = &cond->head;
    while (*link != nullptr) {
        link = &(*link)->next;
    }
    *link = &node;
    (void)xTaskResumeAll();
    (void)pthread_mutex_unlock(mutex);
    int status = 0;
    if (xSemaphoreTake(waker, wait) != pdTRUE) {
        if (Withdraw(cond, &node)) {
            status = ETIMEDOUT;
        } else {
            // O aviso chegou depois do prazo: consome para a próxima espera.
            (void)xSemaphoreTake(waker, 0);
        }
    }
    (void)pthread_mutex_lock(mutex);
    return status;
}

// Solta a trava, espera um aviso e a pega de novo.
int pthread_cond_wait(pthread_cond_t* cond, pthread_mutex_t* mutex) {
    return Wait(cond, mutex, portMAX_DELAY);
}

// Como pthread_cond_wait, com o prazo when.
int pthread_cond_timedwait(pthread_cond_t* cond, pthread_mutex_t* mutex,
                           const struct timespec* when) {
    return Wait(cond, mutex, TicksUntil(when));
}

// Prepara a trava de leitura e escrita.
int pthread_rwlock_init(pthread_rwlock_t* lock, const void* attr) {
    (void)attr;
    (void)pthread_mutex_init(&lock->lock, nullptr);
    (void)pthread_cond_init(&lock->changed, nullptr);
    lock->readers = 0;
    return 0;
}

// Libera a trava de leitura e escrita.
int pthread_rwlock_destroy(pthread_rwlock_t* lock) {
    return pthread_mutex_destroy(&lock->lock);
}

// Entra como leitor ou como escritor; sem wait, desiste com EBUSY.
static int Enter(pthread_rwlock_t* lock, bool writer, bool wait) {
    (void)pthread_mutex_lock(&lock->lock);
    int status = 0;
    while (status == 0 && (writer ? lock->readers != 0 : lock->readers < 0)) {
        if (wait) {
            (void)pthread_cond_wait(&lock->changed, &lock->lock);
        } else {
            status = EBUSY;
        }
    }
    if (status == 0) {
        lock->readers = writer ? -1 : lock->readers + 1;
    }
    (void)pthread_mutex_unlock(&lock->lock);
    return status;
}

// Espera para ler.
int pthread_rwlock_rdlock(pthread_rwlock_t* lock) {
    return Enter(lock, false, true);
}

// Entra para ler só sem esperar.
int pthread_rwlock_tryrdlock(pthread_rwlock_t* lock) {
    return Enter(lock, false, false);
}

// Espera para escrever.
int pthread_rwlock_wrlock(pthread_rwlock_t* lock) {
    return Enter(lock, true, true);
}

// Entra para escrever só sem esperar.
int pthread_rwlock_trywrlock(pthread_rwlock_t* lock) {
    return Enter(lock, true, false);
}

// Sai como leitor ou como escritor.
int pthread_rwlock_unlock(pthread_rwlock_t* lock) {
    (void)pthread_mutex_lock(&lock->lock);
    lock->readers = lock->readers < 0 ? 0 : lock->readers - 1;
    if (lock->readers == 0) {
        (void)pthread_cond_broadcast(&lock->changed);
    }
    (void)pthread_mutex_unlock(&lock->lock);
    return 0;
}
