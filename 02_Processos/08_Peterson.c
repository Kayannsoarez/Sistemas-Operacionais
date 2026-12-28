/* Solução de Peterson
   Protege a região critica de duas threads só com variaveis, sem ajuda do sistema.
   - quer[i] diz que a thread i quer entrar.
   - vez diz de quem é a preferencia se as duas quiserem ao mesmo tempo.

   Por que funciona: antes de entrar, cada uma dá a vez para a outra. A variavel vez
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

#define VOLTAS 1000000

atomic_int quer[2];
atomic_int vez;

// Este é o dado protegido, uma variavel comum
long contador = 0;

void entrar(int eu){
  int outra = 1-eu;

  quer[eu] = 1;
  vez = outra;
  while(quer[outra] && vez==outra){
    // Oferece a CPU, para não travar quando só tem uma
    sched_yield();
  }
}

void sair(int eu){
  quer[eu] = 0;
}

void *somar(void *argumento){
  int eu = *(int *)argumento;

  for(int i=0;i<VOLTAS;i++){
    entrar(eu);
    contador = contador+1;
    sair(eu);
  }

  return NULL;
}

int main() {
  pthread_t threads[2];
  int numeros[2] = {0,1};

  for(int i=0;i<2;i++){
    if(pthread_create(&threads[i],NULL,somar,&numeros[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }
  }
  for(int i=0;i<2;i++){
    pthread_join(threads[i],NULL);
  }

  printf("Esperado:  %d\n",2*VOLTAS);
  printf("Resultado: %ld\n",contador);

  return 0;
}
