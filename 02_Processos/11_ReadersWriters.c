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

#define LEITORES 4
#define LEITURAS 20
#define ESCRITAS 10

// O robô anda na diagonal, então x e y precisam ser sempre iguais
int x = 0, y = 0;

int lendo = 0, maximoLendo = 0, leiturasErradas = 0;

// mutex protege as contagens, e posicao protege x e y
sem_t mutex, posicao;

void *leitor(void *argumento){
  int copiaX, copiaY;

  (void)argumento;
  for(int i=0;i<LEITURAS;i++){

    sem_wait(&mutex);
    lendo++;
    if(lendo==1){
      sem_wait(&posicao);
    }
    if(lendo>maximoLendo){
      maximoLendo = lendo;
    }
    sem_post(&mutex);

    // Vários leitores podem estar aqui ao mesmo tempo
    copiaX = x;
    usleep(1000);
    copiaY = y;

    sem_wait(&mutex);
    if(copiaX!=copiaY){
      leiturasErradas++;
    }
    lendo--;
    if(lendo==0){
      sem_post(&posicao);
    }
    sem_post(&mutex);

    usleep(3000);
  }

  return NULL;
}

void *escritor(void *argumento){

  (void)argumento;
  for(int i=1;i<=ESCRITAS;i++){
    sem_wait(&posicao);
    x = i;
    usleep(1000);
    y = i;
    sem_post(&posicao);

    usleep(2000);
  }

  return NULL;
}

int main() {
  pthread_t leitores[LEITORES], robo;

  sem_init(&mutex,0,1);
  sem_init(&posicao,0,1);

  if(pthread_create(&robo,NULL,escritor,NULL)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }
  for(int i=0;i<LEITORES;i++){
    if(pthread_create(&leitores[i],NULL,leitor,NULL)!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }

  for(int i=0;i<LEITORES;i++){
    pthread_join(leitores[i],NULL);
  }
  pthread_join(robo,NULL);

  printf("Leituras feitas: %d\n",LEITORES*LEITURAS);
  printf("Maximo de leitores ao mesmo tempo: %d\n",maximoLendo);
  printf("Leituras com x diferente de y: %d\n",leiturasErradas);
  printf("Posição final: (%d,%d)\n",x,y);

  sem_destroy(&mutex);
  sem_destroy(&posicao);

  return 0;
}
