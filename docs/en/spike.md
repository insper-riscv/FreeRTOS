# Programs on Spike

🌐 [Português](../pt-br/spike.md) · [English](spike.md)

Spike is the reference simulator of the RISC-V architecture. The `Makefile` generates the libraries of one architecture, compiles FreeRTOS and the programs with them only, all with debug information (`-g`), and runs each program.

## 1. Run

The command runs in the `ci-elf` image, from the root of the repository cloned with its submodule.

```bash
make -j8 test
```

| Variable | Default | Effect |
| :--- | :--- | :--- |
| `MARCH` | `rv32imc_zicsr_zifencei_zilsd_zclsd` | The `-march` of the programs and of the libraries |
| `MABI` | `ilp32` | The `-mabi` |
| `LAYOUT` | `high` | With `low`, all memory sits below 64 MiB, which fits a 26-bit address |

A single program runs with `make run-pthread`, changing the name. Generating the libraries takes a few minutes and is redone when a header of `port/pthread/include` changes.

## 2. Programs

Each program ends with code 0 when it passes.

| Program | What it checks |
| :--- | :--- |
| `tests/two-tasks` | Two tasks and a software timer |
| `spike/libc-threads` | `errno` per task and concurrent `malloc` |
| `spike/pthread` | `pthread.h` and leaving `main` through `pthread_exit` |
| `spike/c11-threads` | `threads.h` |
| `spike/cxx-threads` | `libstdc++` threads, exceptions, local `static`, `thread_local` and `shared_ptr` |
| `spike/rust-threads` | The `freertos-threads` crate |

## 3. Read a failure

A program that fails states the origin before ending.

| Output | Cause |
| :--- | :--- |
| `FAIL name` | A check of the program failed |
| `EXCEPTION mcause=... mepc=... mtval=...` | The processor refused an instruction or an access |
| `ASSERT file:line` | A check of FreeRTOS failed |
| `stack overflow name` | The stack of the task ran out |

The `mepc` address becomes function and line with `addr2line`.

```bash
riscv32-unknown-elf-addr2line -fCpie build/<march>-ilp32/high/pthread.elf 0x800080a0
```

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](../../LICENSE).
