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

#define ROUNDS 1000000

// volatile obriga a ler e guardar na memória em toda volta
volatile long counter = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

double now_ms(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

// Errado de proposito, para mostrar o problema
void *add_without_lock(void *argument){

  (void)argument;
  for(int i=0;i<ROUNDS;i++){
    counter = counter+1;
  }

  return NULL;
}

void *add_with_lock(void *argument){

  (void)argument;
  for(int i=0;i<ROUNDS;i++){
    pthread_mutex_lock(&lock);
    counter = counter+1;
    pthread_mutex_unlock(&lock);
  }

  return NULL;
}

// Retorna 0 se der certo
int run_test(char *name, void *(*function)(void *)){
  pthread_t a, b;
  double start = now_ms();

  counter = 0;
  if(pthread_create(&a,NULL,function,NULL)!=0){
    return 1;
  }
  if(pthread_create(&b,NULL,function,NULL)!=0){
    pthread_join(a,NULL);
    return 1;
  }
  pthread_join(a,NULL);
  pthread_join(b,NULL);

  printf("%s: %ld, faltaram %ld, em %.1f ms\n",name,counter,2L*ROUNDS-counter,now_ms()-start);
  return 0;
}

int main() {
  printf("Resultado certo: %d\n",2*ROUNDS);

  if(run_test("Sem mutex",add_without_lock)!=0 || run_test("Com mutex",add_with_lock)!=0){
    printf("Error: Não foi possivel criar as threads\n");
    return 1;
  }

  return 0;
}
