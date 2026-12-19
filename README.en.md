# FreeRTOS

🌐 [Português](README.md) · [English](README.en.md)

Port of [FreeRTOS](https://www.freertos.org) to the 32-bit RISC-V SoC of the [insper-riscv](https://github.com/insper-riscv) organization.

## 1. What is here

**Code**

| Path | Content |
| :--- | :--- |
| `port/rv32` | Port configuration, the `FreeRTOSConfig.h` |
| `port/libs` | Support of the picolibc and of `libstdc++` for several tasks |
| `port/pthread` | `pthread` and `<threads.h>` on top of FreeRTOS |
| `rust/freertos-threads` | Threads, locks and condition variables for `no_std` Rust |
| `spike` | Programs with several threads on the Spike simulator |
| `tests/two-tasks` | Test program with two tasks and a software timer |

**Dependency**

| Path | Content |
| :--- | :--- |
| `extern/FreeRTOS-Kernel` | Official FreeRTOS kernel, as a submodule, neither copied nor edited |

The target is a single RV32 hart, without the A extension, with the timer of the CLINT. The hart is the unit of the processor that executes instructions, and the CLINT is the block that counts time and raises the periodic interrupt.

## 2. How to use and test

Get the code with the submodule.

```bash
git clone --recurse-submodules https://github.com/insper-riscv/FreeRTOS.git
cd FreeRTOS
```

Open the image with the compiler and the checkers of the organization.

```bash
docker run --rm -it -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w ghcr.io/insper-riscv/ci-elf:latest bash
```

Inside it, check the C code, the documents and the file tree.

```bash
riscv-tools --root . check-guides --lang c-cpp
riscv-tools --root . check-guides --lang markdown
riscv-tools --root . check-tree --kind tools
```

To run the programs on Spike, use `make -j8 test`. To compile the test program by hand, follow the [build guide](docs/en/build.md). Its simulation on the processor runs in the suite of the [Tests](https://github.com/insper-riscv/Tests) repository.

## 3. Where to start

| I want to | Read |
| :--- | :--- |
| Understand the port configuration | [RV32 port](docs/en/port.md) |
| Compile the test program | [Build](docs/en/build.md) |
| Use threads in C, C++ or Rust | [Threads](docs/en/threads.md) |
| Run on the simulator | [Programs on Spike](docs/en/spike.md) |
| See every document | [Documentation index](docs/en/README.md) |
| Contribute | [CONTRIBUTING.en.md](CONTRIBUTING.en.md) |
| Know who made it | [AUTHORS.en.md](AUTHORS.en.md) |

## 4. Licenses

| Part | License |
| :--- | :--- |
| This repository | [Apache License, Version 2.0](LICENSE) |
| `extern/FreeRTOS-Kernel` | MIT, as in the `LICENSE.md` of the submodule itself |

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](LICENSE).
