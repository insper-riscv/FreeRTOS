// RV32_EXT: M, C, Zicsr
//
// pthread.h sobre o FreeRTOS: criação e junção, trava, variável de condição,
// once, chaves com destrutor, thread_local, trava recursiva, trava de leitura e
// escrita, esperas com prazo e a saída do main por pthread_exit. O programa
// termina com código 0 quando tudo confere.
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static constexpr int kThreads = 3;
static constexpr int kRounds = 200;
static constexpr int kItems = 50;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
static pthread_once_t once = PTHREAD_ONCE_INIT;
static pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;
static pthread_key_t key;
static int total;
static int slot;
static int initializations;
static int destructions;
static int failures;
static volatile bool last_ran;
static thread_local int local_value = 7;

static void Expect(bool condition, const char* what) {
    if (!condition) {
        printf("FAIL %s\n", what);
        failures++;
    }
}

static void Initialize(void) {
    initializations++;
    usleep(2000);
}

static void Destroy(void* value) {
    free(value);
    destructions++;
}

static void* Worker(void* parameter) {
    int id = (int)(intptr_t)parameter;
    (void)pthread_once(&once, Initialize);
    Expect(initializations == 1, "once finished before returning");
    Expect(local_value == 7, "thread_local starts from the image");
    local_value = id;
    int* owned = malloc(sizeof(*owned));
    *owned = id;
    Expect(pthread_setspecific(key, owned) == 0, "setspecific");
    for (int round = 0; round < kRounds; round++) {
        errno = id;
        pthread_mutex_lock(&lock);
        int seen = total;
        if ((round % 8) == 0) {
            sched_yield();
        }
        total = seen + 1;
        pthread_mutex_unlock(&lock);
        Expect(errno == id, "errno of the thread");
    }
    pthread_rwlock_rdlock(&rwlock);
    sched_yield();
    pthread_rwlock_unlock(&rwlock);
    Expect(local_value == id, "thread_local of the thread");
    Expect(*(int*)pthread_getspecific(key) == id, "getspecific");
    return (void*)(intptr_t)(id * 10);
}

// Produtor de kItems valores, um de cada vez, na posição única.
static void* Producer(void* parameter) {
    (void)parameter;
    for (int item = 1; item <= kItems; item++) {
        pthread_mutex_lock(&lock);
        while (slot != 0) {
            pthread_cond_wait(&not_full, &lock);
        }
        slot = item;
        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&lock);
    }
    pthread_exit((void*)(intptr_t)kItems);
}

static struct timespec After(long millis) {
    struct timespec when;
    clock_gettime(CLOCK_REALTIME, &when);
    when.tv_nsec += millis * 1'000'000;
    when.tv_sec += when.tv_nsec / 1'000'000'000;
    when.tv_nsec %= 1'000'000'000;
    return when;
}

static void TestTimeouts(void) {
    pthread_cond_t never = PTHREAD_COND_INITIALIZER;
    struct timespec before = After(0);
    struct timespec when = After(5);
    pthread_mutex_lock(&lock);
    Expect(pthread_cond_timedwait(&never, &lock, &when) == ETIMEDOUT,
           "cond_timedwait times out");
    Expect(pthread_mutex_trylock(&lock) == EBUSY, "trylock of a held mutex");
    pthread_mutex_unlock(&lock);
    struct timespec now = After(0);
    long elapsed = ((now.tv_sec - before.tv_sec) * 1000) +
                   ((now.tv_nsec - before.tv_nsec) / 1'000'000);
    Expect(elapsed >= 5, "the timeout waited");

    pthread_mutexattr_t attr;
    pthread_mutex_t recursive;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&recursive, &attr);
    Expect(pthread_mutex_lock(&recursive) == 0, "recursive lock");
    Expect(pthread_mutex_lock(&recursive) == 0, "recursive lock again");
    pthread_mutex_unlock(&recursive);
    pthread_mutex_unlock(&recursive);
    pthread_mutex_destroy(&recursive);

    pthread_rwlock_rdlock(&rwlock);
    Expect(pthread_rwlock_tryrdlock(&rwlock) == 0, "two readers");
    Expect(pthread_rwlock_trywrlock(&rwlock) == EBUSY, "writer waits readers");
    pthread_rwlock_unlock(&rwlock);
    pthread_rwlock_unlock(&rwlock);
    Expect(pthread_rwlock_trywrlock(&rwlock) == 0, "writer enters");
    Expect(pthread_rwlock_tryrdlock(&rwlock) == EBUSY, "reader waits writer");
    pthread_rwlock_unlock(&rwlock);
}

static void* Last(void* parameter) {
    (void)parameter;
    usleep(3000);
    last_ran = true;
    return nullptr;
}

// Roda no exit, que só pode vir depois da última thread.
static void Report(void) {
    Expect(last_ran, "the process waited for the last thread");
    printf("pthread: %d failures\n", failures);
    fflush(stdout);
    _Exit(failures == 0 ? 0 : 1);
}

int main(void) {
    Expect(pthread_key_create(&key, Destroy) == 0, "key_create");
    pthread_t threads[kThreads];
    for (int id = 0; id < kThreads; id++) {
        Expect(pthread_create(&threads[id], nullptr, Worker,
                              (void*)(intptr_t)(id + 1)) == 0,
               "create");
    }
    for (int id = 0; id < kThreads; id++) {
        void* result = nullptr;
        Expect(pthread_join(threads[id], &result) == 0, "join");
        Expect((int)(intptr_t)result == (id + 1) * 10, "result of join");
    }
    Expect(total == kThreads * kRounds, "mutex protects the counter");
    Expect(destructions == kThreads, "destructors of the keys");
    Expect(local_value == 7, "thread_local of main");
    Expect(pthread_join(pthread_self(), nullptr) == EDEADLK, "join of self");

    pthread_t producer;
    pthread_create(&producer, nullptr, Producer, nullptr);
    int sum = 0;
    for (int item = 0; item < kItems; item++) {
        pthread_mutex_lock(&lock);
        while (slot == 0) {
            pthread_cond_wait(&not_empty, &lock);
        }
        sum += slot;
        slot = 0;
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&lock);
    }
    pthread_join(producer, nullptr);
    Expect(sum == (kItems * (kItems + 1)) / 2, "producer and consumer");

    TestTimeouts();

    atexit(Report);
    pthread_attr_t detached;
    pthread_attr_init(&detached);
    pthread_attr_setdetachstate(&detached, PTHREAD_CREATE_DETACHED);
    pthread_t last;
    Expect(pthread_create(&last, &detached, Last, nullptr) == 0,
           "detached thread");
    pthread_exit(nullptr);
}
