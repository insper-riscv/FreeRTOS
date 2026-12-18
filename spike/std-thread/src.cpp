// std::thread, std::mutex, std::condition_variable e std::call_once sobre o
// pthread do FreeRTOS. Só existe com a libstdc++ de threads posix.
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

#include "FreeRTOS.h"
#include "task.h"

namespace {

constexpr int kThreads = 3;
constexpr int kRounds = 500;

std::mutex lock;
std::condition_variable finished;
std::once_flag once;
int total;
int ready;
int initializations;

void Worker() {
    std::call_once(once, [] { initializations++; });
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
    std::thread threads[kThreads];
    for (auto& thread : threads) {
        thread = std::thread(Worker);
    }
    {
        std::unique_lock<std::mutex> guard(lock);
        finished.wait(guard, [] { return ready == kThreads; });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    std::printf("total %d, initializations %d\n", total, initializations);
    bool passed = total == kThreads * kRounds && initializations == 1;
    portDISABLE_INTERRUPTS();
    std::_Exit(passed ? 0 : 1);
}

}  // namespace

// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void vApplicationMallocFailedHook() { std::_Exit(4); }

// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void vApplicationStackOverflowHook(TaskHandle_t /*task*/,
                                              char* name) {
    std::printf("stack overflow %s\n", name);
    std::_Exit(5);
}

// NOLINTNEXTLINE(readability-identifier-naming): o nome é exigido pelo núcleo.
extern "C" void freertos_risc_v_trap_handler();

int main() {
    __asm__ volatile("csrw mtvec, %0" ::"r"(freertos_risc_v_trap_handler));
    xTaskCreate(Run, "run", 2048, nullptr, 2, nullptr);
    vTaskStartScheduler();
    return 1;
}
