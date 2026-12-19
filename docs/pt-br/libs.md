# As bibliotecas C e C++ com várias tarefas

🌐 [Português](libs.md) · [English](../en/libs.md)

As bibliotecas C (picolibc) e C++ (`libstdc++`) da organização são geradas sob demanda pelo comando `libs-build`, da imagem `ci-elf`, para a arquitetura do processador. A opção `--threads posix` faz a `libstdc++` usar o `pthread` de `port/pthread`, cuja pasta de cabeçalhos vem na variável `LIBS_PTHREAD_INCLUDE`.

```bash
LIBS_PTHREAD_INCLUDE="$PWD/port/pthread/include" libs-build --march rv32imc_zicsr_zilsd_zclsd \
  --mabi ilp32 --width 32 --out "$PWD/build/libs" --threads posix
```

O programa é compilado com `-D_GLIBCXX_GTHREAD_USE_WEAK=0`, porque numa ligação estática uma referência fraca ao `pthread` não traz a definição.

## 1. O que o programa fornece

Os objetos são ligados direto no programa, para valerem no lugar das definições das bibliotecas.

| Parte | Estado compartilhado que protege | Sintoma sem ela |
| :--- | :--- | :--- |
| `port/libs/locks.c` | `malloc`, `atexit`, ambiente e fuso, com as travas da picolibc | Acesso desalinhado dentro do `malloc` |
| `port/libs/cxx_unwind.cpp` | Tabela usada para desenrolar a pilha, preparada antes do escalonador | Aborto na primeira exceção lançada por duas tarefas |
| `freertos_atomics.c` | Operações atômicas num hart sem a extensão A, com as interrupções desligadas | Erro de ligação em `__atomic_*` |

O `freertos_atomics.c` é gerado pelo `riscv-tools`, pela chave [`generate.freertos`](https://github.com/insper-riscv/Tools/blob/main/docs/pt-br/modules/memory_map.md) do `platform.yaml`.

As travas suspendem o escalonador, portanto uma rotina de interrupção não pode chamar `malloc`. O `cxx_unwind.cpp` vem antes, na ligação, dos objetos que têm construtores globais.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
