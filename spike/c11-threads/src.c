// RV32_EXT: M, C, Zicsr
//
// <threads.h> do C11 e do C23 sobre o FreeRTOS: thrd_*, mtx_*, cnd_*,
// call_once, tss_* e thread_local. O programa termina com código 0 quando tudo
// confere.
#include <stdint.h>
#include <stdio.h>
#include <threads.h>
#include <time.h>

static constexpr int kThreads = 3;
static constexpr int kRounds = 200;

static mtx_t lock;
static cnd_t ready_changed;
static once_flag once = ONCE_FLAG_INIT;
static tss_t key;
static int total;
static int ready;
static int initializations;
static int destructions;
static int failures;
static thread_local int local_value;

static void Expect(bool condition, const char* what) {
    if (!condition) {
        printf("FAIL %s\n", what);
        failures++;
    }
}

static void Initialize(void) { initializations++; }

static void Destroy(void* value) {
    (void)value;
    destructions++;
}

static int Worker(void* parameter) {
    int id = *(int*)parameter;
    call_once(&once, Initialize);
    local_value = id;
    Expect(tss_set(key, parameter) == thrd_success, "tss_set");
    for (int round = 0; round < kRounds; round++) {
        mtx_lock(&lock);
        int seen = total;
        if ((round % 8) == 0) {
            thrd_yield();
        }
        total = seen + 1;
        mtx_unlock(&lock);
    }
    Expect(local_value == id, "thread_local");
    Expect(tss_get(key) == parameter, "tss_get");
    mtx_lock(&lock);
    ready++;
    cnd_broadcast(&ready_changed);
    mtx_unlock(&lock);
    if (id == kThreads) {
        thrd_exit(id * 10);
    }
    return id * 10;
}

static void TestTimeouts(void) {
    mtx_t timed;
    cnd_t never;
    Expect(mtx_init(&timed, mtx_timed | mtx_recursive) == thrd_success,
           "mtx_init");
    Expect(cnd_init(&never) == thrd_success, "cnd_init");
    Expect(mtx_lock(&timed) == thrd_success, "mtx_lock");
    Expect(mtx_trylock(&timed) == thrd_success, "recursive trylock");
    mtx_unlock(&timed);
    struct timespec when;
    timespec_get(&when, TIME_UTC);
    when.tv_nsec += 4'000'000;
    when.tv_sec += when.tv_nsec / 1'000'000'000;
    when.tv_nsec %= 1'000'000'000;
    Expect(cnd_timedwait(&never, &timed, &when) == thrd_timedout,
           "cnd_timedwait");
    struct timespec now;
    timespec_get(&now, TIME_UTC);
    Expect(now.tv_sec > when.tv_sec ||
               (now.tv_sec == when.tv_sec && now.tv_nsec >= when.tv_nsec),
           "timespec_get and the deadline share the clock");
    mtx_unlock(&timed);
    cnd_destroy(&never);
    mtx_destroy(&timed);
    struct timespec pause = {.tv_sec = 0, .tv_nsec = 2'000'000};
    Expect(thrd_sleep(&pause, nullptr) == 0, "thrd_sleep");
}

int main(void) {
    Expect(mtx_init(&lock, mtx_plain) == thrd_success, "mtx_init plain");
    Expect(cnd_init(&ready_changed) == thrd_success, "cnd_init ready");
    Expect(tss_create(&key, Destroy) == thrd_success, "tss_create");
    thrd_t threads[kThreads];
    int ids[kThreads];
    for (int index = 0; index < kThreads; index++) {
        ids[index] = index + 1;
        Expect(
            thrd_create(&threads[index], Worker, &ids[index]) == thrd_success,
            "thrd_create");
    }
    mtx_lock(&lock);
    while (ready < kThreads) {
        cnd_wait(&ready_changed, &lock);
    }
    mtx_unlock(&lock);
    for (int index = 0; index < kThreads; index++) {
        int result = 0;
        Expect(thrd_join(threads[index], &result) == thrd_success, "thrd_join");
        Expect(result == (index + 1) * 10, "result of thrd_join");
    }
    Expect(total == kThreads * kRounds, "mtx protects the counter");
    Expect(initializations == 1, "call_once");
    Expect(destructions == kThreads, "tss destructors");
    Expect(!thrd_equal(thrd_current(), threads[0]), "thrd_equal");
    TestTimeouts();
    printf("c11 threads: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
