# Várias tarefas e as bibliotecas C e C++

🌐 [Português](libs.md) · [English](../en/libs.md)

As bibliotecas C (picolibc) e C++ (`libstdc++`) da organização são geradas sob demanda pelo comando `libs-build`, da imagem `ci-elf`, para a arquitetura do processador. O GCC é construído sem suporte a threads, então um programa com várias tarefas precisa dos arquivos de `port/libs`.

## 1. Partes

Os objetos são ligados direto no programa, para valerem no lugar das definições das bibliotecas.

| Arquivo | Estado compartilhado que protege | Sintoma sem ele |
| :--- | :--- | :--- |
| `port/libs/locks.c` | `malloc`, `atexit`, ambiente e fuso, com as travas da picolibc | Acesso desalinhado dentro do `malloc` |
| `port/libs/atomics.c` | Operações atômicas de 4 bytes num hart sem a extensão A | Erro de ligação em `__atomic_*` |
| `port/libs/cxx_eh_globals.cpp` | Pilha das exceções em voo, uma por tarefa | Uma tarefa relança a exceção de outra |
| `port/libs/cxx_guard.cpp` | Construção de uma variável `static` local | `__gnu_cxx::recursive_init_error` na segunda tarefa |
| `port/libs/cxx_unwind.cpp` | Tabela usada para desenrolar a pilha, preparada antes do escalonador | Aborto na primeira exceção lançada por duas tarefas |

As travas suspendem o escalonador, portanto uma rotina de interrupção não pode chamar `malloc`.

## 2. Contagem de referências

A contagem de referências do `std::shared_ptr` é decidida pelos cabeçalhos da `libstdc++` e não é atômica na biblioteca sem threads. Um `shared_ptr` usado por mais de uma tarefa exige a `libstdc++` de threads `posix` (seção 3) ou uma trava do programa em volta de cada cópia.

## 3. `libstdc++` com threads

Com o modelo de threads `posix`, a `libstdc++` usa o `pthread` de `port/pthread` para as exceções, as variáveis `static`, o `shared_ptr`, o `std::thread`, o `std::mutex` e o `std::condition_variable`. A geração exige um `libs-build` que aceite `--threads posix` e a variável `LIBS_PTHREAD_INCLUDE`, com a pasta de `pthread.h`.

O programa é compilado com `-D_GLIBCXX_GTHREAD_USE_WEAK=0`, porque numa ligação estática uma referência fraca ao `pthread` não traz a definição. Os arquivos `cxx_eh_globals.cpp` e `cxx_guard.cpp` ficam de fora.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
