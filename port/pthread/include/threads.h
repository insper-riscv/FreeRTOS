// <threads.h> do C11 e do C23 sobre o pthread deste porte. A picolibc não traz
// este cabeçalho.
#ifndef THREADS_H_
#define THREADS_H_

#include <pthread.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#else
// Até o C17, thread_local é uma macro deste cabeçalho.
#if __STDC_VERSION__ < 202311L
#define thread_local _Thread_local
#endif
#endif

typedef pthread_t thrd_t;
typedef int (*thrd_start_t)(void*);
typedef pthread_key_t tss_t;
typedef void (*tss_dtor_t)(void*);
typedef pthread_cond_t cnd_t;
typedef pthread_once_t once_flag;

typedef struct {
    pthread_mutex_t mutex;
} mtx_t;

#define ONCE_FLAG_INIT PTHREAD_ONCE_INIT
#define TSS_DTOR_ITERATIONS PTHREAD_DESTRUCTOR_ITERATIONS

enum { mtx_plain = 0, mtx_recursive = 1, mtx_timed = 2 };

enum {
    thrd_success = 0,
    thrd_busy = 1,
    thrd_error = 2,
    thrd_nomem = 3,
    thrd_timedout = 4
};

int thrd_create(thrd_t* thread, thrd_start_t start, void* argument);
int thrd_equal(thrd_t a, thrd_t b);
thrd_t thrd_current(void);
int thrd_sleep(const struct timespec* duration, struct timespec* remaining);
void thrd_yield(void);
[[noreturn]] void thrd_exit(int result);
int thrd_detach(thrd_t thread);
int thrd_join(thrd_t thread, int* result);

int mtx_init(mtx_t* mutex, int type);
int mtx_lock(mtx_t* mutex);
int mtx_timedlock(mtx_t* mutex, const struct timespec* when);
int mtx_trylock(mtx_t* mutex);
int mtx_unlock(mtx_t* mutex);
void mtx_destroy(mtx_t* mutex);

int cnd_init(cnd_t* cond);
int cnd_signal(cnd_t* cond);
int cnd_broadcast(cnd_t* cond);
int cnd_wait(cnd_t* cond, mtx_t* mutex);
int cnd_timedwait(cnd_t* cond, mtx_t* mutex, const struct timespec* when);
void cnd_destroy(cnd_t* cond);

void call_once(once_flag* flag, void (*init)(void));

int tss_create(tss_t* key, tss_dtor_t destructor);
void* tss_get(tss_t key);
int tss_set(tss_t key, void* value);
void tss_delete(tss_t key);

#ifdef __cplusplus
}
#endif

#endif  // THREADS_H_
