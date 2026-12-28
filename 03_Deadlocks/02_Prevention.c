/* Prevenção de deadlock
   Prevenir é garantir que uma das quatro condições nunca aconteça. A mais facil de
   evitar é a espera circular: numera os recursos, e todos pegam sempre do menor
   numero para o maior.

   Por que funciona: suponha que existe um circulo de tarefas esperando. Cada uma
   espera um recurso de numero maior que os que ela segura. Dando a volta no
   circulo, o numero teria que ser maior que ele mesmo, o que é impossivel.

   São as mesmas tarefas do 01_Deadlock. Cada uma continua pedindo na sua ordem, mas
   a função pegarDois troca a ordem quando precisa.
*/
#include <pthread.h>
#include <stdio.h>

#define SENSOR 0
#define MOTOR 1
#define VOLTAS 100000

pthread_mutex_t recursos[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

// Só é alterado com os dois recursos na mão
long usos = 0;

struct Tarefa {
  char *nome;
  int primeiro;
  int segundo;
};

// Pega sempre o recurso de menor numero primeiro. Os dois precisam ser diferentes
void pegarDois(int a, int b){
  int aux;

  if(a>b){
    aux = a;
    a = b;
    b = aux;
  }
  pthread_mutex_lock(&recursos[a]);
  pthread_mutex_lock(&recursos[b]);
}

// A ordem de soltar não importa, porque soltar nunca faz esperar
void soltarDois(int a, int b){
  pthread_mutex_unlock(&recursos[a]);
  pthread_mutex_unlock(&recursos[b]);
}

void *executar(void *argumento){
  struct Tarefa *tarefa = argumento;

  for(int i=0;i<VOLTAS;i++){
    pegarDois(tarefa->primeiro,tarefa->segundo);
    usos++;
    soltarDois(tarefa->primeiro,tarefa->segundo);
  }
  printf("%s terminou\n",tarefa->nome);

  return NULL;
}

int main() {
  pthread_t threads[2];
  struct Tarefa tarefas[2] = {
    {"Navegação",SENSOR,MOTOR},
    {"Braço",MOTOR,SENSOR}
  };

  printf("Cada tarefa usa o sensor e o motor %d vezes\n",VOLTAS);

  for(int i=0;i<2;i++){
    if(pthread_create(&threads[i],NULL,executar,&tarefas[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }
  for(int i=0;i<2;i++){
    pthread_join(threads[i],NULL);
  }

  printf("Usos: %ld de %d, sem deadlock\n",usos,2*VOLTAS);

  return 0;
}
