# Compilação

🌐 [Português](build.md) · [English](../en/build.md)

## 1. Abrir a imagem

A compilação roda na imagem `ci-elf` da organização, que traz o compilador RISC-V e a picolibc, a biblioteca C. O comando parte da raiz do repositório clonado com o submódulo.

```bash
docker run --rm -it -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w ghcr.io/insper-riscv/ci-elf:latest bash
```

## 2. Compilar

Dentro da imagem, compile o programa de teste, o núcleo do FreeRTOS e o porte.

```bash
K=extern/FreeRTOS-Kernel
P=$K/portable/GCC/RISC-V
mkdir -p build && cd build
riscv32-unknown-elf-gcc -c --specs=picolibc.specs -march=rv32im_zicsr -mabi=ilp32 -std=gnu23 -O2 \
  -I../port/rv32 -I../$K/include -I../$P \
  -I../$P/chip_specific_extensions/RV32I_CLINT_no_extensions \
  ../tests/two-tasks/src.c ../$K/tasks.c ../$K/queue.c ../$K/list.c ../$K/timers.c \
  ../$K/portable/MemMang/heap_4.c ../$P/port.c ../$P/portASM.S
```

A pasta `build/` recebe um arquivo objeto para cada fonte.

## 3. Ligar o programa

Um executável precisa ainda do que depende da plataforma, isto é, do mapa de memória em que o programa vai rodar.

| Parte | Origem |
| :--- | :--- |
| Script de ligação e código de partida | Gerados pela chave [`generate.freertos`](https://github.com/insper-riscv/Tools/blob/main/docs/pt-br/modules/memory_map.md) do `riscv-tools` |
| `_exit`, a função que encerra o programa | Fornecida pelo projeto da plataforma |

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
