/* Swapping
   Quando os processos não cabem todos na memória, o sistema guarda alguns inteiros
   no disco e traz de volta quando chega a vez deles.

   Aqui a CPU passa por todos em ordem, com um tempo fixo para cada um. Se o proximo
   não está na memória, saem outros até ele caber. O primeiro a sair é o que acabou de
   usar a CPU, porque é o que mais vai demorar para usar de novo. Tirar o que está
   parado há mais tempo seria pior aqui: em ordem, ele é um dos proximos.

   O disco é muito mais lento que a memória. Se faltar muito espaço, o computador
   passa mais tempo trocando do que trabalhando. A memória virtual melhora isso,
   porque troca só algumas paginas, e não o processo inteiro.

   Para simplificar, só conta o espaço total livre, sem a fragmentação. A CPU também
   fica parada durante a troca.
*/
#include <stdio.h>

#define PROCESSES 5
#define ROUNDS 4

// Tempo de CPU de cada vez, em ms, e tempo para mover 1 MB no disco
#define QUANTUM 100
#define MS_PER_MB 2

struct Process {
  char name;
  int size;
  int in_memory;
  // Em qual rodada usou a CPU pela ultima vez
  int last_use;
};

struct Result {
  int swap_ins;
  int swap_outs;
  int disk_time;
};

// Processo na memória que usou a CPU por ultimo, ou -1
int choose_victim(struct Process p[], int n){
  int victim = -1;

  for(int i=0;i<n;i++){
    if(p[i].in_memory && (victim==-1 || p[i].last_use>p[victim].last_use)){
      victim = i;
    }
  }

  return victim;
}

// Cada processo precisa caber sozinho na memória
struct Result simulate(struct Process p[], int n, int memory, int rounds, int verbose){
  struct Result r = {0,0,0};
  int available = memory, turn = 0, victim;

  for(int i=0;i<n;i++){
    p[i].in_memory = 0;
    p[i].last_use = 0;
  }

  for(int v=0;v<rounds;v++){
    for(int i=0;i<n;i++){
      turn++;

      if(verbose){
        printf("%2d. %c:",turn,p[i].name);
      }

      if(!p[i].in_memory){
        while(available<p[i].size){
          victim = choose_victim(p,n);
          p[victim].in_memory = 0;
          available = available+p[victim].size;
          r.swap_outs++;
          r.disk_time = r.disk_time+p[victim].size*MS_PER_MB;
          if(verbose){
            printf(" sai %c,",p[victim].name);
          }
        }

        p[i].in_memory = 1;
        available = available-p[i].size;
        r.swap_ins++;
        r.disk_time = r.disk_time+p[i].size*MS_PER_MB;
        if(verbose){
          printf(" entra %c",p[i].name);
        }
      }else if(verbose){
        printf(" já estava");
      }

      p[i].last_use = turn;
      if(verbose){
        printf(" (livre: %d MB)\n",available);
      }
    }
  }

  return r;
}

int main() {
  struct Process p[PROCESSES] = {
    {'A',40,0,0},{'B',30,0,0},{'C',50,0,0},{'D',20,0,0},{'E',60,0,0}
  };
  struct Result r;
  int cpu;

  printf("Processos:");
  for(int i=0;i<PROCESSES;i++){
    printf(" %c = %d MB",p[i].name,p[i].size);
  }
  printf("\n\nDuas voltas com 120 MB de memória\n");
  simulate(p,PROCESSES,120,2,1);

  printf("\n%d voltas com memórias diferentes\n",ROUNDS);
  printf("Memória (MB)   Entradas   Saídas   Disco (ms)   CPU (ms)   Uso da CPU\n");
  for(int memory=80;memory<=200;memory=memory+40){
    r = simulate(p,PROCESSES,memory,ROUNDS,0);
    cpu = PROCESSES*ROUNDS*QUANTUM;
    printf("%12d %10d %8d %12d %10d %11.0f%%\n",memory,r.swap_ins,r.swap_outs,r.disk_time,cpu,
           100.0*cpu/(cpu+r.disk_time));
  }

  return 0;
}
