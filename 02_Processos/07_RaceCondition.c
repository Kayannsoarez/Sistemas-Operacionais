/* Condição de corrida
   Duas threads somam 1 no mesmo contador. Parece uma operação só, mas são três:
   ler o contador, somar 1 e guardar. Se as duas leem o mesmo valor, as duas
   guardam o mesmo resultado e uma soma se perde.

   O trecho que mexe no dado compartilhado é a região critica. O mutex deixa só
   uma thread entrar por vez. O resultado fica certo, mas demora mais.
*/
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#define VOLTAS 1000000

// volatile obriga a ler e guardar na memória em toda volta
volatile long contador = 0;
pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

double agora(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

// Errado de proposito, para mostrar o problema
void *somarSemTrava(void *argumento){

  (void)argumento;
  for(int i=0;i<VOLTAS;i++){
    contador = contador+1;
  }

  return NULL;
}

void *somarComTrava(void *argumento){

  (void)argumento;
  for(int i=0;i<VOLTAS;i++){
    pthread_mutex_lock(&trava);
    contador = contador+1;
    pthread_mutex_unlock(&trava);
  }

  return NULL;
}

// Retorna 0 se der certo
int testar(char *nome, void *(*funcao)(void *)){
  pthread_t a, b;
  double inicio = agora();

  contador = 0;
  if(pthread_create(&a,NULL,funcao,NULL)!=0){
    return 1;
  }
  if(pthread_create(&b,NULL,funcao,NULL)!=0){
    pthread_join(a,NULL);
    return 1;
  }
  pthread_join(a,NULL);
  pthread_join(b,NULL);

  printf("%s: %ld, faltaram %ld, em %.1f ms\n",nome,contador,2L*VOLTAS-contador,agora()-inicio);
  return 0;
}

int main() {
  printf("Resultado certo: %d\n",2*VOLTAS);

  if(testar("Sem mutex",somarSemTrava)!=0 || testar("Com mutex",somarComTrava)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }

  return 0;
}
