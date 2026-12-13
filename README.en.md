# FreeRTOS

🌐 [Português](README.md) · [English](README.en.md)

Port of [FreeRTOS](https://www.freertos.org) to the 32-bit RISC-V SoC of the [insper-riscv](https://github.com/insper-riscv) organization. The repository holds the port configuration and a program with two tasks and a software timer, and uses the FreeRTOS kernel as a dependency, without copying it. The target is a single RV32 core without the A extension, with the CLINT as the timer and the machine interrupts of the core, and the code is written in C. The CLINT addresses and the 10 MHz clock of `FreeRTOSConfig.h` are those of the [`modular` simulation platform](https://github.com/insper-riscv/Insper-RISC-V/blob/main/src/simulation/modular/platform.yaml) of Insper-RISC-V.

## 1. Layout

| Path | Content |
| :--- | :--- |
| `extern/FreeRTOS-Kernel` | The official FreeRTOS kernel, as a submodule pinned by tag |
| `port/rv32` | The `FreeRTOSConfig.h` of the RISC-V port |
| `examples/two-tasks` | The program with two tasks and a software timer |

## 2. Licenses

| Part | License |
| :--- | :--- |
| This repository | [Apache License, Version 2.0](LICENSE) |
| `extern/FreeRTOS-Kernel` | MIT, as in the `LICENSE.md` of the submodule itself |

## 3. Getting the code

```bash
git clone --recurse-submodules https://github.com/insper-riscv/FreeRTOS.git
```

## 4. Documentation

- [AUTHORS.en.md](AUTHORS.en.md): authors of the repository.
- [CONTRIBUTING.en.md](CONTRIBUTING.en.md): contribution rules and checks before the Pull Request.

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](LICENSE).
