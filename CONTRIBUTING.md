# Guia de Contribuição

🌐 [Português](CONTRIBUTING.md) · [English](CONTRIBUTING.en.md)

Este documento define como contribuir para o repositório `FreeRTOS`. As regras de código e de documentação são as da organização, em [insper-riscv/.github/contributing](https://github.com/insper-riscv/.github/tree/main/contributing/pt-br).

## 1. Guias por Linguagem

| Arquivos | Guia |
| :--- | :--- |
| `.c` e `.h` | [c.md](https://github.com/insper-riscv/.github/blob/main/contributing/pt-br/c.md) |
| `.cpp` | [cpp.md](https://github.com/insper-riscv/.github/blob/main/contributing/pt-br/cpp.md) |
| `.rs` | [rust.md](https://github.com/insper-riscv/.github/blob/main/contributing/pt-br/rust.md) |
| `.md` | [markdown.md](https://github.com/insper-riscv/.github/blob/main/contributing/pt-br/markdown.md) |

## 2. Ferramentas

Compilação, simulação e verificação rodam dentro das imagens da organização, nunca no sistema do hospedeiro.

| Imagem | Uso |
| :--- | :--- |
| `ghcr.io/insper-riscv/ci-elf` | Toolchain RISC-V (GCC, picolibc, Spike) e `riscv-tools` para compilar e simular |
| `ghcr.io/insper-riscv/dev_tools` | Verificações de estilo e de documentação |

Os programas compilam e rodam no Spike com `make -j8 test`, na `ci-elf`.

## 3. Dependência do FreeRTOS

O núcleo do FreeRTOS é o submódulo `extern/FreeRTOS-Kernel`, fixado por tag estável. Nenhum arquivo dele é copiado ou editado neste repositório. A configuração do porte vive em `port/rv32`.

## 4. Pull Request

1. Um assunto por Pull Request, para a branch `main`.
2. Commits assinados, e o último commit do Pull Request é o do GitHub App.
3. Documentação em português e em inglês, com os pares `*.md` e `*.en.md` espelhados.
4. Os arquivos em `.github/` só mudam pelo mantenedor.
5. O CI roda os jobs `C: Lint` (clang-format e clang-tidy), `C: Simulation (Spike)` (os programas de várias threads), `Rust: Lint` (rustfmt e clippy), `Markdown: Lint` (guia de Markdown da organização) e `Repository: Tree` (arquivos padrão, espelho entre `docs/pt-br` e `docs/en` e nomes antigos). Os dois jobs de C e de Rust em contêiner usam a imagem `ci-elf`.
6. A `main` exige uma aprovação de quem não fez o último push, as conversas resolvidas e a mesclagem por merge commit.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](LICENSE).
