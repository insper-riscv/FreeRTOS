// std::thread, std::mutex, std::condition_variable e std::call_once sobre o
// pthread do FreeRTOS, com static local, exceção e shared_ptr nas mesmas
// threads e uma espera com prazo. Pede a libstdc++ de threads posix
// (THREADS=posix); com a libstdc++ sem threads o programa só devolve falha.
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>

#include "FreeRTOS.h"
#include "task.h"

// Ganchos exigidos pelo núcleo.
// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void vApplicationMallocFailedHook() { std::_Exit(4); }

// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void vApplicationStackOverflowHook(TaskHandle_t /*task*/,
                                              char* name) {
    std::printf("stack overflow %s\n", name);
    std::_Exit(5);
}

#ifndef _GLIBCXX_HAS_GTHREADS

int main() { return 2; }

#else

namespace {

constexpr int kThreads = 3;
constexpr int kRounds = 500;

std::mutex lock;
std::condition_variable finished;
std::once_flag once;
int total;
int ready;
int initializations;
int exception_errors;
std::shared_ptr<int> shared;

struct Slow {
    Slow() {
        initializations++;
        vTaskDelay(2);
    }
    int value{42};
};

int StaticValue() {
    static Slow slow;
    return slow.value;
}

void Worker(int id) {
    std::call_once(once, [] { initializations++; });
    if (StaticValue() != 42) {
        exception_errors++;
    }
    for (int round = 0; round < kRounds; round++) {
        std::shared_ptr<int> copy = shared;
    }
    for (int round = 0; round < kRounds / 10; round++) {
        try {
            try {
                throw id;
            } catch (int) {
                vTaskDelay(1);
                throw;
            }
        } catch (int caught) {
            if (caught != id) {
                exception_errors++;
            }
        }
    }
    for (int round = 0; round < kRounds; round++) {
        std::lock_guard<std::mutex> guard(lock);
        int seen = total;
        if ((round % 8) == 0) {
            taskYIELD();
        }
        total = seen + 1;
    }
    std::lock_guard<std::mutex> guard(lock);
    ready++;
    finished.notify_all();
}

void Run(void* /*parameter*/) {
    shared = std::make_shared<int>(1);
    std::thread threads[kThreads];
    for (int id = 0; id < kThreads; id++) {
        threads[id] = std::thread(Worker, id);
    }
    {
        std::unique_lock<std::mutex> guard(lock);
        finished.wait(guard, [] { return ready == kThreads; });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    bool timed_out = false;
    {
        std::unique_lock<std::mutex> guard(lock);
        timed_out = !finished.wait_for(guard, std::chrono::milliseconds(3),
                                       [] { return false; });
    }
    long count = shared.use_count();
    std::printf(
        "total %d, initializations %d, exception errors %d, use_count %ld, "
        "timed out %d\n",
        total, initializations, exception_errors, count,
        static_cast<int>(timed_out));
    // initializations conta o call_once e a static local.
    bool passed = total == kThreads * kRounds && initializations == 2 &&
                  exception_errors == 0 && count == 1 && timed_out;
    portDISABLE_INTERRUPTS();
    std::_Exit(passed ? 0 : 1);
}

}  // namespace

// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void freertos_risc_v_trap_handler();

int main() {
    __asm__ volatile("csrw mtvec, %0" ::"r"(freertos_risc_v_trap_handler));
    xTaskCreate(Run, "run", 2048, nullptr, 2, nullptr);
    vTaskStartScheduler();
    return 1;
}

#endif
