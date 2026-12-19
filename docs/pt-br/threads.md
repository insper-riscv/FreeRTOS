# Threads em C, C++ e Rust

🌐 [Português](threads.md) · [English](../en/threads.md)

Várias threads rodam num único hart RV32 sem a extensão A, cada uma como uma tarefa do FreeRTOS. A camada `port/pthread` entrega o `pthread` do POSIX, e o `<threads.h>` do C, o `std::thread` do C++ e o wrapper de Rust ficam sobre ela.

## 1. O `main` como primeira thread

Um programa ligado com `-Wl,--wrap=main` e `port/pthread/main.c` começa como no POSIX. O escalonador já está ligado quando o `main` roda, o retorno dele encerra o programa e o `pthread_exit` nele espera as outras threads. Um programa sem essa opção cria as próprias tarefas e chama `vTaskStartScheduler`.

## 2. O que há em cada linguagem

| Linguagem | Interface |
| :--- | :--- |
| C, POSIX | `pthread_create`, `join`, `detach`, `exit`, `mutex` (normal e recursiva), `cond`, `rwlock`, `once`, chaves com destrutor, `sched_yield`, `nanosleep` |
| C, C11 e C23 | `thrd_*`, `mtx_*`, `cnd_*`, `call_once`, `tss_*`, `thread_local` |
| C++ | `std::thread`, `mutex`, `recursive_mutex`, `shared_mutex`, `condition_variable`, `call_once`, `thread_local`, variável `static` local, exceções e `shared_ptr` |
| Rust | `spawn` com resultado, `Mutex`, `Condvar`, `Once`, `sleep` e `yield_now` |

O `_Thread_local` e o `errno` são por thread, pelo armazenamento de thread da picolibc.

## 3. Compilar

As bibliotecas C e C++ são geradas pelo `libs-build` com o modelo de threads `posix` (veja [As bibliotecas](libs.md)). O `FreeRTOSConfig.h` precisa de `configUSE_RECURSIVE_MUTEXES=1`.

| Programa | Arquivos ligados, além do núcleo e de `port/libs` |
| :--- | :--- |
| C com `pthread.h` | `pthread.c`, `sync.c` e `clock.c` |
| C com `threads.h` | Os anteriores e `threads.c` |
| C++ | Os de `pthread.h`, com `-D_GLIBCXX_GTHREAD_USE_WEAK=0` |
| Rust | Os de `pthread.h` e a biblioteca estática do programa |

O `pthread.c` é compilado com `-fexceptions`, para uma exceção de C++ que atravessa o `pthread_once` deixar a inicialização como não feita.

## 4. Rust

O crate `rust/freertos-threads` é `no_std` e não tem dependências. O programa é uma biblioteca estática que exporta o `main`, como em `spike/rust-threads`. O alvo é o `riscv32i-unknown-none-elf`, com as extensões do processador em `-Ctarget-feature`. Sem a extensão A não há `Arc`, e o estado compartilhado fica em `static`.

## 5. Ajustes

| Macro | Padrão | Efeito |
| :--- | :--- | :--- |
| `RTOS_THREAD_STACK_DEPTH` | 2048 palavras | Pilha de uma thread |
| `RTOS_THREAD_PRIORITY` | 1 | Prioridade de uma thread |
| `RTOS_MAIN_STACK_DEPTH` | 4096 palavras | Pilha da thread do `main` |

## 6. Limites

1. Há um só hart, e nenhuma função pode ser chamada de uma rotina de interrupção.
2. Não há cancelamento, prioridade por `pthread_setschedparam` nem tamanho de pilha por thread.
3. São 16 chaves de dados por thread.
4. As esperas com prazo têm a resolução do tick, e todos os relógios contam desde o início do escalonador.
5. Uma tarefa criada com `xTaskCreate` não roda os destrutores das chaves ao ser apagada.
6. Na trava de leitura e escrita, um escritor espera enquanto houver leitores chegando.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
