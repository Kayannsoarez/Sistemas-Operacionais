/* Produtor e consumidor com semaforos
   Dois sensores colocam leituras em uma fila de 3 lugares, e o controle retira.
   O sensor precisa esperar se a fila estiver cheia, e o controle se estiver vazia.

   Um semaforo é um contador. O sem_wait diminui 1, e dorme se já estiver em 0. O
   sem_post aumenta 1 e acorda quem estiver dormindo.
   - vazios: quantos lugares livres tem, começa em 3.
   - cheios: quantas leituras tem na fila, começa em 0.
   - mutex: começa em 1, e só deixa uma thread mexer na fila por vez.

   A ordem importa: se o sensor pegasse o mutex antes de esperar por um lugar
   vazio, dormiria segurando a fila, e o controle nunca conseguiria esvaziar.
*/
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <unistd.h>

#define LUGARES 3
#define SENSORES 2
#define LEITURAS 5

struct Leitura {
  int sensor;
  int valor;
};

struct Leitura fila[LUGARES];
int inicio = 0, qtd = 0;

sem_t vazios, cheios, mutex;

void *sensor(void *argumento){
  int numero = *(int *)argumento;
  struct Leitura leitura;

  for(int i=1;i<=LEITURAS;i++){
    leitura.sensor = numero;
    leitura.valor = numero*100+i;

    sem_wait(&vazios);
    sem_wait(&mutex);
    fila[(inicio+qtd)%LUGARES] = leitura;
    qtd++;
    printf("Sensor %d colocou %d (na fila: %d)\n",numero,leitura.valor,qtd);
    sem_post(&mutex);
    sem_post(&cheios);
  }

  return NULL;
}

void *controle(void *argumento){
  struct Leitura leitura;

  (void)argumento;
  for(int i=1;i<=SENSORES*LEITURAS;i++){
    sem_wait(&cheios);
    sem_wait(&mutex);
    leitura = fila[inicio];
    inicio = (inicio+1)%LUGARES;
    qtd--;
    printf("          Controle retirou %d do sensor %d (na fila: %d)\n",leitura.valor,leitura.sensor,qtd);
    sem_post(&mutex);
    sem_post(&vazios);

    // O controle é mais lento, para a fila encher
    usleep(10000);
  }

  return NULL;
}

int main() {
  pthread_t sensores[SENSORES], consumidor;
  int numeros[SENSORES];

  sem_init(&vazios,0,LUGARES);
  sem_init(&cheios,0,0);
  sem_init(&mutex,0,1);

  if(pthread_create(&consumidor,NULL,controle,NULL)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }
  for(int i=0;i<SENSORES;i++){
    numeros[i] = i+1;
    if(pthread_create(&sensores[i],NULL,sensor,&numeros[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }

  for(int i=0;i<SENSORES;i++){
    pthread_join(sensores[i],NULL);
  }
  pthread_join(consumidor,NULL);

  printf("\nLeituras que sobraram na fila: %d\n",qtd);

  sem_destroy(&vazios);
  sem_destroy(&cheios);
  sem_destroy(&mutex);

  return 0;
}
