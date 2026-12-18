// Exceções de C++ em várias tarefas com preempção. Cada tarefa lança o próprio
// número, bloqueia dentro do catch e lança de novo a exceção corrente. O estado
// das exceções (__cxa_eh_globals) tem de ser de cada tarefa. O programa também
// confere o std::uncaught_exceptions() durante o desenrolar da pilha e a
// inicialização de uma variável static local por duas tarefas.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>

#include "FreeRTOS.h"
#include "task.h"

namespace {

// Tarefas e voltas de cada uma.
constexpr std::uint32_t kTasks = 3;
constexpr std::uint32_t kRounds = 100;

volatile std::uint32_t done;
volatile std::uint32_t rethrow_errors;
volatile std::uint32_t uncaught_errors;
volatile std::uint32_t static_errors;
volatile std::uint32_t constructions;

// Exceção com o número da tarefa que a lançou.
struct Error {
    std::uint32_t id;
};

// Bloqueia no destrutor, durante o desenrolar da pilha, e confere que só há a
// exceção desta tarefa em voo.
struct Probe {
    ~Probe() {
        vTaskDelay(1);
        if (std::uncaught_exceptions() != 1) {
            uncaught_errors = uncaught_errors + 1;
        }
    }
};

// Construção lenta de uma static local, para outra tarefa chegar no meio dela.
struct Slow {
    Slow() {
        constructions = constructions + 1;
        vTaskDelay(2);
    }
    std::uint32_t value{42};
};

__attribute__((noinline)) void Thrower(std::uint32_t id) {
    Probe probe;
    throw Error{id};
}

__attribute__((noinline)) std::uint32_t StaticValue() {
    static Slow slow;
    return slow.value;
}

void TaskBody(void* parameter) {
    auto id =
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(parameter));
    if (StaticValue() != 42) {
        static_errors = static_errors + 1;
    }
    for (std::uint32_t round = 0; round < kRounds; round++) {
        try {
            try {
                Thrower(id);
            } catch (const Error&) {
                // Tempo diferente por tarefa, para as entradas e saídas de
                // catch se intercalarem fora de ordem.
                vTaskDelay(id);
                throw;
            }
        } catch (const Error& error) {
            if (error.id != id) {
                rethrow_errors = rethrow_errors + 1;
            }
        }
    }
    done = done + 1;
    vTaskDelete(nullptr);
}

void Check(void* /*parameter*/) {
    while (done < kTasks) {
        vTaskDelay(1);
    }
    std::printf(
        "rethrow errors %u, uncaught errors %u, static errors %u, "
        "constructions %u\n",
        static_cast<unsigned>(rethrow_errors),
        static_cast<unsigned>(uncaught_errors),
        static_cast<unsigned>(static_errors),
        static_cast<unsigned>(constructions));
    bool passed = rethrow_errors == 0 && uncaught_errors == 0 &&
                  static_errors == 0 && constructions == 1;
    portDISABLE_INTERRUPTS();
    std::_Exit(passed ? 0 : 1);
}

}  // namespace

// Ganchos exigidos pelo núcleo.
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
    for (std::uintptr_t id = 1; id <= kTasks; id++) {
        xTaskCreate(TaskBody, "t", 2048, reinterpret_cast<void*>(id), 1,
                    nullptr);
    }
    xTaskCreate(Check, "check", 1024, nullptr, 2, nullptr);
    vTaskStartScheduler();
    return 1;
}
