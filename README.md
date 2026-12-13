# FreeRTOS

🌐 [Português](README.md) · [English](README.en.md)

Porte do [FreeRTOS](https://www.freertos.org) para o SoC RISC-V de 32 bits da organização [insper-riscv](https://github.com/insper-riscv). O repositório reúne a configuração do porte e um programa com duas tarefas e um temporizador de software, e usa o núcleo do FreeRTOS como dependência, sem copiá-lo. O alvo é um núcleo único RV32 sem a extensão A, com o CLINT como temporizador e as interrupções de máquina do núcleo, e o código é escrito em C. Os endereços do CLINT e o relógio de 10 MHz do `FreeRTOSConfig.h` são os da [plataforma de simulação `modular`](https://github.com/insper-riscv/Insper-RISC-V/blob/main/src/simulation/modular/platform.yaml) do Insper-RISC-V.

## 1. Estrutura

| Caminho | Conteúdo |
| :--- | :--- |
| `extern/FreeRTOS-Kernel` | O núcleo oficial do FreeRTOS, como submódulo fixado por tag |
| `port/rv32` | O `FreeRTOSConfig.h` do porte RISC-V |
| `examples/two-tasks` | O programa com duas tarefas e um temporizador de software |

## 2. Licenças

| Parte | Licença |
| :--- | :--- |
| Este repositório | [Apache License, Version 2.0](LICENSE) |
| `extern/FreeRTOS-Kernel` | MIT, conforme o `LICENSE.md` do próprio submódulo |

## 3. Obter o código

```bash
git clone --recurse-submodules https://github.com/insper-riscv/FreeRTOS.git
```

## 4. Documentação

- [AUTHORS.md](AUTHORS.md): autores do repositório.
- [CONTRIBUTING.md](CONTRIBUTING.md): regras de contribuição e verificação antes do Pull Request.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](LICENSE).
