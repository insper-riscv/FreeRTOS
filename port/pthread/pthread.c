// Threads, pthread_once e dados por thread sobre o FreeRTOS. Cada thread é uma
// tarefa. Não há cancelamento, e uma tarefa criada com xTaskCreate não roda os
// destrutores das chaves ao ser apagada. Compilado com -fexceptions, para uma
// exceção de C++ que atravessa o pthread_once deixar o once como não rodado.
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "internal.h"
#include "semphr.h"
#include "task.h"

// Pilha, em palavras, e prioridade de uma thread criada por pthread_create. São
// macros para o FreeRTOSConfig.h ou o -D poderem trocar.
#ifndef RTOS_THREAD_STACK_DEPTH
#define RTOS_THREAD_STACK_DEPTH 2048
#endif
#ifndef RTOS_THREAD_PRIORITY
#define RTOS_THREAD_PRIORITY 1
#endif

struct PosixThread {
    SemaphoreHandle_t done;
    void* (*start)(void*);
    void* argument;
    void* result;
    bool detached;
    bool finished;
    bool is_main;
};

// Uma chave em uso e o destrutor dela; generation muda quando a posição é
// reaproveitada, e um valor antigo deixa de valer.
struct Key {
    void (*destructor)(void*);
    unsigned generation;
    bool used;
};

// O valor de uma chave numa thread.
struct Value {
    void* pointer;
    unsigned generation;
};

// Bloco da thread corrente; uma tarefa criada com xTaskCreate usa native.
static __thread struct PosixThread* current;
static __thread struct PosixThread native;
static __thread struct Value values[PTHREAD_KEYS_MAX];
static struct Key keys[PTHREAD_KEYS_MAX];
static struct PosixThread main_thread = {.detached = true, .is_main = true};

// Threads criadas ainda vivas e se o main saiu por pthread_exit: quando as duas
// coisas acabam, o programa termina.
static unsigned live_threads;
static bool main_exited;

// Faz da tarefa corrente a thread do main.
void AdoptMainThread(void) { current = &main_thread; }

// Bloco da thread corrente.
pthread_t pthread_self(void) { return current != nullptr ? current : &native; }

// Diz se dois identificadores são da mesma thread.
int pthread_equal(pthread_t a, pthread_t b) { return a == b; }

// Roda os destrutores das chaves que ainda têm valor.
static void RunDestructors(void) {
    bool again = true;
    for (int pass = 0; again && pass < PTHREAD_DESTRUCTOR_ITERATIONS; pass++) {
        again = false;
        for (unsigned key = 0; key < PTHREAD_KEYS_MAX; key++) {
            void* value = pthread_getspecific(key);
            values[key].pointer = nullptr;
            if (value != nullptr && keys[key].destructor != nullptr) {
                keys[key].destructor(value);
                again = true;
            }
        }
    }
}

// Libera o bloco e o semáforo de uma thread que acabou.
static void FreeThread(struct PosixThread* thread) {
    vSemaphoreDelete(thread->done);
    free(thread);
}

// Encerra a thread; a última, depois de o main sair, encerra o programa.
void pthread_exit(void* result) {
    struct PosixThread* self = current;
    RunDestructors();
    ReleaseWaker();
    if (self != nullptr) {
        taskENTER_CRITICAL();
        if (self->is_main) {
            main_exited = true;
        } else {
            live_threads--;
        }
        bool last = main_exited && live_threads == 0;
        bool detached = self->detached;
        self->result = result;
        self->finished = true;
        taskEXIT_CRITICAL();
        if (last) {
            exit(0);
        }
        if (!self->is_main) {
            if (detached) {
                FreeThread(self);
            } else {
                (void)xSemaphoreGive(self->done);
            }
        }
    }
    vTaskDelete(nullptr);
    abort();
}

// Corpo da tarefa de uma thread criada por pthread_create.
static void Trampoline(void* parameter) {
    current = parameter;
    pthread_exit(current->start(current->argument));
}

// Cria a tarefa de uma thread; EAGAIN quando falta memória.
int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                   void* (*start)(void*), void* argument) {
    struct PosixThread* created = calloc(1, sizeof(*created));
    if (created == nullptr) {
        return EAGAIN;
    }
    created->done = xSemaphoreCreateBinary();
    created->start = start;
    created->argument = argument;
    created->detached =
        attr != nullptr && attr->detached == PTHREAD_CREATE_DETACHED;
    if (created->done == nullptr) {
        free(created);
        return EAGAIN;
    }
    taskENTER_CRITICAL();
    live_threads++;
    taskEXIT_CRITICAL();
    // Escrito antes de a tarefa existir: ela pode rodar e ler *thread.
    *thread = created;
    if (xTaskCreate(Trampoline, "pthread", RTOS_THREAD_STACK_DEPTH, created,
                    RTOS_THREAD_PRIORITY, nullptr) != pdPASS) {
        taskENTER_CRITICAL();
        live_threads--;
        taskEXIT_CRITICAL();
        FreeThread(created);
        return EAGAIN;
    }
    return 0;
}

