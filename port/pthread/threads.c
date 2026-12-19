// <threads.h> do C11 e do C23: cada função traduz para o pthread deste porte.
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <threads.h>
#include <unistd.h>

// A função e o argumento de uma thread criada por thrd_create.
struct Start {
    thrd_start_t function;
    void* argument;
};

// Traduz o erro do pthread para o código de threads.h.
static int Status(int error) {
    switch (error) {
        case 0:
            return thrd_success;
        case EBUSY:
            return thrd_busy;
        case ETIMEDOUT:
            return thrd_timedout;
        case EAGAIN:
        case ENOMEM:
            return thrd_nomem;
        default:
            return thrd_error;
    }
}

// Adapta a função de thrd_start_t à do pthread.
static void* Run(void* parameter) {
    struct Start start = *(struct Start*)parameter;
    free(parameter);
    return (void*)(intptr_t)start.function(start.argument);
}

// Cria uma thread.
int thrd_create(thrd_t* thread, thrd_start_t function, void* argument) {
    struct Start* start = malloc(sizeof(*start));
    if (start == nullptr) {
        return thrd_nomem;
    }
    *start = (struct Start){.function = function, .argument = argument};
    int error = pthread_create(thread, nullptr, Run, start);
    if (error != 0) {
        free(start);
    }
    return Status(error);
}

// Diz se dois identificadores são da mesma thread.
int thrd_equal(thrd_t a, thrd_t b) { return pthread_equal(a, b); }

// Bloco da thread corrente.
thrd_t thrd_current(void) { return pthread_self(); }

// Dorme ao menos a duração pedida.
int thrd_sleep(const struct timespec* duration, struct timespec* remaining) {
    return nanosleep(duration, remaining);
}

// Cede o processador.
void thrd_yield(void) { (void)sched_yield(); }

// Encerra a thread; a última, depois de o main sair, encerra o programa.
void thrd_exit(int result) { pthread_exit((void*)(intptr_t)result); }

// Traduz o erro do pthread para o código de threads.h.
int thrd_detach(thrd_t thread) { return Status(pthread_detach(thread)); }

// Espera a thread e entrega o resultado.
int thrd_join(thrd_t thread, int* result) {
    void* value = nullptr;
    int error = pthread_join(thread, &value);
    if (error == 0 && result != nullptr) {
        *result = (int)(intptr_t)value;
    }
    return Status(error);
}

// Prepara a trava, recursiva ou não; toda trava aceita prazo.
int mtx_init(mtx_t* mutex, int type) {
    pthread_mutexattr_t attr = {.kind = (type & mtx_recursive) != 0
                                            ? PTHREAD_MUTEX_RECURSIVE
                                            : PTHREAD_MUTEX_NORMAL};
    return Status(pthread_mutex_init(&mutex->mutex, &attr));
}

// Espera a trava.
int mtx_lock(mtx_t* mutex) { return Status(pthread_mutex_lock(&mutex->mutex)); }

// Espera a trava até o instante when.
int mtx_timedlock(mtx_t* mutex, const struct timespec* when) {
    return Status(pthread_mutex_timedlock(&mutex->mutex, when));
}

// Pega a trava só se estiver livre.
int mtx_trylock(mtx_t* mutex) {
    return Status(pthread_mutex_trylock(&mutex->mutex));
}

// Solta a trava.
int mtx_unlock(mtx_t* mutex) {
    return Status(pthread_mutex_unlock(&mutex->mutex));
}

// Apaga a trava.
void mtx_destroy(mtx_t* mutex) { (void)pthread_mutex_destroy(&mutex->mutex); }

// Traduz o erro do pthread para o código de threads.h.
int cnd_init(cnd_t* cond) { return Status(pthread_cond_init(cond, nullptr)); }

// Traduz o erro do pthread para o código de threads.h.
int cnd_signal(cnd_t* cond) { return Status(pthread_cond_signal(cond)); }

// Traduz o erro do pthread para o código de threads.h.
int cnd_broadcast(cnd_t* cond) { return Status(pthread_cond_broadcast(cond)); }

// Espera um aviso.
int cnd_wait(cnd_t* cond, mtx_t* mutex) {
    return Status(pthread_cond_wait(cond, &mutex->mutex));
}

// Espera um aviso até o instante when.
int cnd_timedwait(cnd_t* cond, mtx_t* mutex, const struct timespec* when) {
    return Status(pthread_cond_timedwait(cond, &mutex->mutex, when));
}

// Libera a variável de condição.
void cnd_destroy(cnd_t* cond) { (void)pthread_cond_destroy(cond); }

// Roda init uma única vez.
void call_once(once_flag* flag, void (*init)(void)) {
    (void)pthread_once(flag, init);
}

// Reserva uma chave de dados por thread.
int tss_create(tss_t* key, tss_dtor_t destructor) {
    return Status(pthread_key_create(key, destructor));
}

// Valor da chave nesta thread.
void* tss_get(tss_t key) { return pthread_getspecific(key); }

// Guarda o valor da chave nesta thread.
int tss_set(tss_t key, void* value) {
    return Status(pthread_setspecific(key, value));
}

// Libera a chave.
void tss_delete(tss_t key) { (void)pthread_key_delete(key); }
