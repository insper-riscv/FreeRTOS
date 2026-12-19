# Programas no Spike

🌐 [Português](spike.md) · [English](../en/spike.md)

O Spike é o simulador de referência da arquitetura RISC-V. O `Makefile` gera as bibliotecas de uma arquitetura, compila o FreeRTOS e os programas só com elas, tudo com informação de depuração (`-g`), e roda cada programa.

## 1. Executar

O comando roda na imagem `ci-elf`, da raiz do repositório clonado com o submódulo.

```bash
make -j8 test
```

| Variável | Padrão | Efeito |
| :--- | :--- | :--- |
| `MARCH` | `rv32imc_zicsr_zifencei_zilsd_zclsd` | O `-march` dos programas e das bibliotecas |
| `MABI` | `ilp32` | O `-mabi` |
| `LAYOUT` | `high` | Com `low`, toda a memória fica abaixo de 64 MiB, o que cabe num endereço de 26 bits |

Um programa só roda com `make run-pthread`, trocando o nome. A geração das bibliotecas leva alguns minutos e é refeita quando um cabeçalho de `port/pthread/include` muda.

## 2. Programas

Cada programa termina com código 0 quando passa.

| Programa | O que confere |
| :--- | :--- |
| `tests/two-tasks` | Duas tarefas e um temporizador de software |
| `spike/libc-threads` | `errno` por tarefa e `malloc` ao mesmo tempo |
| `spike/pthread` | `pthread.h` e a saída do `main` por `pthread_exit` |
| `spike/c11-threads` | `threads.h` |
| `spike/cxx-threads` | Threads da `libstdc++`, exceções, `static` local, `thread_local` e `shared_ptr` |
| `spike/rust-threads` | O crate `freertos-threads` |

## 3. Ler uma falha

Um programa que falha diz a origem antes de terminar.

| Saída | Causa |
| :--- | :--- |
| `FAIL nome` | Uma conferência do programa falhou |
| `EXCEPTION mcause=... mepc=... mtval=...` | O processador recusou uma instrução ou um acesso |
| `ASSERT arquivo:linha` | Uma verificação do FreeRTOS falhou |
| `stack overflow nome` | A pilha da tarefa acabou |

O endereço de `mepc` vira função e linha com o `addr2line`.

```bash
riscv32-unknown-elf-addr2line -fCpie build/<march>-ilp32/high/pthread.elf 0x800080a0
```

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
