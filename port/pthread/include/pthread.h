// pthread sobre o FreeRTOS, para um hart sem a extensão A: o que um programa
// em C e a libstdc++ de threads posix usam. Os tipos da picolibc são
// substituídos pelos nomes daqui.
#ifndef PTHREAD_H_
#define PTHREAD_H_

#include <sched.h>
#include <sys/types.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PosixThread* RtosPthread;

// Trava criada no primeiro uso; kind é PTHREAD_MUTEX_NORMAL ou _RECURSIVE.
typedef struct {
    void* handle;
    int kind;
} RtosPthreadMutex;

// Variável de condição: a fila de quem espera, na ordem de chegada.
typedef struct {
    struct PosixWaiter* head;
} RtosPthreadCond;

typedef struct {
    int kind;
} RtosPthreadMutexattr;

typedef struct {
    int detached;
} RtosPthreadAttr;

// Trava de leitura e escrita: readers é o número de leitores, ou -1 com um
// escritor.
typedef struct {
    RtosPthreadMutex lock;
    RtosPthreadCond changed;
    int readers;
} RtosPthreadRwlock;

typedef volatile int RtosPthreadOnce;
typedef unsigned RtosPthreadKey;

#define pthread_t RtosPthread
#define pthread_mutex_t RtosPthreadMutex
#define pthread_cond_t RtosPthreadCond
#define pthread_mutexattr_t RtosPthreadMutexattr
#define pthread_attr_t RtosPthreadAttr
#define pthread_rwlock_t RtosPthreadRwlock
#define pthread_once_t RtosPthreadOnce
#define pthread_key_t RtosPthreadKey

#define PTHREAD_MUTEX_NORMAL 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_MUTEX_INITIALIZER {0, PTHREAD_MUTEX_NORMAL}
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER {0, PTHREAD_MUTEX_RECURSIVE}
#define PTHREAD_COND_INITIALIZER {0}
#define PTHREAD_RWLOCK_INITIALIZER \
    {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 0}
#define PTHREAD_ONCE_INIT 0
#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1
#define PTHREAD_DESTRUCTOR_ITERATIONS 4
#define PTHREAD_KEYS_MAX 16

// O gthr-posix.h chama sched_yield, que o sched.h da picolibc não declara.
int sched_yield(void);

int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                   void* (*start)(void*), void* argument);
int pthread_join(pthread_t thread, void** result);
int pthread_detach(pthread_t thread);
int pthread_cancel(pthread_t thread);
[[noreturn]] void pthread_exit(void* result);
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

int pthread_rwlock_init(pthread_rwlock_t* lock, const void* attr);
int pthread_rwlock_destroy(pthread_rwlock_t* lock);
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

#ifdef __cplusplus
}
#endif

#endif  // PTHREAD_H_
