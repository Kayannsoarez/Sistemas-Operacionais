# Sistemas Operacionais

Programas e simuladores em C feitos para estudo da disciplina de Sistemas Operacionais.

Cada arquivo tem um só assunto e roda sozinho. Os números nas pastas e nos arquivos mostram a ordem de estudo. Existem dois tipos de programa:

* **Real:** usa o sistema operacional de verdade, com chamadas do Linux como `fork`, `pipe` e `mmap`.
* **Simulador:** imita uma decisão do sistema operacional e mostra o resultado.

## 1. Introdução

O sistema operacional fica entre os programas e o hardware. Ele divide a CPU, a memória e os dispositivos entre todos.

| Programa | Tipo | O que mostra |
|---|---|---|
| [Chamadas de sistema](01_Introducao/01_SystemCalls.c) | Real | Como um programa pede algo ao sistema, e o custo de cada pedido |
| [Informações do sistema](01_Introducao/02_SystemInfo.c) | Real | CPU, memória e processos, lidos em `/proc` |
| [Multiprogramação](01_Introducao/03_Multiprogramming.c) | Simulador | Por que a CPU fica menos tempo parada com vários processos |

## 2. Processos

### Processos e estados

| Programa | Tipo | O que mostra |
|---|---|---|
| [Fork](02_Processos/01_Fork.c) | Real | Um processo cria outro, e cada um tem a sua memória |
| [Exec e wait](02_Processos/02_ExecWait.c) | Real | Executar outro programa e saber como ele terminou |
| [Estados de um processo](02_Processos/03_ProcessStates.c) | Real | Bloqueado, em execução, parado e zumbi |

### Comunicação

| Programa | Tipo | O que mostra |
|---|---|---|
| [Pipe](02_Processos/04_Pipe.c) | Real | Troca de mensagens entre dois processos |
| [Memória compartilhada](02_Processos/05_SharedMemory.c) | Real | Dois processos que enxergam o mesmo vetor |

### Threads e sincronização

| Programa | Tipo | O que mostra |
|---|---|---|
| [Threads](02_Processos/06_Threads.c) | Real | Dividir uma conta entre várias threads |
| [Condição de corrida](02_Processos/07_RaceCondition.c) | Real | Um contador que dá errado, e a correção com mutex |
| [Peterson](02_Processos/08_Peterson.c) | Real | Proteger a região crítica só com variáveis |
| [Produtor e consumidor](02_Processos/09_ProducerConsumer.c) | Real | Sensores e controle sincronizados com semáforos |
| [Monitor](02_Processos/10_Monitor.c) | Real | O mesmo problema, com as travas escondidas nas funções |
| [Leitores e escritores](02_Processos/11_ReadersWriters.c) | Real | Vários podem ler juntos, mas só um escreve |

### Escalonamento

| Programa | Tipo | O que mostra |
|---|---|---|
| [Escalonamento](02_Processos/12_Scheduling.c) | Simulador | FCFS, SJF, Round Robin e prioridade com os mesmos processos |

## 3. Deadlocks

Em um deadlock, um grupo de processos espera para sempre, cada um por um recurso que está com outro do grupo.

| Programa | Tipo | O que mostra |
|---|---|---|
| [Deadlock](03_Deadlocks/01_Deadlock.c) | Real | Duas threads travam de verdade, e o programa percebe |
| [Prevenção](03_Deadlocks/02_Prevention.c) | Real | O mesmo caso sem travar, pegando os recursos sempre na mesma ordem |
| [Detecção e recuperação](03_Deadlocks/03_Detection.c) | Simulador | Encontra o ciclo de espera e encerra um processo para liberar os outros |
| [Algoritmo do banqueiro](03_Deadlocks/04_Banker.c) | Simulador | Só entrega um recurso se todos ainda conseguirem terminar |

## 4. Memória

O sistema decide onde cada processo fica na memória, e o que fazer quando não cabe tudo.

| Programa | Tipo | O que mostra |
|---|---|---|
| [Alocação](04_Memoria/01_Allocation.c) | Simulador | First fit, best fit e worst fit, e como a memória fica fragmentada |
| [Swapping](04_Memoria/02_Swapping.c) | Simulador | Processos indo para o disco e voltando, e quanto isso atrasa a CPU |
| [Paginação](04_Memoria/03_Paging.c) | Simulador | Endereço virtual virando físico, com a tabela de páginas e a TLB |
| [Substituição de páginas](04_Memoria/04_PageReplacement.c) | Simulador | FIFO, LRU, relógio e ótimo, com a anomalia de Belady |
| [Segmentação](04_Memoria/05_Segmentation.c) | Simulador | Base, limite, permissões e a falha de segmentação |

## 5. Entrada e Saída

Os dispositivos são muito mais lentos que a CPU. O sistema tenta não desperdiçar esse tempo.

| Programa | Tipo | O que mostra |
|---|---|---|
| [Espera ocupada e interrupção](05_Entrada_Saida/01_PollingInterrupt.c) | Real | Quanto de CPU se gasta esperando um sensor, com um sinal no lugar da interrupção |
| [Escalonamento de disco](05_Entrada_Saida/02_DiskScheduling.c) | Simulador | FCFS, SSTF, SCAN e C-SCAN, com a distância e a maior espera |

## 6. Sistemas de Arquivos

O sistema organiza os blocos do disco em arquivos e pastas, e controla quem pode acessar cada um.

| Programa | Tipo | O que mostra |
|---|---|---|
| [Diretório](06_Sistemas_Arquivos/01_Directory.c) | Real | Um `ls -l` simples, com o que fica guardado no i-node |
| [Alocação de blocos](06_Sistemas_Arquivos/02_BlockAllocation.c) | Simulador | Contígua, encadeada (FAT) e com i-node |
| [Controle de acesso](06_Sistemas_Arquivos/03_AccessControl.c) | Simulador | Permissões do Unix e lista de acesso (ACL) |

## 7. Labs

Programas maiores, que juntam os assuntos das outras pastas. Cada lab tem a sua pasta, com um README que explica como testar e o que a saída significa.

| Lab | Usa | O que faz |
|---|---|---|
| [1. Mini shell](07_Labs/Lab1_Shell) | Processos e pipes | Um terminal que executa programas, com `cd`, pipe, redirecionamento e `&` |
| [2. Jantar dos filósofos](07_Labs/Lab2_Philosophers) | Threads e deadlocks | Uma forma que trava e duas soluções, com as mesmas medidas |
| [3. malloc e free](07_Labs/Lab3_Malloc) | Memória | Um `malloc` próprio, comparado com o do sistema |
| [4. Mini sistema de arquivos](07_Labs/Lab4_FileSystem) | Arquivos | Arquivos e pastas, com i-nodes, dentro de um arquivo que faz o papel do disco |
| [5. Escalonador de um robô](07_Labs/Lab5_RobotScheduler) | Escalonamento | Simulador de tarefas com prazo, com inversão de prioridade |

## Como executar

É preciso ter o Linux com o `gcc` instalado. Entre na pasta, compile e execute:

```bash
cd 02_Processos
gcc 01_Fork.c -o fork -pthread -lm
./fork
```

O `-pthread` é para os programas com threads, e o `-lm` é para os que usam funções matemáticas. Nos outros eles não atrapalham.

Os labs têm vários arquivos, então usam o `make`, que lê o `Makefile` da pasta:

```bash
cd 07_Labs/Lab1_Shell
make
./shell
```

Nos programas com threads, a ordem das mensagens e os tempos podem mudar a cada execução. Quem decide a ordem é o sistema operacional.

## Autor

Kayann Soares
