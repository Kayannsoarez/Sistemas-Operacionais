/* Multiprogramação
   Um processo passa boa parte do tempo esperando disco, rede ou teclado. Com
   vários processos na memória, a CPU atende outro enquanto um espera.

   Se cada processo passa uma fração p do tempo esperando, a conta mais simples
   diz que a CPU fica ocupada 1 - p^n do tempo, com n processos.

   Essa conta supõe que um processo não atrapalha o outro. Na simulação eles
   disputam uma CPU só: quem fica na fila ainda vai usar a CPU depois, então ela
   fica parada menos vezes e o uso é maior que o da conta.
*/
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 16
#define DURATION 2000000

// Tempo médio de cada etapa em ms. Espera 40 de cada 50 ms, então p = 0.8
#define AVERAGE_CPU 10
#define AVERAGE_WAIT 40

// Sorteia se a etapa termina neste ms, para ela durar a média em ms
int has_finished(int average){
  return rand()%average==0;
}

// Retorna a fração do tempo em que a CPU ficou ocupada
double simulate(int n){
  int waiting[MAX], current = -1;
  long busy = 0;

  for(int i=0;i<n;i++){
    waiting[i] = 1;
  }

  for(int t=0;t<DURATION;t++){

    // Se a CPU está livre, procura um processo pronto
    for(int i=0;i<n && current==-1;i++){
      if(!waiting[i]){
        current = i;
      }
    }

    // As esperas acontecem ao mesmo tempo que a CPU trabalha
    for(int i=0;i<n;i++){
      if(waiting[i] && has_finished(AVERAGE_WAIT)){
        waiting[i] = 0;
      }
    }

    if(current!=-1){
      busy++;
      if(has_finished(AVERAGE_CPU)){
        waiting[current] = 1;
        current = -1;
      }
    }
  }

  return (double)busy/DURATION;
}

int main() {
  double p = (double)AVERAGE_WAIT/(AVERAGE_CPU+AVERAGE_WAIT);

  srand(time(NULL));

  printf("Cada processo passa %.0f%% do tempo esperando\n\n",100*p);
  printf("Processos    Conta 1-p^n    Simulação\n");
  for(int n=1;n<=MAX;n=n*2){
    printf("%9d %13.1f%% %11.1f%%\n",n,100*(1-pow(p,n)),100*simulate(n));
  }

  printf("\nCom mais processos na memória, a CPU fica menos tempo parada\n");

  return 0;
}
