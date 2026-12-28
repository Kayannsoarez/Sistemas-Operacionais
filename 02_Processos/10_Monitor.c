/* Produtor e consumidor com monitor
   O monitor junta os dados e as funções que mexem neles, e só uma thread fica
   dentro por vez. Quem usa só chama colocar e retirar, sem ver nenhuma trava.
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

#define LUGARES 3
#define SENSORES 2
#define LEITURAS 5

struct Monitor {
  int fila[LUGARES];
  int inicio;
  int qtd;
  pthread_mutex_t mutex;
  pthread_cond_t temLugar;
  pthread_cond_t temLeitura;
};

struct Monitor monitor = {
  {0},0,0,PTHREAD_MUTEX_INITIALIZER,PTHREAD_COND_INITIALIZER,PTHREAD_COND_INITIALIZER
};

void colocar(struct Monitor *m, int valor){

  pthread_mutex_lock(&m->mutex);
  while(m->qtd==LUGARES){
    pthread_cond_wait(&m->temLugar,&m->mutex);
  }

  m->fila[(m->inicio+m->qtd)%LUGARES] = valor;
  m->qtd++;
  printf("Colocou %d (na fila: %d)\n",valor,m->qtd);

  pthread_cond_signal(&m->temLeitura);
  pthread_mutex_unlock(&m->mutex);
}

int retirar(struct Monitor *m){
  int valor;

  pthread_mutex_lock(&m->mutex);
  while(m->qtd==0){
    pthread_cond_wait(&m->temLeitura,&m->mutex);
  }

  valor = m->fila[m->inicio];
  m->inicio = (m->inicio+1)%LUGARES;
  m->qtd--;
  printf("          Retirou %d (na fila: %d)\n",valor,m->qtd);

  pthread_cond_signal(&m->temLugar);
  pthread_mutex_unlock(&m->mutex);

  return valor;
}

void *sensor(void *argumento){
  int numero = *(int *)argumento;

  for(int i=1;i<=LEITURAS;i++){
    colocar(&monitor,numero*100+i);
  }

  return NULL;
}

void *controle(void *argumento){
  long *soma = argumento;

  for(int i=1;i<=SENSORES*LEITURAS;i++){
    *soma = *soma+retirar(&monitor);

    // O controle é mais lento, para a fila encher
    usleep(10000);
  }

  return NULL;
}

int main() {
  pthread_t sensores[SENSORES], consumidor;
  int numeros[SENSORES];
  long soma = 0, esperado = 0;

  if(pthread_create(&consumidor,NULL,controle,&soma)!=0){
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

  for(int s=1;s<=SENSORES;s++){
    for(int i=1;i<=LEITURAS;i++){
      esperado = esperado+s*100+i;
    }
  }
  printf("\nSoma das leituras: %ld, esperado: %ld\n",soma,esperado);

  return 0;
}
