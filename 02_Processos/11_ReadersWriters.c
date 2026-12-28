/* Leitores e escritores
   Um robô atualiza a sua posição, e várias threads leem. Ler ao mesmo tempo não
   tem problema, porque ninguém muda nada. Mas quem escreve precisa estar sozinho,
   senão alguém pode ler o x novo com o y antigo.

   - O primeiro leitor que chega fecha a posição para o escritor.
   - Os outros leitores entram direto.
   - O ultimo que sai abre de novo.

   O ponto fraco é que os leitores têm preferencia: se sempre tiver alguém lendo, o
   escritor nunca entra (inanição).
*/
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define READERS 4
#define READS 20
#define WRITES 10

// O robô anda na diagonal, então x e y precisam ser sempre iguais
int x = 0, y = 0;

int reading = 0, max_reading = 0, wrong_reads = 0;

// mutex protege as contagens, e position protege x e y
sem_t mutex, position;

void *reader(void *argument){
  int copy_x, copy_y;

  (void)argument;
  for(int i=0;i<READS;i++){

    sem_wait(&mutex);
    reading++;
    if(reading==1){
      sem_wait(&position);
    }
    if(reading>max_reading){
      max_reading = reading;
    }
    sem_post(&mutex);

    // Vários leitores podem estar aqui ao mesmo tempo
    copy_x = x;
    usleep(1000);
    copy_y = y;

    sem_wait(&mutex);
    if(copy_x!=copy_y){
      wrong_reads++;
    }
    reading--;
    if(reading==0){
      sem_post(&position);
    }
    sem_post(&mutex);

    usleep(3000);
  }

  return NULL;
}

void *writer(void *argument){

  (void)argument;
  for(int i=1;i<=WRITES;i++){
    sem_wait(&position);
    x = i;
    usleep(1000);
    y = i;
    sem_post(&position);

    usleep(2000);
  }

  return NULL;
}

int main() {
  pthread_t readers[READERS], robot;

  sem_init(&mutex,0,1);
  sem_init(&position,0,1);

  if(pthread_create(&robot,NULL,writer,NULL)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }
  for(int i=0;i<READERS;i++){
    if(pthread_create(&readers[i],NULL,reader,NULL)!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }

  for(int i=0;i<READERS;i++){
    pthread_join(readers[i],NULL);
  }
  pthread_join(robot,NULL);

  printf("Leituras feitas: %d\n",READERS*READS);
  printf("Maximo de leitores ao mesmo tempo: %d\n",max_reading);
  printf("Leituras com x diferente de y: %d\n",wrong_reads);
  printf("Posição final: (%d,%d)\n",x,y);

  sem_destroy(&mutex);
  sem_destroy(&position);

  return 0;
}
