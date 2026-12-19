// O que as partes do pthread dividem entre si.
#ifndef PTHREAD_INTERNAL_H_
#define PTHREAD_INTERNAL_H_

#include <time.h>

#include "FreeRTOS.h"

// Ticks que faltam até o instante absoluto when, arredondados para cima.
TickType_t TicksUntil(const struct timespec* when);

// Apaga o semáforo com que a thread corrente espera numa variável de condição.
void ReleaseWaker(void);

// Passa a tratar a tarefa corrente como a thread do main.
void AdoptMainThread(void);

#endif  // PTHREAD_INTERNAL_H_