// Espera a thread terminar, entrega o resultado e libera o bloco.
int pthread_join(pthread_t thread, void** result) {
    if (thread == pthread_self()) {
        return EDEADLK;
    }
    if (thread->detached) {
        return EINVAL;
    }
    (void)xSemaphoreTake(thread->done, portMAX_DELAY);
    if (result != nullptr) {
        *result = thread->result;
    }
    FreeThread(thread);
    return 0;
}

// Solta a thread, que passa a liberar o próprio bloco.
int pthread_detach(pthread_t thread) {
    taskENTER_CRITICAL();
    bool finished = thread->finished;
    bool detached = thread->detached;
    thread->detached = true;
    taskEXIT_CRITICAL();
    if (detached) {
        return EINVAL;
    }
    if (finished) {
        // Terminou antes: o bloco é liberado aqui, depois do aviso dela.
        (void)xSemaphoreTake(thread->done, portMAX_DELAY);
        FreeThread(thread);
    }
    return 0;
}

// Não há cancelamento.
int pthread_cancel(pthread_t thread) {
    (void)thread;
    return ENOSYS;
}

// Atributos padrão: a thread é juntável.
int pthread_attr_init(pthread_attr_t* attr) {
    attr->detached = PTHREAD_CREATE_JOINABLE;
    return 0;
}

// Os atributos não alocam nada.
int pthread_attr_destroy(pthread_attr_t* attr) {
    (void)attr;
    return 0;
}

// Escolhe entre juntável e solta.
int pthread_attr_setdetachstate(pthread_attr_t* attr, int state) {
    attr->detached = state;
    return 0;
}

// Não há prioridade por thread.
int pthread_getschedparam(pthread_t thread, int* policy,
                          struct sched_param* param) {
    (void)thread;
    (void)policy;
    (void)param;
    return ENOSYS;
}

// Não há prioridade por thread.
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param* param) {
    (void)thread;
    (void)policy;
    (void)param;
    return ENOSYS;
}

// Cede o processador a outra tarefa pronta.
int sched_yield(void) {
    taskYIELD();
    return 0;
}

// Devolve o once para não rodado quando a inicialização saiu por uma exceção.
static void Abandon(pthread_once_t** pending) {
    if (*pending != nullptr) {
        **pending = 0;
    }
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
            // A norma não tem como agir quando uma exceção atravessa o C.
            [[gnu::cleanup(Abandon)]] pthread_once_t* pending = once;
            init();
            *once = 2;
            pending = nullptr;
            return 0;
        }
        vTaskDelay(1);
    }
}

// Reserva uma chave livre.
int pthread_key_create(pthread_key_t* key, void (*destructor)(void*)) {
    int status = EAGAIN;
    taskENTER_CRITICAL();
    for (unsigned slot = 0; slot < PTHREAD_KEYS_MAX; slot++) {
        if (!keys[slot].used) {
            keys[slot].used = true;
            keys[slot].destructor = destructor;
            keys[slot].generation++;
            *key = slot;
            status = 0;
            break;
        }
    }
    taskEXIT_CRITICAL();
    return status;
}

// Libera a chave, sem rodar destrutores.
int pthread_key_delete(pthread_key_t key) {
    if (key >= PTHREAD_KEYS_MAX || !keys[key].used) {
        return EINVAL;
    }
    keys[key].destructor = nullptr;
    keys[key].used = false;
    return 0;
}

// Valor da chave nesta thread.
void* pthread_getspecific(pthread_key_t key) {
    if (key >= PTHREAD_KEYS_MAX || !keys[key].used ||
        values[key].generation != keys[key].generation) {
        return nullptr;
    }
    return values[key].pointer;
}

// Guarda o valor da chave nesta thread.
int pthread_setspecific(pthread_key_t key, const void* value) {
    if (key >= PTHREAD_KEYS_MAX || !keys[key].used) {
        return EINVAL;
    }
    values[key].pointer = (void*)value;
    values[key].generation = keys[key].generation;
    return 0;
}
