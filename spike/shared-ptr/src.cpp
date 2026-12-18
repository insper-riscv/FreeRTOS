// Contagem de referências de um std::shared_ptr compartilhado entre tarefas com
// preempção. Cada tarefa copia e solta o mesmo ponteiro muitas vezes; no fim a
// contagem tem de voltar a 1. Com a libstdc++ sem threads a contagem não é
// atômica.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "FreeRTOS.h"
#include "task.h"

namespace {

constexpr std::uint32_t kTasks = 4;
constexpr std::uint32_t kRounds = 200000;

volatile std::uint32_t done;
std::shared_ptr<int> shared;

__attribute__((noinline)) void Copy() {
    std::shared_ptr<int> copy = shared;
    __asm__ volatile("" ::"r"(&copy) : "memory");
}

void TaskBody(void* /*parameter*/) {
    for (std::uint32_t round = 0; round < kRounds; round++) {
        Copy();
    }
    taskENTER_CRITICAL();
    done = done + 1;
    taskEXIT_CRITICAL();
    vTaskDelete(nullptr);
}

void Check(void* /*parameter*/) {
    while (done < kTasks) {
        vTaskDelay(1);
    }
    long count = shared.use_count();
    std::printf("use_count %ld, expected 1\n", count);
    portDISABLE_INTERRUPTS();
    std::_Exit(count == 1 ? 0 : 1);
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
    shared = std::make_shared<int>(1);
    for (std::uint32_t id = 0; id < kTasks; id++) {
        xTaskCreate(TaskBody, "s", 1024, nullptr, 1, nullptr);
    }
    xTaskCreate(Check, "check", 1024, nullptr, 2, nullptr);
    vTaskStartScheduler();
    return 1;
}
