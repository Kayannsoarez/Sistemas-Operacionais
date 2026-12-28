/* Produtor e consumidor com monitor
   O monitor junta os dados e as funções que mexem neles, e só uma thread fica
   dentro por vez. Quem usa só chama put e take, sem ver nenhuma trava.
   Assim é mais dificil errar a ordem, como pode acontecer com semaforos.

   A linguagem C não tem monitor pronto. Ele é montado com um mutex e variaveis de
   condição. O pthread_cond_wait solta o mutex, dorme, e pega o mutex de novo quando
   é acordado.

   A espera fica em um while, e não em um if, porque outra thread pode ter entrado
   antes e mudado a fila.
*/
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#define SLOTS 3
#define SENSORS 2
#define READINGS 5

struct Monitor {
  int queue[SLOTS];
  int head;
  int count;
  pthread_mutex_t mutex;
  pthread_cond_t has_slot;
  pthread_cond_t has_reading;
};

struct Monitor monitor = {
  {0},0,0,PTHREAD_MUTEX_INITIALIZER,PTHREAD_COND_INITIALIZER,PTHREAD_COND_INITIALIZER
};

void put(struct Monitor *m, int value){

  pthread_mutex_lock(&m->mutex);
  while(m->count==SLOTS){
    pthread_cond_wait(&m->has_slot,&m->mutex);
  }

  m->queue[(m->head+m->count)%SLOTS] = value;
  m->count++;
  printf("Colocou %d (na fila: %d)\n",value,m->count);

  pthread_cond_signal(&m->has_reading);
  pthread_mutex_unlock(&m->mutex);
}

int take(struct Monitor *m){
  int value;

  pthread_mutex_lock(&m->mutex);
  while(m->count==0){
    pthread_cond_wait(&m->has_reading,&m->mutex);
  }

  value = m->queue[m->head];
  m->head = (m->head+1)%SLOTS;
  m->count--;
  printf("          Retirou %d (na fila: %d)\n",value,m->count);

  pthread_cond_signal(&m->has_slot);
  pthread_mutex_unlock(&m->mutex);

  return value;
}

void *sensor(void *argument){
  int number = *(int *)argument;

  for(int i=1;i<=READINGS;i++){
    put(&monitor,number*100+i);
  }

  return NULL;
}

void *controller(void *argument){
  long *sum = argument;

  for(int i=1;i<=SENSORS*READINGS;i++){
    *sum = *sum+take(&monitor);

    // O controle é mais lento, para a fila encher
    usleep(10000);
  }

  return NULL;
}

int main() {
  pthread_t sensors[SENSORS], consumer;
  int numbers[SENSORS];
  long sum = 0, expected = 0;

  if(pthread_create(&consumer,NULL,controller,&sum)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }
  for(int i=0;i<SENSORS;i++){
    numbers[i] = i+1;
    if(pthread_create(&sensors[i],NULL,sensor,&numbers[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }

  for(int i=0;i<SENSORS;i++){
    pthread_join(sensors[i],NULL);
  }
  pthread_join(consumer,NULL);

  for(int s=1;s<=SENSORS;s++){
    for(int i=1;i<=READINGS;i++){
      expected = expected+s*100+i;
    }
  }
  printf("\nSoma das leituras: %ld, esperado: %ld\n",sum,expected);

  return 0;
}
