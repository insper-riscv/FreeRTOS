// Relógio e esperas do POSIX sobre os ticks do FreeRTOS. O tempo começa em
// zero com o escalonador, e todos os relógios são o mesmo.
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "internal.h"
#include "task.h"

static constexpr int64_t kNanosPerSecond = 1'000'000'000;
static constexpr int64_t kNanosPerTick = kNanosPerSecond / configTICK_RATE_HZ;

// Tempo desde o início do escalonador, em nanossegundos.
static int64_t Now(void) {
    return (int64_t)xTaskGetTickCount() * kNanosPerTick;
}

// Nanossegundos de um timespec, saturados no maior valor.
static int64_t Nanos(const struct timespec* time) {
    if (time->tv_sec >= INT64_MAX / kNanosPerSecond) {
        return INT64_MAX;
    }
    return ((int64_t)time->tv_sec * kNanosPerSecond) + time->tv_nsec;
}

// Ticks de uma duração, arredondados para cima e abaixo de portMAX_DELAY, que
// significa esperar para sempre.
static TickType_t Ticks(int64_t nanos) {
    if (nanos <= 0) {
        return 0;
    }
    int64_t ticks = ((nanos - 1) / kNanosPerTick) + 1;
    return ticks >= portMAX_DELAY ? portMAX_DELAY - 1 : (TickType_t)ticks;
}

// Ticks até o instante absoluto when.
TickType_t TicksUntil(const struct timespec* when) {
    return Ticks(Nanos(when) - Now());
}

// Tempo desde o escalonador, para qualquer relógio.
int clock_gettime(clockid_t clock, struct timespec* time) {
    (void)clock;
    int64_t now = Now();
    time->tv_sec = now / kNanosPerSecond;
    time->tv_nsec = now % kNanosPerSecond;
    return 0;
}

// O mesmo tempo, em microssegundos.
int gettimeofday(struct timeval* restrict time, void* restrict zone) {
    (void)zone;
    int64_t now = Now();
    time->tv_sec = now / kNanosPerSecond;
    time->tv_usec = (now % kNanosPerSecond) / 1000;
    return 0;
}

// Dorme ao menos a duração pedida.
int nanosleep(const struct timespec* duration, struct timespec* remaining) {
    (void)remaining;
    TickType_t ticks = Ticks(Nanos(duration));
    // O primeiro tick pode estar quase no fim: um a mais garante a duração.
    vTaskDelay(ticks == 0 ? 0 : ticks + 1);
    return 0;
}

// Dorme ao menos os microssegundos pedidos.
int usleep(useconds_t micros) {
    struct timespec duration = {.tv_sec = micros / 1'000'000,
                                .tv_nsec = (long)(micros % 1'000'000) * 1000};
    return nanosleep(&duration, nullptr);
}

// Dorme ao menos os segundos pedidos.
unsigned sleep(unsigned seconds) {
    struct timespec duration = {.tv_sec = seconds, .tv_nsec = 0};
    (void)nanosleep(&duration, nullptr);
    return 0;
}
