# Lab 5 - Escalonador de um robô

Simulador das tarefas de um robô. Cada uma se repete de tempos em tempos e precisa terminar antes da próxima repetição.

| Arquivo | O que faz |
|---|---|
| `scheduler.c` | Simula a CPU de 1 em 1 ms |
| `main.c` | Define as tarefas e mostra os resultados |

## Como executar

```bash
make
./robot
```

Não pede nada. O resultado é sempre o mesmo, porque nada é sorteado.

## Como ler a saída

```
Com herança
CccRcccrrRMMMMMMMMMMMMMRrrRMCC-------------RrrRMMMMMMMMMMMMMM--RrrR-------------
  R:   4 completas,  0 atrasadas, pior resposta de 7 ms para um prazo de 20
```

Cada caractere é 1 ms de CPU:

| Caractere | O que é |
|---|---|
| `S`, `M`, `C`, `R` | Sensor, motor, comunicação e controle |
| Letra minúscula | A tarefa está usando o barramento |
| `-` | A CPU ficou parada |

Embaixo fica o resumo de cada tarefa:

| Medida | O que é |
|---|---|
| Completas | Quantas repetições terminaram |
| Atrasadas | Quantas passaram do prazo |
| Pior resposta | Maior tempo entre a repetição começar a contar e terminar |

## Parte 1: Rate Monotonic e EDF

As três tarefas precisam de 98,6% da CPU. O resultado da comunicação:

| Forma | Quem usa a CPU | Atrasadas | Pior resposta (prazo de 35 ms) |
|---|---|---|---|
| Rate Monotonic | Quem se repete mais rápido | 4 de 6 | 40 ms |
| EDF | Quem está com o prazo mais perto | 0 de 6 | 32 ms |

## Parte 2: inversão de prioridade

A comunicação está com o barramento, e o controle, que é mais importante, precisa esperar:

```
Sem herança   CccRcMMMMMMMMMMMMMMccrrRR
Com herança   CccRcccrrRMMMMMMMMMMMMMRr
```

* **Sem herança:** o motor passa na frente da comunicação, e o controle espera os dois. Ele responde em 21 ms, para um prazo de 20.
* **Com herança:** a comunicação fica com a prioridade do controle, solta logo o barramento, e ele responde em 7 ms.

## Para experimentar

Mude a duração (`.duration`) no `main.c` e use `make` de novo:

| Mudança | O que acontece |
|---|---|
| Comunicação da parte 1, de 10 para 5 | O uso cai para 84,3%, e o Rate Monotonic não atrasa mais |
| Motor da parte 2, de 14 para 4 | Sem herança, o controle responde em 11 ms. Com herança, continua em 7 ms |

A segunda mostra o problema: sem herança, o controle depende da duração do motor, mesmo sem os dois dividirem nada.
