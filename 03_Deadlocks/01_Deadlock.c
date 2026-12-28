/* Deadlock
   Duas tarefas de um robô precisam do sensor e do motor. A navegação pega o sensor
   e depois o motor. O braço pega o motor e depois o sensor. Se cada uma pegar o
   primeiro, as duas ficam esperando para sempre.

   Um deadlock precisa de quatro condições ao mesmo tempo:
   - Exclusão mutua: só uma tarefa usa o recurso por vez.
   - Posse e espera: a tarefa segura um recurso enquanto espera outro.
   - Não preempção: ninguem tira o recurso de uma tarefa.
   - Espera circular: a primeira espera a segunda, que espera a primeira.

   As threads travam de verdade. O programa principal percebe porque só espera 2
   segundos por elas. É uma suspeita: uma tarefa lenta também demoraria.
*/
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define TIMEOUT 2

pthread_mutex_t sensor = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t motor = PTHREAD_MUTEX_INITIALIZER;

// Conta quantas tarefas terminaram
sem_t finished;

void *navigation(void *argument){

  (void)argument;
  pthread_mutex_lock(&sensor);
  printf("Navegação pegou o sensor\n");

  // Dá tempo da outra tarefa pegar o primeiro recurso dela
  usleep(100000);

  printf("Navegação espera o motor\n");
  pthread_mutex_lock(&motor);
  printf("Navegação pegou o motor\n");

  pthread_mutex_unlock(&motor);
  pthread_mutex_unlock(&sensor);
  sem_post(&finished);

  return NULL;
}

void *arm(void *argument){

  (void)argument;
  pthread_mutex_lock(&motor);
  printf("Braço pegou o motor\n");

  usleep(100000);

  printf("Braço espera o sensor\n");
  pthread_mutex_lock(&sensor);
  printf("Braço pegou o sensor\n");

  pthread_mutex_unlock(&sensor);
  pthread_mutex_unlock(&motor);
  sem_post(&finished);

  return NULL;
}

int main() {
  pthread_t a, b;
  struct timespec deadline;

  sem_init(&finished,0,0);

  if(pthread_create(&a,NULL,navigation,NULL)!=0 || pthread_create(&b,NULL,arm,NULL)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }

  // O sem_timedwait desiste quando chega no horario limite
  clock_gettime(CLOCK_REALTIME,&deadline);
  deadline.tv_sec = deadline.tv_sec+TIMEOUT;

  for(int i=0;i<2;i++){
    if(sem_timedwait(&finished,&deadline)==-1){
      if(errno==ETIMEDOUT){
        printf("\n%d segundos sem terminar: provavel deadlock\n",TIMEOUT);
        printf("Sair do programa encerra as duas threads\n");
        return 0;
      }
      perror("sem_timedwait");
      return 1;
    }
  }

  pthread_join(a,NULL);
  pthread_join(b,NULL);
  printf("\nAs duas tarefas terminaram\n");

  return 0;
}
