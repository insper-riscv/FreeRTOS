# Porte para o RV32

🌐 [Português](port.md) · [English](../en/port.md)

## 1. Alvo

O porte usa o porte RISC-V para GCC que vem no núcleo do FreeRTOS, e o código deste repositório é escrito em C.

| Item | Valor |
| :--- | :--- |
| Processador | Um único hart RV32, a unidade que executa instruções |
| Extensão A | Ausente, portanto sem instruções atômicas |
| Temporizador | CLINT, o bloco que conta o tempo e gera a interrupção periódica |
| Interrupções | Interrupções de máquina do processador |

Os endereços do CLINT e o relógio de 10 MHz são os da [plataforma de simulação `modular`](https://github.com/insper-riscv/Insper-RISC-V/blob/main/src/simulation/modular/platform.yaml) do Insper-RISC-V.

## 2. Configuração

Os valores ficam em `port/rv32/FreeRTOSConfig.h`.

| Parâmetro | Valor |
| :--- | :--- |
| Relógio do processador | 10 MHz |
| Frequência do tick, a interrupção periódica do escalonador | 1000 Hz |
| Endereço de `mtime`, o contador do CLINT | `0xE000BFF8` |
| Endereço de `mtimecmp`, o valor que dispara a interrupção | `0xE0004000` |
| Escalonamento | Preemptivo, com divisão de tempo |
| Níveis de prioridade | 5 |
| Pilha mínima de uma tarefa | 256 palavras |
| Pilha das interrupções | 256 palavras |
| Memória dinâmica | `heap_4`, com 16 KiB |
| Estado da biblioteca C | Um bloco por tarefa, com a picolibc, a biblioteca C |
| Verificação de estouro de pilha | Ativada |

Na simulação, zerar as variáveis antes de `main` leva tempo proporcional ao tamanho delas, por isso o heap é pequeno.

## 3. Programa de exemplo

O programa em `examples/two-tasks` segue estes passos.

1. Grava em `mtvec`, o registrador do endereço de tratamento de interrupções, a rotina de tratamento do porte.
2. Cria duas tarefas, que contam uma execução e dormem um tick.
3. Cria um temporizador de software com período de 5 ticks.
4. Inicia o escalonador.
5. Quando as duas tarefas somam ao menos 10 execuções cada, o temporizador encerra o programa com código 0.

A falta de heap ou o estouro de uma pilha travam o programa em um laço sem fim.

---

Copyright 2026 Insper. Licenciado sob a [Apache License, Version 2.0](../../LICENSE).
