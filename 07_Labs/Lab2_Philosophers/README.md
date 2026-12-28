# Lab 2 - Jantar dos filósofos

Cinco filósofos em uma mesa redonda, com um garfo entre cada dois. Para comer, cada um precisa dos dois garfos ao lado. Cada filósofo é uma thread, e cada garfo é um recurso.

| Forma | Como pega os garfos |
|---|---|
| Ingênua | O da esquerda e depois o da direita |
| Ordem | Sempre o de menor número primeiro |
| Monitor | Só pega se os dois estiverem livres |

## Como executar

```bash
make
./philosophers
```

Leva uns 2 segundos e não pede nada.

## O que significa a saída

```
5 filosofos, com 40 refeições para cada um

Forma       Refeições   Juntos   Conflitos  Espera (ms)   Total (ms)   Fim
Ingenua        0 de 200        0           0            -            -   travou
Ordem        200 de 200        2           0         4.16          325   terminou
Monitor      200 de 200        2           0         6.57          347   terminou
```

| Coluna | O que é |
|---|---|
| Refeições | Quantas foram feitas, de 5 x 40 = 200 |
| Juntos | Quantos comeram ao mesmo tempo, no máximo. Com 5 garfos, o limite é 2 |
| Conflitos | Vezes em que dois vizinhos comeram juntos. Precisa ser sempre 0 |
| Espera | Tempo médio entre ter fome e começar a comer |
| Total | Duração do jantar inteiro |
| Fim | `travou` se as refeições pararem de aumentar por cerca de 1 segundo |

A ingênua trava porque todos pegam o garfo da esquerda e esperam o da direita, que está com o vizinho. Ninguém solta, e ninguém come.

Os tempos mudam um pouco a cada execução.

## Para experimentar

No `dinner.h`, mude o `FORK_TIME`, que é o tempo entre pegar um garfo e o outro, e use `make` de novo. Em 60 execuções da ingênua com cada valor:

| `FORK_TIME` | Travou |
|---|---|
| 200 | 2 de 60 |
| 500 | 41 de 60 |
| 700 | 57 de 60 |

O valor original é 2000, para travar sempre. Com 200 o programa quase sempre termina, e o erro continua lá. É por isso que um deadlock é difícil de achar em um programa de verdade.

As quantidades mudam de um computador para outro.
