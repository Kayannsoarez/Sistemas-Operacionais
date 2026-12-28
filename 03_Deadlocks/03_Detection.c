/* Detecção e recuperação de deadlock
   Em vez de prevenir, o sistema deixa acontecer e procura o problema de tempos em
   tempos. Cada recurso tem um dono, e cada processo espera no maximo um recurso.

   Detecção: começa em um processo e vai seguindo quem ele espera. Se voltar em um
   processo que já passou, existe um ciclo, e esses processos estão em deadlock.
   Quem só espera por alguém do ciclo também está parado, mas não faz parte dele.

   Recuperação: encerra um processo do ciclo e entrega os recursos dele para quem
   está esperando. O escolhido é o que trabalhou menos, para perder pouco.

   Isso vale quando existe uma unidade de cada recurso. Com várias unidades iguais,
   um ciclo nem sempre é um deadlock.
*/
#include <stdio.h>

#define MAX 10
#define NONE -1

struct Process {
  char name;
  // Recurso que ele espera, ou NONE
  int waits_for;
  // Tempo de CPU que já usou, em ms
  int cpu_time;
  int active;
};

struct System {
  struct Process p[MAX];
  int n;
  // Processo dono de cada recurso, ou NONE se estiver livre
  int owner[MAX];
  int resources;
};

// Retorna o processo que current está esperando, ou NONE
int next_process(struct System *s, int current){

  if(s->p[current].waits_for==NONE){
    return NONE;
  }
  return s->owner[s->p[current].waits_for];
}

// Guarda os processos do ciclo e retorna quantos são. Sem deadlock, retorna 0
int find_cycle(struct System *s, int cycle[]){
  int visited[MAX], current, count;

  for(int start=0;start<s->n;start++){
    if(!s->p[start].active){
      continue;
    }

    for(int i=0;i<s->n;i++){
      visited[i] = 0;
    }

    // Segue o caminho até acabar ou repetir um processo
    current = start;
    while(current!=NONE && !visited[current]){
      visited[current] = 1;
      current = next_process(s,current);
    }

    // O processo repetido está no ciclo, então dá uma volta a partir dele
    if(current!=NONE){
      count = 0;
      do{
        cycle[count] = current;
        count++;
        current = next_process(s,current);
      }while(current!=cycle[0]);
      return count;
    }
  }

  return 0;
}

// Encerra o processo e entrega cada recurso dele para o primeiro que espera
void release(struct System *s, int process){

  s->p[process].active = 0;
  s->p[process].waits_for = NONE;

  for(int r=0;r<s->resources;r++){
    if(s->owner[r]!=process){
      continue;
    }

    s->owner[r] = NONE;
    for(int i=0;i<s->n;i++){
      if(s->p[i].active && s->p[i].waits_for==r){
        s->owner[r] = i;
        s->p[i].waits_for = NONE;
        printf("  R%d passa para %c\n",r+1,s->p[i].name);
        break;
      }
    }
  }
}

int choose_victim(struct System *s, int cycle[], int count){
  int victim = cycle[0];

  for(int i=1;i<count;i++){
    if(s->p[cycle[i]].cpu_time<s->p[victim].cpu_time){
      victim = cycle[i];
    }
  }

  return victim;
}

// Encerra processos até não ter mais deadlock. Retorna quantos foram encerrados
int recover(struct System *s){
  int cycle[MAX], count, victim, killed = 0;

  count = find_cycle(s,cycle);
  while(count>0){
    printf("\nDeadlock: ");
    for(int i=0;i<count;i++){
      printf("%c -> ",s->p[cycle[i]].name);
    }
    printf("%c\n",s->p[cycle[0]].name);

    victim = choose_victim(s,cycle,count);
    printf("Encerrando %c, que só usou %d ms de CPU\n",s->p[victim].name,s->p[victim].cpu_time);
    release(s,victim);
    killed++;

    count = find_cycle(s,cycle);
  }

  return killed;
}

// Quem não espera nada termina e libera os recursos. Retorna quantos terminaram
int finish_all(struct System *s){
  int count = 0, changed = 1;

  while(changed){
    changed = 0;
    for(int i=0;i<s->n;i++){
      if(s->p[i].active && s->p[i].waits_for==NONE){
        printf("%c terminou\n",s->p[i].name);
        release(s,i);
        count++;
        changed = 1;
      }
    }
  }

  return count;
}

int main() {
  // nome, recurso que espera (o 0 é R1), trabalho em ms e ativo
  struct System s = {
    {
      {'A',1,50,1},
      {'B',2,20,1},
      {'C',0,90,1},
      {'D',0,10,1},
      {'E',NONE,30,1}
    },
    5,
    {0,1,2,3,4},
    5
  };
  int killed, finished;

  printf("Processo   Segura   Espera   CPU (ms)\n");
  for(int i=0;i<s.n;i++){
    printf("%-10c R%-7d ",s.p[i].name,i+1);
    if(s.p[i].waits_for==NONE){
      printf("%-8s ","-");
    }else{
      printf("R%-7d ",s.p[i].waits_for+1);
    }
    printf("%d\n",s.p[i].cpu_time);
  }

  killed = recover(&s);

  printf("\nSem deadlock, os outros continuam\n");
  finished = finish_all(&s);
  printf("\nTerminaram: %d, encerrados: %d\n",finished,killed);

  return 0;
}
