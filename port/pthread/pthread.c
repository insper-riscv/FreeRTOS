// Implementação do pthread.h sobre o FreeRTOS. Cobre o que a libstdc++ usa em
// std::thread, std::mutex, std::condition_variable, call_once, static local e
// exceções, com o relógio contado em ticks desde o início do escalonador. Não
// há rwlock nem cancelamento. Uma tarefa criada com xTaskCreate não roda os
// destrutores das chaves ao ser apagada.
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// Pilha, em palavras, e prioridade de uma thread criada por pthread_create.
// NOLINTBEGIN(readability-identifier-naming): nomes no padrão do FreeRTOS.
#ifndef configPTHREAD_STACK_DEPTH
#define configPTHREAD_STACK_DEPTH 2048
#endif
#ifndef configPTHREAD_PRIORITY
#define configPTHREAD_PRIORITY 1
#endif
// NOLINTEND(readability-identifier-naming)

// Chaves de dados por thread.
static constexpr unsigned kKeyCount = 8;

struct PosixThread {
    SemaphoreHandle_t done;
    void* (*start)(void*);
    void* argument;
    void* result;
    int detached;
    int finished;
};

// Bloco da thread corrente; uma tarefa criada com xTaskCreate usa o próprio.
static __thread struct PosixThread* current;
static __thread struct PosixThread native;
static __thread void* values[kKeyCount];
static void (*destructors[kKeyCount])(void*);
static unsigned key_total;

static constexpr long long kNanosPerSecond = 1'000'000'000;
static constexpr long long kNanosPerTick = kNanosPerSecond / configTICK_RATE_HZ;

// Tempo desde o início do escalonador, em nanossegundos.
static long long Now(void) {
    return (long long)xTaskGetTickCount() * kNanosPerTick;
}

static long long Nanos(const struct timespec* time) {
    return ((long long)time->tv_sec * kNanosPerSecond) + time->tv_nsec;
}

// Ticks que faltam até o instante absoluto when, arredondados para cima.
static TickType_t TicksUntil(const struct timespec* when) {
    long long left = Nanos(when) - Now();
    return left <= 0 ? 0
                     : (TickType_t)((left + kNanosPerTick - 1) / kNanosPerTick);
}

int clock_gettime(clockid_t clock, struct timespec* time) {
    (void)clock;
    long long now = Now();
    time->tv_sec = now / kNanosPerSecond;
    time->tv_nsec = now % kNanosPerSecond;
    return 0;
}

int gettimeofday(struct timeval* restrict time, void* restrict zone) {
    (void)zone;
    long long now = Now();
    time->tv_sec = now / kNanosPerSecond;
    time->tv_usec = (now % kNanosPerSecond) / 1000;
    return 0;
}

int nanosleep(const struct timespec* duration, struct timespec* remaining) {
    (void)remaining;
    long long ticks = (Nanos(duration) + kNanosPerTick - 1) / kNanosPerTick;
    vTaskDelay((TickType_t)ticks);
    return 0;
}

int usleep(useconds_t micros) {
    struct timespec duration = {.tv_sec = micros / 1'000'000,
                                .tv_nsec = (long)(micros % 1'000'000) * 1000};
    return nanosleep(&duration, nullptr);
}

pthread_t pthread_self(void) { return current != nullptr ? current : &native; }

int pthread_equal(pthread_t a, pthread_t b) { return a == b; }

// Roda os destrutores das chaves e encerra a tarefa.
void pthread_exit(void* result) {
    struct PosixThread* self = current;
    for (unsigned key = 0; key < key_total; key++) {
        void* value = values[key];
        values[key] = nullptr;
        if (value != nullptr && destructors[key] != nullptr) {
            destructors[key](value);
        }
    }
    if (self != nullptr) {
        self->result = result;
        taskENTER_CRITICAL();
        int detached = self->detached;
        self->finished = 1;
        taskEXIT_CRITICAL();
        if (detached) {
            vSemaphoreDelete(self->done);
            free(self);
        } else {
            (void)xSemaphoreGive(self->done);
        }
    }
    vTaskDelete(nullptr);
    abort();
}

static void Trampoline(void* parameter) {
    current = parameter;
    pthread_exit(current->start(current->argument));
}

int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                   void* (*start)(void*), void* argument) {
    struct PosixThread* created = malloc(sizeof(*created));
    if (created == nullptr) {
        return EAGAIN;
    }
    created->done = xSemaphoreCreateBinary();
    created->start = start;
    created->argument = argument;
    created->result = nullptr;
    created->detached = attr != nullptr && attr->detached;
    created->finished = 0;
    *thread = created;
    if (created->done == nullptr ||
        xTaskCreate(Trampoline, "pthread", configPTHREAD_STACK_DEPTH, created,
                    configPTHREAD_PRIORITY, nullptr) != pdPASS) {
        free(created);
        return EAGAIN;
    }
    return 0;
}

int pthread_join(pthread_t thread, void** result) {
    (void)xSemaphoreTake(thread->done, portMAX_DELAY);
    if (result != nullptr) {
        *result = thread->result;
    }
    vSemaphoreDelete(thread->done);
    free(thread);
    return 0;
}

int pthread_detach(pthread_t thread) {
    taskENTER_CRITICAL();
    int finished = thread->finished;
    thread->detached = 1;
    taskEXIT_CRITICAL();
    if (finished) {
        // Já terminou: quem libera o bloco é este lado, depois do aviso dela.
        return pthread_join(thread, nullptr);
    }
    return 0;
}

int pthread_cancel(pthread_t thread) {
    (void)thread;
    return ENOSYS;
}

