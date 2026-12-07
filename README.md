# FreeRTOS

🌐 [Português](README.md) · [English](README.en.md)

Porte do [FreeRTOS](https://www.freertos.org) para o SoC RISC-V de 32 bits da organização [insper-riscv](https://github.com/insper-riscv). O repositório reúne a configuração do porte, o script de ligação, um programa de teste com duas tarefas e a documentação, e usa o núcleo do FreeRTOS como dependência, sem copiá-lo. O alvo é um núcleo único RV32 sem a extensão A, em C, com o CLINT como temporizador e as interrupções de máquina do núcleo.

## 1. Estrutura

| Caminho | Conteúdo |
| :--- | :--- |
| `extern/FreeRTOS-Kernel` | O núcleo oficial do FreeRTOS, como submódulo fixado por tag |
| `port/rv32` | O cabeçalho do chip e o `FreeRTOSConfig.h` do porte RISC-V |
| `linker` | O script de ligação, gerado pelo `riscv-tools` a partir do `platform.yaml` |
| `examples/two-tasks` | O programa de teste com duas tarefas e um temporizador |
| `tests` | Os testes de simulação |
| `docs/pt-br` e `docs/en` | A documentação nos dois idiomas |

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
- [docs/pt-br](docs/pt-br): documentação técnica.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](LICENSE).
