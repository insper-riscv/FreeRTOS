// Static local com várias tarefas. A __cxa_guard_acquire da libstdc++ sem
// threads trata a segunda tarefa que chega durante a construção como recursão e
// lança recursive_init_error. Aqui ela espera. Uma recursão de verdade trava a
// tarefa. Com a libstdc++ de threads posix este arquivo fica de fora.
#include <cxxabi.h>

#include <cstdint>

#include "FreeRTOS.h"
#include "task.h"

namespace {

// Os dois primeiros bytes da variável de guarda: o primeiro é o da ABI, que o
// código gerado lê, e o segundo marca a construção em andamento.
constexpr int kDone = 0;
constexpr int kBusy = 1;

volatile std::uint8_t* Bytes(void* guard) {
    return static_cast<volatile std::uint8_t*>(guard);
}

}  // namespace

// NOLINTBEGIN(readability-identifier-naming): nomes exigidos pela ABI de C++.
extern "C" int __cxxabiv1::__cxa_guard_acquire(__cxxabiv1::__guard* guard) {
    volatile std::uint8_t* bytes = Bytes(guard);
    for (;;) {
        taskENTER_CRITICAL();
        bool done = bytes[kDone] != 0;
        bool claimed = !done && bytes[kBusy] == 0;
        if (claimed) {
            bytes[kBusy] = 1;
        }
        taskEXIT_CRITICAL();
        if (done || claimed) {
            return claimed ? 1 : 0;
        }
        vTaskDelay(1);
    }
}

extern "C" void __cxxabiv1::__cxa_guard_release(
    __cxxabiv1::__guard* guard) noexcept {
    __asm__ volatile("fence rw, w" ::: "memory");
    Bytes(guard)[kDone] = 1;
    Bytes(guard)[kBusy] = 0;
}

extern "C" void __cxxabiv1::__cxa_guard_abort(
    __cxxabiv1::__guard* guard) noexcept {
    Bytes(guard)[kBusy] = 0;
}
// NOLINTEND(readability-identifier-naming)
