# Programas no Spike

🌐 [Português](spike.md) · [English](../en/spike.md)

O Spike é o simulador de referência da arquitetura RISC-V. O `spike/run.sh` gera as bibliotecas de uma arquitetura, compila o FreeRTOS e os programas só com elas, tudo com informação de depuração (`-g`), e roda cada programa.

## 1. Executar

O comando roda na imagem `ci-elf`, da raiz do repositório, com o `libs-build` e o `dtc`, o compilador de device tree que o Spike chama.

```bash
spike/run.sh rv32im_zicsr ilp32
```

Os dois argumentos são o `-march` e o `-mabi`. Outros argumentos escolhem os programas.

| Variável | Padrão | Efeito |
| :--- | :--- | :--- |
| `LIBS_BUILD` | `libs-build` | Comando que gera as bibliotecas |
| `LIBS_CACHE` | `build/libs` | Pasta das bibliotecas geradas |
| `OUT` | `build/<march>` | Pasta dos executáveis e dos mapas de ligação |
| `SUPPORT` | Todas as partes | Partes de `port/libs` ligadas no programa, ou nenhuma quando vazia |
| `THREADS` | `single` | Modelo de threads da `libstdc++` (veja [Várias tarefas](libs.md)) |

## 2. Programas

Cada programa termina com código 0 quando passa.

| Programa | O que confere |
| :--- | :--- |
| `tests/two-tasks` | Duas tarefas e um temporizador de software |
| `spike/libc-threads` | `errno` por tarefa e `malloc` ao mesmo tempo |
| `spike/exceptions` | Exceções relançadas com preempção e variável `static` local |
| `spike/shared-ptr` | Contagem de referências de um `shared_ptr` compartilhado |
| `spike/std-thread` | `std::thread`, `mutex`, `condition_variable`, `call_once`, `static` local, exceção e `shared_ptr`, com `THREADS=posix` |

## 3. Ler uma falha

Um programa que falha diz a origem antes de terminar.

| Saída | Causa |
| :--- | :--- |
| `EXCEPTION mcause=... mepc=... mtval=...` | O processador recusou uma instrução ou um acesso |
| `ASSERT arquivo:linha` | Uma verificação do FreeRTOS falhou |
| `stack overflow nome` | A pilha da tarefa acabou |

O endereço de `mepc` vira função e linha com o `addr2line`.

```bash
riscv32-unknown-elf-addr2line -fCpie build/rv32im_zicsr/exceptions.elf 0x800080a0
```

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
