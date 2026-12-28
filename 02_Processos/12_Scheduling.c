/* Escalonamento de processos
   Quando vários processos estão prontos, o escalonador escolhe quem usa a CPU.
   - FCFS: quem chegou primeiro, até terminar.
   - SJF: o mais curto, até terminar. Tem a menor espera média quando todos chegam
     juntos, mas é preciso saber a duração antes.
   - Round Robin: cada um usa a CPU por um tempo fixo (quantum) e volta para o fim
     da fila. Todos começam a ser atendidos cedo.
   - Prioridade: o de menor numero, e ele toma a CPU de quem estiver usando.

   Medidas de cada processo:
   - retorno: da chegada até terminar
   - espera: tempo parado na fila, que é retorno - duração
   - resposta: da chegada até usar a CPU pela primeira vez

   O custo de trocar de processo não entra na conta. Na pratica, um quantum muito
   pequeno gasta tempo demais só trocando.
*/
#include <stdio.h>

#define MAX 10
#define MAX_TIME 1000
#define QUANTUM 2

enum Policy {FCFS, SJF, ROUND_ROBIN, PRIORITY};

struct Process {
  char name;
  int arrival;
  int duration;
  int priority;
  int remaining;
  int start;
  int end;
};

// Posição na fila de quem deve usar a CPU. Se empatar, fica o que está na frente
int choose(struct Process p[], int queue[], int count, enum Policy policy){
  int best = 0;

  for(int i=1;i<count;i++){
    if(policy==SJF && p[queue[i]].duration<p[queue[best]].duration){
      best = i;
    }
    if(policy==PRIORITY && p[queue[i]].priority<p[queue[best]].priority){
      best = i;
    }
  }

  return best;
}

/* Simula de 1 em 1 ms. timeline recebe quem usou a CPU em cada ms, com '-' se ficou
   parada. Retorna o tempo total, que precisa ser menor que MAX_TIME
*/
int simulate(struct Process p[], int n, enum Policy policy, char timeline[]){
  int queue[MAX], count = 0, current = -1, used = 0, finished = 0, now = 0, pos;

  for(int i=0;i<n;i++){
    p[i].remaining = p[i].duration;
    p[i].start = -1;
  }

  while(finished<n){

    // Quem chega agora entra no fim da fila
    for(int i=0;i<n;i++){
      if(p[i].arrival==now){
        queue[count] = i;
        count++;
      }
    }

    // Vê se o processo atual precisa largar a CPU
    if(current!=-1 && count>0){
      pos = choose(p,queue,count,policy);
      if((policy==ROUND_ROBIN && used==QUANTUM) ||
         (policy==PRIORITY && p[queue[pos]].priority<p[current].priority)){
        queue[count] = current;
        count++;
        current = -1;
      }
    }

    // CPU livre: tira o proximo da fila
    if(current==-1 && count>0){
      pos = choose(p,queue,count,policy);
      current = queue[pos];
      for(int i=pos;i<count-1;i++){
        queue[i] = queue[i+1];
      }
      count--;
      used = 0;
      if(p[current].start==-1){
        p[current].start = now;
      }
    }

    // Passa 1 ms
    if(current==-1){
      timeline[now] = '-';
      now++;
    }else{
      timeline[now] = p[current].name;
      now++;
      p[current].remaining--;

      // Sem ninguém na fila, o quantum recomeça
      used++;
      if(used>QUANTUM){
        used = 1;
      }

      if(p[current].remaining==0){
        p[current].end = now;
        current = -1;
        finished++;
      }
    }
  }
  timeline[now] = '\0';

  return now;
}

void print_result(char *name, struct Process p[], int n, enum Policy policy){
  char timeline[MAX_TIME];
  double turnaround = 0, waiting = 0, response = 0;

  simulate(p,n,policy,timeline);
  for(int i=0;i<n;i++){
    turnaround = turnaround+p[i].end-p[i].arrival;
    waiting = waiting+p[i].end-p[i].arrival-p[i].duration;
    response = response+p[i].start-p[i].arrival;
  }

  printf("%-12s %-22s %7.1f %8.1f %10.1f\n",name,timeline,turnaround/n,waiting/n,response/n);
}

int main() {
  // nome, chegada, duração e prioridade. O resto é preenchido na simulação
  struct Process p[4] = {
    {'A',0,8,3,0,0,0},
    {'B',1,4,1,0,0,0},
    {'C',2,2,4,0,0,0},
    {'D',3,6,2,0,0,0}
  };

  printf("Processo   Chegada   Duração   Prioridade\n");
  for(int i=0;i<4;i++){
    printf("%-8c %9d %9d %12d\n",p[i].name,p[i].arrival,p[i].duration,p[i].priority);
  }

  printf("\nCada letra é 1 ms de CPU. As medidas são as médias em ms\n\n");
  printf("%-12s %-22s %7s %8s %10s\n","Politica","Linha do tempo","Retorno","Espera","Resposta");
  print_result("FCFS",p,4,FCFS);
  print_result("SJF",p,4,SJF);
  print_result("Round Robin",p,4,ROUND_ROBIN);
  print_result("Prioridade",p,4,PRIORITY);

  return 0;
}
