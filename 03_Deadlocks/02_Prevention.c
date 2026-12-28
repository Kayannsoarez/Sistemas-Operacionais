/* Prevenção de deadlock
   Prevenir é garantir que uma das quatro condições nunca aconteça. A mais facil de
   evitar é a espera circular: numera os recursos, e todos pegam sempre do menor
   numero para o maior.

   Por que funciona: suponha que existe um circulo de tarefas esperando. Cada uma
   espera um recurso de numero maior que os que ela segura. Dando a volta no
   circulo, o numero teria que ser maior que ele mesmo, o que é impossivel.

   São as mesmas tarefas do 01_Deadlock. Cada uma continua pedindo na sua ordem, mas
   a função lock_both troca a ordem quando precisa.
*/
#include <pthread.h>
#include <stdio.h>

#define SENSOR 0
#define MOTOR 1
#define ROUNDS 100000

pthread_mutex_t resources[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

// Só é alterado com os dois recursos na mão
long uses = 0;

struct Task {
  char *name;
  int first;
  int second;
};

// Pega sempre o recurso de menor numero primeiro. Os dois precisam ser diferentes
void lock_both(int a, int b){
  int temp;

  if(a>b){
    temp = a;
    a = b;
    b = temp;
  }
  pthread_mutex_lock(&resources[a]);
  pthread_mutex_lock(&resources[b]);
}

// A ordem de soltar não importa, porque soltar nunca faz esperar
void unlock_both(int a, int b){
  pthread_mutex_unlock(&resources[a]);
  pthread_mutex_unlock(&resources[b]);
}

void *run_task(void *argument){
  struct Task *task = argument;

  for(int i=0;i<ROUNDS;i++){
    lock_both(task->first,task->second);
    uses++;
    unlock_both(task->first,task->second);
  }
  printf("%s terminou\n",task->name);

  return NULL;
}

int main() {
  pthread_t threads[2];
  struct Task tasks[2] = {
    {"Navegação",SENSOR,MOTOR},
    {"Braço",MOTOR,SENSOR}
  };

  printf("Cada tarefa usa o sensor e o motor %d vezes\n",ROUNDS);

  for(int i=0;i<2;i++){
    if(pthread_create(&threads[i],NULL,run_task,&tasks[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }
  for(int i=0;i<2;i++){
    pthread_join(threads[i],NULL);
  }

  printf("Usos: %ld de %d, sem deadlock\n",uses,2*ROUNDS);

  return 0;
}
