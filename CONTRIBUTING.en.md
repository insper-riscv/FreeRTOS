# Contribution Guide

🌐 [Português](CONTRIBUTING.md) · [English](CONTRIBUTING.en.md)

This document defines how to contribute to the `FreeRTOS` repository. The code and documentation rules are the organization's, in [insper-riscv/.github/contributing](https://github.com/insper-riscv/.github/tree/main/contributing/en).

## 1. Guides per Language

| Files | Guide |
| :--- | :--- |
| `.c` and `.h` | [c.md](https://github.com/insper-riscv/.github/blob/main/contributing/en/c.md) |
| `.py` | [python.md](https://github.com/insper-riscv/.github/blob/main/contributing/en/python.md) |
| `.sh` | [bash.md](https://github.com/insper-riscv/.github/blob/main/contributing/en/bash.md) |
| `.md` | [markdown.md](https://github.com/insper-riscv/.github/blob/main/contributing/en/markdown.md) |

## 2. Tools

Build, simulation and checks run inside the organization images, never on the host system.

| Image | Use |
| :--- | :--- |
| `ghcr.io/insper-riscv/ci-elf` | RISC-V toolchain (GCC, picolibc, Spike) and `riscv-tools` to build and simulate |
| `ghcr.io/insper-riscv/dev_tools` | Style and documentation checks |

Python always with `uv` (`uv run`, `uv sync`), never `pip`.

## 3. FreeRTOS Dependency

The FreeRTOS kernel is the `extern/FreeRTOS-Kernel` submodule, pinned by stable tag. No file of it is copied or edited in this repository. The port configuration lives in `port/rv32`.

## 4. Pull Request

1. One subject per Pull Request, targeting the `main` branch.
2. Signed commits, and the last commit of the Pull Request is the GitHub App's.
3. Documentation in Portuguese and English, with the `*.md` and `*.en.md` pairs mirrored.
4. Files under `.github/` change only through the maintainer.
5. The CI runs the `C: Lint` (clang-format and clang-tidy), `Markdown: Lint` (the organization's Markdown guide) and `Repository: Tree` (standard files and the mirror between `docs/pt-br` and `docs/en`) jobs.
6. `main` requires one approval from someone other than the last pusher, resolved conversations and a merge commit.

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](LICENSE).
