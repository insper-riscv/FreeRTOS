// Estado das exceções de C++ por tarefa. A libsupc++ construída sem threads
// guarda a pilha de exceções em um objeto global, e duas tarefas com uma
// exceção em voo se corrompem. Estas definições usam o TLS da picolibc, que o
// FreeRTOS troca a cada tarefa, no lugar das da biblioteca. Com a libstdc++ de
// threads posix a própria biblioteca faz isso, e este arquivo fica de fora.
#include <cxxabi.h>

namespace {

// O leiaute de __cxa_eh_globals na ABI: a exceção capturada no topo e o número
// de exceções em voo.
struct EhGlobals {
    void* caught_exceptions;
    unsigned uncaught_exceptions;
};

thread_local EhGlobals eh_globals;

abi::__cxa_eh_globals* Current() noexcept {
    return reinterpret_cast<abi::__cxa_eh_globals*>(&eh_globals);
}

}  // namespace

// NOLINTBEGIN(readability-identifier-naming): nomes exigidos pela ABI de C++.
extern "C" abi::__cxa_eh_globals* __cxxabiv1::__cxa_get_globals() noexcept {
    return Current();
}

extern "C" abi::__cxa_eh_globals*
__cxxabiv1::__cxa_get_globals_fast() noexcept {
    return Current();
}
// NOLINTEND(readability-identifier-naming)
