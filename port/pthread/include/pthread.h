// pthread mínimo sobre o FreeRTOS: só o que o gthr-posix.h do GCC declara, para
// a libstdc++ construída com o modelo de threads posix. Os tipos da picolibc
// são substituídos pelos nomes daqui.
#ifndef PTHREAD_H_
#define PTHREAD_H_

#include <sched.h>
#include <sys/types.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

// NOLINTBEGIN(readability-identifier-naming): nomes do POSIX.

typedef struct PosixThread* rtos_pthread_t;

// Trava criada no primeiro uso; kind é PTHREAD_MUTEX_NORMAL ou _RECURSIVE.
typedef struct {
    void* handle;
    int kind;
} rtos_pthread_mutex_t;

// Variável de condição: seq muda a cada aviso, e quem espera vê a mudança.
typedef struct {
    volatile unsigned seq;
} rtos_pthread_cond_t;

typedef struct {
    int kind;
} rtos_pthread_mutexattr_t;

typedef struct {
    int detached;
} rtos_pthread_attr_t;

typedef struct {
    int unused;
} rtos_pthread_rwlock_t;

typedef volatile int rtos_pthread_once_t;
typedef unsigned rtos_pthread_key_t;

#define pthread_t rtos_pthread_t
#define pthread_mutex_t rtos_pthread_mutex_t
#define pthread_cond_t rtos_pthread_cond_t
#define pthread_mutexattr_t rtos_pthread_mutexattr_t
#define pthread_attr_t rtos_pthread_attr_t
#define pthread_rwlock_t rtos_pthread_rwlock_t
#define pthread_once_t rtos_pthread_once_t
#define pthread_key_t rtos_pthread_key_t

#define PTHREAD_MUTEX_NORMAL 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_MUTEX_INITIALIZER {0, PTHREAD_MUTEX_NORMAL}
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER {0, PTHREAD_MUTEX_RECURSIVE}
#define PTHREAD_COND_INITIALIZER {0}
#define PTHREAD_ONCE_INIT 0
#define PTHREAD_CREATE_DETACHED 1

// O gthr-posix.h chama sched_yield, que o sched.h da picolibc não declara.
int sched_yield(void);

int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                   void* (*start)(void*), void* argument);
int pthread_join(pthread_t thread, void** result);
int pthread_detach(pthread_t thread);
int pthread_cancel(pthread_t thread);
void pthread_exit(void* result) __attribute__((noreturn));
pthread_t pthread_self(void);
int pthread_equal(pthread_t a, pthread_t b);

int pthread_attr_init(pthread_attr_t* attr);
int pthread_attr_destroy(pthread_attr_t* attr);
int pthread_attr_setdetachstate(pthread_attr_t* attr, int state);
int pthread_getschedparam(pthread_t thread, int* policy,
                          struct sched_param* param);
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param* param);

int pthread_mutexattr_init(pthread_mutexattr_t* attr);
int pthread_mutexattr_destroy(pthread_mutexattr_t* attr);
int pthread_mutexattr_settype(pthread_mutexattr_t* attr, int kind);
int pthread_mutex_init(pthread_mutex_t* mutex, const pthread_mutexattr_t* attr);
int pthread_mutex_destroy(pthread_mutex_t* mutex);
int pthread_mutex_lock(pthread_mutex_t* mutex);
int pthread_mutex_trylock(pthread_mutex_t* mutex);
int pthread_mutex_timedlock(pthread_mutex_t* mutex,
                            const struct timespec* when);
int pthread_mutex_unlock(pthread_mutex_t* mutex);

int pthread_cond_init(pthread_cond_t* cond, const void* attr);
int pthread_cond_destroy(pthread_cond_t* cond);
int pthread_cond_signal(pthread_cond_t* cond);
int pthread_cond_broadcast(pthread_cond_t* cond);
int pthread_cond_wait(pthread_cond_t* cond, pthread_mutex_t* mutex);
int pthread_cond_timedwait(pthread_cond_t* cond, pthread_mutex_t* mutex,
                           const struct timespec* when);

int pthread_rwlock_rdlock(pthread_rwlock_t* lock);
int pthread_rwlock_tryrdlock(pthread_rwlock_t* lock);
int pthread_rwlock_wrlock(pthread_rwlock_t* lock);
int pthread_rwlock_trywrlock(pthread_rwlock_t* lock);
int pthread_rwlock_unlock(pthread_rwlock_t* lock);

int pthread_once(pthread_once_t* once, void (*init)(void));
int pthread_key_create(pthread_key_t* key, void (*destructor)(void*));
int pthread_key_delete(pthread_key_t key);
void* pthread_getspecific(pthread_key_t key);
int pthread_setspecific(pthread_key_t key, const void* value);

// NOLINTEND(readability-identifier-naming)

#ifdef __cplusplus
}
#endif

#endif  // PTHREAD_H_
