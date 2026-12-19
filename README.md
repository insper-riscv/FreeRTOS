# FreeRTOS

🌐 [Português](README.md) · [English](README.en.md)

Porte do [FreeRTOS](https://www.freertos.org) para o SoC RISC-V de 32 bits da organização [insper-riscv](https://github.com/insper-riscv).

## 1. O que há aqui

**Código**

| Caminho | Conteúdo |
| :--- | :--- |
| `port/rv32` | Configuração do porte, o `FreeRTOSConfig.h` |
| `port/libs` | Apoio da picolibc e da `libstdc++` a várias tarefas |
| `port/pthread` | `pthread` e `<threads.h>` sobre o FreeRTOS |
| `rust/freertos-threads` | Threads, travas e variáveis de condição para Rust `no_std` |
| `spike` | Programas de várias threads no simulador Spike |
| `tests/two-tasks` | Programa de teste com duas tarefas e um temporizador de software |

**Dependência**

| Caminho | Conteúdo |
| :--- | :--- |
| `extern/FreeRTOS-Kernel` | Núcleo oficial do FreeRTOS, como submódulo, sem cópia nem edição |

O alvo é um único hart RV32, sem a extensão A, com o temporizador do CLINT. O hart é a unidade do processador que executa instruções, e o CLINT é o bloco que conta o tempo e gera a interrupção periódica.

## 2. Como usar e testar

Obtenha o código com o submódulo.

```bash
git clone --recurse-submodules https://github.com/insper-riscv/FreeRTOS.git
cd FreeRTOS
```

Abra a imagem com o compilador e os verificadores da organização.

```bash
docker run --rm -it -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w ghcr.io/insper-riscv/ci-elf:latest bash
```

Dentro dela, confira o código C, os documentos e a árvore de arquivos.

```bash
riscv-tools --root . check-guides --lang c-cpp
riscv-tools --root . check-guides --lang markdown
riscv-tools --root . check-tree --kind tools
```

Para rodar os programas no Spike, use `make -j8 test`. Para compilar o programa de teste à mão, siga a [compilação](docs/pt-br/build.md). A simulação dele no processador roda na suíte do repositório [Tests](https://github.com/insper-riscv/Tests).

## 3. Por onde começar

| Quero | Leia |
| :--- | :--- |
| Entender a configuração do porte | [Porte para o RV32](docs/pt-br/port.md) |
| Compilar o programa de teste | [Compilação](docs/pt-br/build.md) |
| Usar threads em C, C++ ou Rust | [Threads](docs/pt-br/threads.md) |
| Rodar no simulador | [Programas no Spike](docs/pt-br/spike.md) |
| Ver todos os documentos | [Índice da documentação](docs/pt-br/README.md) |
| Contribuir | [CONTRIBUTING.md](CONTRIBUTING.md) |
| Saber quem fez | [AUTHORS.md](AUTHORS.md) |

## 4. Licenças

| Parte | Licença |
| :--- | :--- |
| Este repositório | [Apache License, Version 2.0](LICENSE) |
| `extern/FreeRTOS-Kernel` | MIT, conforme o `LICENSE.md` do próprio submódulo |

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](LICENSE).
