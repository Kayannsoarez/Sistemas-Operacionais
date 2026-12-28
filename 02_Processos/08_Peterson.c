/* Solução de Peterson
   Protege a região critica de duas threads só com variaveis, sem ajuda do sistema.
   - wants[i] diz que a thread i quer entrar.
   - turn diz de quem é a preferencia se as duas quiserem ao mesmo tempo.

   Por que funciona: antes de entrar, cada uma dá a vez para a outra. A variavel turn
   só tem um valor, então uma das duas passa e a outra espera.

   As variaveis precisam ser atomic. O processador e o compilador podem trocar a
   ordem de instruções comuns, e aí as duas entrariam juntas.

   O ponto fraco é a espera ocupada: quem espera continua usando a CPU. O mutex e o
   semaforo colocam a thread para dormir.
*/
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>

#define ROUNDS 1000000

atomic_int wants[2];
atomic_int turn;

// Este é o dado protegido, uma variavel comum
long counter = 0;

void enter(int me){
  int other = 1-me;

  wants[me] = 1;
  turn = other;
  while(wants[other] && turn==other){
    // Oferece a CPU, para não travar quando só tem uma
    sched_yield();
  }
}

void leave(int me){
  wants[me] = 0;
}

void *add(void *argument){
  int me = *(int *)argument;

  for(int i=0;i<ROUNDS;i++){
    enter(me);
    counter = counter+1;
    leave(me);
  }

  return NULL;
}

int main() {
  pthread_t threads[2];
  int numbers[2] = {0,1};

  for(int i=0;i<2;i++){
    if(pthread_create(&threads[i],NULL,add,&numbers[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }
  for(int i=0;i<2;i++){
    pthread_join(threads[i],NULL);
  }

  printf("Esperado:  %d\n",2*ROUNDS);
  printf("Resultado: %ld\n",counter);

  return 0;
}
