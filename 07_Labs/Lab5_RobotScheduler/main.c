/* Lab 5 - Escalonador de um robô
   Em um sistema de tempo real não basta o resultado estar certo, ele precisa sair antes do
   prazo. As tarefas do robô se repetem, e cada repetição precisa terminar antes da proxima.

   Parte 1 - Qual tarefa executar:
   - Rate Monotonic: prioridade fixa, e a que se repete mais rapido ganha. É simples, mas só
     garante todos os prazos até certo uso da CPU (78% com 3 tarefas).
   - EDF: a que está com o prazo mais perto. Garante até 100% de uso.
   Isso vale quando as tarefas não dividem nenhum recurso.

   Parte 2 - Inversão de prioridade:
   A comunicação pega o barramento, e o controle fica esperando por ele. Se o motor, que nem
   usa o barramento, passar na frente da comunicação, o controle espera o motor também, mesmo
   sendo mais importante. Isso aconteceu com o robô Pathfinder, em Marte, em 1997.
   A solução é a herança: quem segura o barramento fica com a prioridade de quem espera.
*/
#include <stdio.h>

#include "scheduler.h"

void print_tasks(struct Task tasks[], int n){

  printf("Tarefa          Começa   Repete   Duração   Barramento\n");
  for(int i=0;i<n;i++){
    printf("%c %-13s %6d %8d %9d   ",tasks[i].letter,tasks[i].name,tasks[i].start,tasks[i].period,tasks[i].duration);
    if(tasks[i].lock_begin==NO_LOCK){
      printf("não usa\n");
    }else{
      printf("%d ms\n",tasks[i].lock_end-tasks[i].lock_begin);
    }
  }
}

// shown é quantos ms aparecem na tela
void run(char *name, struct Task tasks[], int n, enum Policy policy, int inheritance, int duration, int shown){
  char timeline[MAX_TIME];

  simulate(tasks,n,policy,inheritance,duration,timeline);

  printf("\n%s\n%.*s\n",name,shown,timeline);
  for(int i=0;i<n;i++){
    printf("  %c: %3d completas, %2d atrasadas, pior resposta de %d ms para um prazo de %d\n",
           tasks[i].letter,tasks[i].completed,tasks[i].missed,tasks[i].worst_response,tasks[i].period);
  }
}

int main() {
  struct Task periodic[3] = {
    {.name="sensor",.letter='S',.period=10,.duration=3,.lock_begin=NO_LOCK},
    {.name="motor",.letter='M',.period=15,.duration=6,.lock_begin=NO_LOCK},
    {.name="comunicacao",.letter='C',.period=35,.duration=10,.lock_begin=NO_LOCK}
  };
  struct Task inversion[3] = {
    {.name="controle",.letter='R',.start=3,.period=20,.duration=4,.lock_begin=1,.lock_end=3},
    {.name="motor",.letter='M',.start=5,.period=40,.duration=14,.lock_begin=NO_LOCK},
    {.name="comunicacao",.letter='C',.start=0,.period=80,.duration=8,.lock_begin=1,.lock_end=6}
  };

  printf("Parte 1: Rate Monotonic e EDF. Cada letra é 1 ms de CPU\n\n");
  print_tasks(periodic,3);
  printf("Uso da CPU: %.1f%%\n",100*total_usage(periodic,3));

  // Depois de 210 ms tudo se repete igual (minimo multiplo comum de 10, 15 e 35)
  run("Rate Monotonic, 70 dos 210 ms",periodic,3,RATE_MONOTONIC,0,210,70);
  run("EDF, 70 dos 210 ms",periodic,3,EARLIEST_DEADLINE,0,210,70);

  printf("\nParte 2: Inversão de prioridade. Minuscula é quando está com o barramento\n\n");
  print_tasks(inversion,3);
  run("Sem herança",inversion,3,RATE_MONOTONIC,0,80,80);
  run("Com herança",inversion,3,RATE_MONOTONIC,1,80,80);

  return 0;
}
