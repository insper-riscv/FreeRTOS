# Programs on Spike

🌐 [Português](../pt-br/spike.md) · [English](spike.md)

Spike is the reference simulator of the RISC-V architecture. `spike/run.sh` generates the libraries of one architecture, compiles FreeRTOS and the programs with them only, all with debug information (`-g`), and runs each program.

## 1. Run

The command runs in the `ci-elf` image, from the root of the repository, with `libs-build` and `dtc`, the device tree compiler that Spike calls.

```bash
spike/run.sh rv32im_zicsr ilp32
```

The two arguments are `-march` and `-mabi`. Further arguments choose the programs.

| Variable | Default | Effect |
| :--- | :--- | :--- |
| `LIBS_BUILD` | `libs-build` | Command that generates the libraries |
| `LIBS_CACHE` | `build/libs` | Folder of the generated libraries |
| `OUT` | `build/<march>` | Folder of the executables and of the link maps |
| `SUPPORT` | Every part | Parts of `port/libs` linked into the program, or none when empty |
| `THREADS` | `single` | Thread model of `libstdc++` (see [Several tasks](libs.md)) |

## 2. Programs

Each program ends with code 0 when it passes.

| Program | What it checks |
| :--- | :--- |
| `tests/two-tasks` | Two tasks and a software timer |
| `spike/libc-threads` | `errno` per task and concurrent `malloc` |
| `spike/exceptions` | Exceptions rethrown under preemption and a local `static` variable |
| `spike/shared-ptr` | Reference count of a shared `shared_ptr` |
| `spike/std-thread` | `std::thread`, `mutex`, `condition_variable`, `call_once`, local `static`, exception and `shared_ptr`, with `THREADS=posix` |

## 3. Read a failure

A program that fails states the origin before ending.

| Output | Cause |
| :--- | :--- |
| `EXCEPTION mcause=... mepc=... mtval=...` | The processor refused an instruction or an access |
| `ASSERT file:line` | A check of FreeRTOS failed |
| `stack overflow name` | The stack of the task ran out |

The `mepc` address becomes function and line with `addr2line`.

```bash
riscv32-unknown-elf-addr2line -fCpie build/rv32im_zicsr/exceptions.elf 0x800080a0
```

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](../../LICENSE).
