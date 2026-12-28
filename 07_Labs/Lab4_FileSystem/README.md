# Lab 4 - Mini sistema de arquivos

Um arquivo comum, o `disco.img`, faz o papel de um disco de 512 KB. O programa guarda arquivos e pastas dentro dele, e o conteúdo continua lá depois de fechar.

| Arquivo | O que faz |
|---|---|
| `disk.c` | Lê e escreve blocos de 512 bytes |
| `fs.c` | Arquivos, pastas, i-nodes e o mapa de blocos livres |
| `main.c` | Os comandos digitados |

O disco é dividido assim:

| Blocos | O que guardam |
|---|---|
| 0 | Superbloco, que identifica o disco |
| 1 | Mapa de bits dos blocos ocupados |
| 2 a 17 | 128 i-nodes |
| 18 a 1023 | Conteúdo dos arquivos e das pastas |

## Como executar

```bash
make
./filesystem
```

Se o `disco.img` não existir, ele é criado. Para usar outro disco: `./filesystem outro.img`.

## Comandos

| Comando | O que faz |
|---|---|
| `ls [pasta]` | Mostra o que tem na pasta |
| `mkdir pasta` | Cria uma pasta |
| `write arquivo texto` | Cria o arquivo ou troca o conteúdo |
| `cat arquivo` | Mostra o conteúdo |
| `rm caminho` | Apaga um arquivo ou uma pasta vazia |
| `import real arquivo` | Copia do Linux para o disco |
| `export arquivo real` | Copia do disco para o Linux |
| `info` | Mostra o espaço livre |
| `format` | Apaga tudo, sem perguntar |
| `exit` | Sai |

Os caminhos começam na raiz do `disco.img`: `/robo` não é uma pasta do Linux.

## Como testar

```
disco> mkdir /robo
disco> write /robo/mapa.txt sala corredor cozinha
disco> ls /robo
arquivo     2       21  mapa.txt
disco> cat /robo/mapa.txt
sala corredor cozinha
disco> rm /robo
Error: a pasta não está vazia
disco> info
Livre: 1003 de 1006 blocos (501 KB)
I-nodes livres: 125 de 128
```

* **No `ls`:** tipo, número do i-node, tamanho em bytes e nome.
* **No `info`:** foram usados 3 blocos, um para o texto e um para a lista de cada pasta (a raiz e `/robo`). Também foram usados 3 i-nodes: a raiz, a pasta e o arquivo.

Agora digite `exit`, execute de novo e use `ls /robo`. O arquivo continua lá.

Para ver o bloco indireto, importe um arquivo com mais de 6 KB e compare o `info` antes e depois. Com mais de 12 blocos, um a mais é usado para guardar a lista.

## Limites

| O que | Máximo |
|---|---|
| Tamanho de um arquivo | 70 KB (12 blocos diretos e 128 indiretos) |
| Arquivos e pastas | 127, mais a raiz |
| Nome | 27 bytes, sem espaço. Uma letra com acento ocupa 2 |