int pthread_attr_init(pthread_attr_t* attr) {
    attr->detached = 0;
    return 0;
}

int pthread_attr_destroy(pthread_attr_t* attr) {
    (void)attr;
    return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t* attr, int state) {
    attr->detached = state == PTHREAD_CREATE_DETACHED;
    return 0;
}

int pthread_getschedparam(pthread_t thread, int* policy,
                          struct sched_param* param) {
    (void)thread;
    (void)policy;
    (void)param;
    return ENOSYS;
}

int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param* param) {
    (void)thread;
    (void)policy;
    (void)param;
    return ENOSYS;
}

int sched_yield(void) {
    taskYIELD();
    return 0;
}

int pthread_mutexattr_init(pthread_mutexattr_t* attr) {
    attr->kind = PTHREAD_MUTEX_NORMAL;
    return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t* attr) {
    (void)attr;
    return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t* attr, int kind) {
    attr->kind = kind;
    return 0;
}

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
static int Lock(pthread_mutex_t* mutex, TickType_t wait) {
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        return 0;
    }
    SemaphoreHandle_t handle = Handle(mutex);
    BaseType_t taken = mutex->kind == PTHREAD_MUTEX_RECURSIVE
                           ? xSemaphoreTakeRecursive(handle, wait)
                           : xSemaphoreTake(handle, wait);
    return taken == pdTRUE ? 0 : EBUSY;
}

int pthread_mutex_lock(pthread_mutex_t* mutex) {
    return Lock(mutex, portMAX_DELAY);
}

int pthread_mutex_trylock(pthread_mutex_t* mutex) { return Lock(mutex, 0); }

int pthread_mutex_timedlock(pthread_mutex_t* mutex,
                            const struct timespec* when) {
    return Lock(mutex, TicksUntil(when)) == 0 ? 0 : ETIMEDOUT;
}

int pthread_mutex_unlock(pthread_mutex_t* mutex) {
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        return 0;
    }
    SemaphoreHandle_t handle = Handle(mutex);
    if (mutex->kind == PTHREAD_MUTEX_RECURSIVE) {
        (void)xSemaphoreGiveRecursive(handle);
    } else {
        (void)xSemaphoreGive(handle);
    }
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t* mutex) {
    if (mutex->handle != nullptr) {
        vSemaphoreDelete(mutex->handle);
        mutex->handle = nullptr;
    }
    return 0;
}

int pthread_cond_init(pthread_cond_t* cond, const void* attr) {
    (void)attr;
    cond->seq = 0;
    return 0;
}

int pthread_cond_destroy(pthread_cond_t* cond) {
    (void)cond;
    return 0;
}

// Um aviso acorda todos os que esperam; o POSIX permite acordar a mais.
int pthread_cond_broadcast(pthread_cond_t* cond) {
    taskENTER_CRITICAL();
    cond->seq = cond->seq + 1;
    taskEXIT_CRITICAL();
    return 0;
}

int pthread_cond_signal(pthread_cond_t* cond) {
    return pthread_cond_broadcast(cond);
}

// Espera por consulta a cada tick até um aviso ou o instante when, que pode
// ser nulo.
static int Wait(pthread_cond_t* cond, pthread_mutex_t* mutex,
                const struct timespec* when) {
    unsigned seen = cond->seq;
    int status = 0;
    (void)pthread_mutex_unlock(mutex);
    while (cond->seq == seen) {
        if (when != nullptr && TicksUntil(when) == 0) {
            status = ETIMEDOUT;
            break;
        }
        vTaskDelay(1);
    }
    (void)pthread_mutex_lock(mutex);
    return status;
}

int pthread_cond_wait(pthread_cond_t* cond, pthread_mutex_t* mutex) {
    return Wait(cond, mutex, nullptr);
}

int pthread_cond_timedwait(pthread_cond_t* cond, pthread_mutex_t* mutex,
                           const struct timespec* when) {
    return Wait(cond, mutex, when);
}

int pthread_rwlock_rdlock(pthread_rwlock_t* lock) {
    (void)lock;
    return ENOSYS;
}

int pthread_rwlock_tryrdlock(pthread_rwlock_t* lock) {
    (void)lock;
    return ENOSYS;
}

int pthread_rwlock_wrlock(pthread_rwlock_t* lock) {
    (void)lock;
    return ENOSYS;
}

int pthread_rwlock_trywrlock(pthread_rwlock_t* lock) {
    (void)lock;
    return ENOSYS;
}

int pthread_rwlock_unlock(pthread_rwlock_t* lock) {
    (void)lock;
    return ENOSYS;
}

// 0: não rodou; 1: rodando; 2: pronto.
int pthread_once(pthread_once_t* once, void (*init)(void)) {
    for (;;) {
        taskENTER_CRITICAL();
        int state = *once;
        if (state == 0) {
            *once = 1;
        }
        taskEXIT_CRITICAL();
        if (state == 2) {
            return 0;
        }
        if (state == 0) {
            init();
            *once = 2;
            return 0;
        }
        vTaskDelay(1);
    }
}

int pthread_key_create(pthread_key_t* key, void (*destructor)(void*)) {
    int status = EAGAIN;
    taskENTER_CRITICAL();
    if (key_total < kKeyCount) {
        destructors[key_total] = destructor;
        *key = key_total++;
        status = 0;
    }
    taskEXIT_CRITICAL();
    return status;
}

int pthread_key_delete(pthread_key_t key) {
    destructors[key] = nullptr;
    return 0;
}

void* pthread_getspecific(pthread_key_t key) { return values[key]; }

int pthread_setspecific(pthread_key_t key, const void* value) {
    values[key] = (void*)value;
    return 0;
}
