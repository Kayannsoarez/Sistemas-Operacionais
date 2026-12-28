/* Produtor e consumidor com semaforos
   Dois sensores colocam leituras em uma fila de 3 lugares, e o controle retira.
   O sensor precisa esperar se a fila estiver cheia, e o controle se estiver vazia.

   Um semaforo é um contador. O sem_wait diminui 1, e dorme se já estiver em 0. O
   sem_post aumenta 1 e acorda quem estiver dormindo.
   - empty_slots: quantos lugares livres tem, começa em 3.
   - full_slots: quantas leituras tem na fila, começa em 0.
   - mutex: começa em 1, e só deixa uma thread mexer na fila por vez.

   A ordem importa: se o sensor pegasse o mutex antes de esperar por um lugar
   vazio, dormiria segurando a fila, e o controle nunca conseguiria esvaziar.
*/
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define SLOTS 3
#define SENSORS 2
#define READINGS 5

struct Reading {
  int sensor;
  int value;
};

struct Reading queue[SLOTS];
int head = 0, count = 0;

sem_t empty_slots, full_slots, mutex;

void *sensor(void *argument){
  int number = *(int *)argument;
  struct Reading reading;

  for(int i=1;i<=READINGS;i++){
    reading.sensor = number;
    reading.value = number*100+i;

    sem_wait(&empty_slots);
    sem_wait(&mutex);
    queue[(head+count)%SLOTS] = reading;
    count++;
    printf("Sensor %d colocou %d (na fila: %d)\n",number,reading.value,count);
    sem_post(&mutex);
    sem_post(&full_slots);
  }

  return NULL;
}

void *controller(void *argument){
  struct Reading reading;

  (void)argument;
  for(int i=1;i<=SENSORS*READINGS;i++){
    sem_wait(&full_slots);
    sem_wait(&mutex);
    reading = queue[head];
    head = (head+1)%SLOTS;
    count--;
    printf("          Controle retirou %d do sensor %d (na fila: %d)\n",reading.value,reading.sensor,count);
    sem_post(&mutex);
    sem_post(&empty_slots);

    // O controle é mais lento, para a fila encher
    usleep(10000);
  }

  return NULL;
}

int main() {
  pthread_t sensors[SENSORS], consumer;
  int numbers[SENSORS];

  sem_init(&empty_slots,0,SLOTS);
  sem_init(&full_slots,0,0);
  sem_init(&mutex,0,1);

  if(pthread_create(&consumer,NULL,controller,NULL)!=0){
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

  printf("\nLeituras que sobraram na fila: %d\n",count);

  sem_destroy(&empty_slots);
  sem_destroy(&full_slots);
  sem_destroy(&mutex);

  return 0;
}
