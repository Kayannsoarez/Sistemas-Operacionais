# Lab 1 - Mini shell

Um terminal simples. Ele repete quatro passos: lê uma linha, separa em partes, cria um processo para cada comando e espera terminar.

| Arquivo | O que faz |
|---|---|
| `main.c` | Lê as linhas e mostra o prompt |
| `parser.c` | Separa a linha em comandos, argumentos e arquivos |
| `executor.c` | Cria os processos e liga um no outro |

## Como executar

```bash
make
./shell
```

O prompt mostra a pasta atual, seguida de `$`. Para sair, digite `exit`.

## Como testar

| Digite | O que deve acontecer |
|---|---|
| `echo motor ligado` | Mostra `motor ligado` |
| `echo "a   b"` | As aspas mantêm os espaços |
| `echo sensor > a.txt` | Não mostra nada, porque o texto vai para o arquivo |
| `echo motor >> a.txt` | Escreve no fim do mesmo arquivo |
| `sort < a.txt` | Mostra `motor` e depois `sensor` |
| `ls /etc \| sort \| wc -l` | Três processos ligados. Mostra quantos itens tem em `/etc` |
| `cd /usr` e depois `pwd` | O prompt muda, e o `pwd` mostra `/usr` |
| `sleep 20` e depois Ctrl+C | Encerra o `sleep`, mas o shell continua |

Para testar o `&`, digite `sleep 3 &`. O shell não espera e mostra o número do processo:

```
[77] em segundo plano
```

Depois de 3 segundos, aperte Enter. Ele só avisa quando vai mostrar o prompt de novo:

```
[77] terminou
```

## Mensagens de erro

| Mensagem | Exemplo |
|---|---|
| `comando não encontrado` | `programa_errado` |
| `Falta um comando antes do \|` | `\| ls` |
| `Falta o nome do arquivo` | `ls >` |
| `Faltou fechar as aspas` | `echo "abc` |
| `O & só pode ficar no fim da linha` | `ls & pwd` |

O shell não tem variáveis (`$HOME`), `*` nos nomes de arquivos nem `2>`.
