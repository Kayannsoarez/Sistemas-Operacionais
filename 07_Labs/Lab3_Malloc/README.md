# Lab 3 - malloc e free

Um `malloc` próprio. Ele pede 1 MB ao sistema de uma vez e divide entre quem precisar. Antes de cada pedaço fica um cabeçalho de 32 bytes, com o tamanho e se está livre.

| Arquivo | O que faz |
|---|---|
| `allocator.c` | `my_malloc`, `my_free` e `my_realloc` |
| `main.c` | O exemplo, o teste e a comparação de tempo |

## Como executar

```bash
make
./malloc
```

Não pede nada.

## O que significa a saída

**1. Passo a passo.** Cada `[ ]` é um pedaço da memória, com o tamanho em bytes:

```
malloc de 100, 200 e 300 (o tamanho vira multiplo de 16)
  [usado 112] [usado 208] [usado 304] [livre 1047824]
free no de 200
  [usado 112] [livre 208] [usado 304] [livre 1047824]
malloc de 50 usa o começo do espaço livre
  [usado 112] [usado 64] [livre 112] [usado 304] [livre 1047824]
```

No último passo, o espaço de 208 virou um de 64 e outro de 112. Faltam 32 na soma, que são o cabeçalho do pedaço novo.

O programa também dá `free` duas vezes no mesmo ponteiro, de propósito. A resposta certa é `Error: Este ponteiro não está em uso`.

**2. Teste com operações sorteadas:**

```
200000 operações sorteadas: 0 bytes errados
Blocos em uso no fim: 0
Vezes que pediu memória ao sistema: 1
```

| Linha | O que precisa dar |
|---|---|
| Bytes errados | 0. Outro valor quer dizer que um pedaço invadiu o outro |
| Blocos em uso no fim | 0. Outro valor quer dizer que algum `free` falhou |
| Vezes que pediu memória | Perto de 1, porque a memória liberada é usada de novo |

**3. Tempo.** O `malloc` do sistema é mais rápido, porque separa os pedaços livres por tamanho. Este procura um por um em uma lista:

```
my_malloc: 48.9 ms
malloc:    10.9 ms
```

Os tempos mudam de um computador para outro.
