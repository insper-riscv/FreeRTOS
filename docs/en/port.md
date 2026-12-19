# RV32 port

🌐 [Português](../pt-br/port.md) · [English](port.md)

## 1. Target

The port uses the RISC-V port for GCC that comes with the FreeRTOS kernel, and the port is written in C.

| Item | Value |
| :--- | :--- |
| Processor | A single RV32 hart, the unit that executes instructions |
| A extension | Absent, so there are no atomic instructions |
| Timer | CLINT, the block that counts time and raises the periodic interrupt |
| Interrupts | Machine interrupts of the processor |

The 10 MHz clock is that of the [`modular` simulation platform](https://github.com/insper-riscv/Insper-RISC-V/blob/main/src/simulation/modular/platform.yaml) of Insper-RISC-V. The base of the CLINT comes from `RV32_CLINT_BASE` of `rv32_platform.h`, which `riscv-tools` generates from `platform.yaml`, and so follows the address width of the platform. Without that header, the base of the `modular` platform applies, `0xE0000000`. `-DconfigPLATFORM_CLINT_BASE` replaces both.

## 2. Configuration

The values are in `port/rv32/FreeRTOSConfig.h`.

| Parameter | Value |
| :--- | :--- |
| Processor clock | 10 MHz |
| Rate of the tick, the periodic interrupt of the scheduler | 1000 Hz |
| Address of `mtime`, the counter of the CLINT | CLINT base plus `0xBFF8` |
| Address of `mtimecmp`, the value that raises the interrupt | CLINT base plus `0x4000` |
| Scheduling | Preemptive, with time slicing |
| Priority levels | 5 |
| Minimum stack of a task | 256 words |
| Interrupt stack | 256 words |
| Dynamic memory | `heap_4`, with 16 KiB |
| State of the C library | One block per task, with picolibc, the C library |
| Stack overflow check | Enabled |

In simulation, zeroing the variables before `main` takes time proportional to their size, so the heap is small.

## 3. Test program

The program in `tests/two-tasks` follows these steps.

1. Writes the trap handler of the port to `mtvec`, the register that holds the address of the trap handling.
2. Creates two tasks, which count one run and sleep for one tick.
3. Creates a software timer with a period of 5 ticks.
4. Starts the scheduler.
5. Once both tasks reach at least 10 runs each, the timer ends the program with code 0.

Running out of heap or overflowing a stack halts the program in an endless loop.

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](../../LICENSE).
