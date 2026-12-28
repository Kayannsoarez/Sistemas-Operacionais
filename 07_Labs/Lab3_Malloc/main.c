/* Lab 3 - malloc e free
   O malloc não é uma chamada de sistema. É uma função que pede um pedaço grande de
   memória ao sistema e divide entre quem precisar. Assim quase todo pedido é resolvido
   sem entrar no sistema.

   Antes de cada pedaço fica um cabeçalho, com o tamanho e se está livre. Por isso o free
   só precisa do ponteiro: ele volta alguns bytes e lê o cabeçalho.
   - malloc: usa o primeiro pedaço livre que couber, e corta o que sobrar.
   - free: marca como livre e junta com os vizinhos livres.

   Procurar em uma lista é O(n), com n blocos. O malloc do sistema é mais rapido porque
   separa os livres por tamanho. Esta versão também não serve para várias threads.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "allocator.h"

#define POINTERS 500
#define OPERATIONS 200000

double now_ms(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

void show_steps(){
  char *a, *b, *c, *d;

  a = my_malloc(100);
  b = my_malloc(200);
  c = my_malloc(300);
  if(a==NULL || b==NULL || c==NULL){
    printf("Error: Sem memória\n");
    exit(1);
  }
  printf("malloc de 100, 200 e 300 (o tamanho vira multiplo de 16)\n");
  print_heap();

  my_free(b);
  printf("free no de 200\n");
  print_heap();

  d = my_malloc(50);
  printf("malloc de 50 usa o começo do espaço livre\n");
  print_heap();

  my_free(a);
  my_free(d);
  printf("free no de 100 e no de 50, que se juntam com o livre do lado\n");
  print_heap();

  printf("free de novo no de 100\n  ");
  my_free(a);

  my_free(c);
  printf("free no de 300, e tudo volta a ser um bloco só\n");
  print_heap();
}

// Cada pedaço recebe um valor diferente. Se um invadir o outro, o valor muda
int stress_test(){
  static unsigned char *pointers[POINTERS];
  static int sizes[POINTERS];
  int errors = 0, i;

  for(int n=0;n<OPERATIONS;n++){
    i = rand()%POINTERS;

    if(pointers[i]==NULL){
      sizes[i] = 1+rand()%2000;
      pointers[i] = my_malloc(sizes[i]);
      if(pointers[i]==NULL){
        return -1;
      }
      memset(pointers[i],i%256,sizes[i]);
    }else{
      for(int j=0;j<sizes[i];j++){
        if(pointers[i][j]!=i%256){
          errors++;
        }
      }
      my_free(pointers[i]);
      pointers[i] = NULL;
    }
  }

  for(i=0;i<POINTERS;i++){
    my_free(pointers[i]);
    pointers[i] = NULL;
  }
  return errors;
}

// Faz os mesmos pedidos com qualquer malloc e free, e retorna o tempo em ms
double measure(void *(*allocate)(size_t), void (*release)(void *), unsigned int seed){
  static void *pointers[POINTERS];
  double start = now_ms();
  int i;

  srand(seed);
  for(int n=0;n<OPERATIONS;n++){
    i = rand()%POINTERS;
    if(pointers[i]==NULL){
      pointers[i] = allocate(1+rand()%2000);
    }else{
      release(pointers[i]);
      pointers[i] = NULL;
    }
  }
  for(i=0;i<POINTERS;i++){
    release(pointers[i]);
    pointers[i] = NULL;
  }

  return now_ms()-start;
}

int main() {
  struct HeapInfo info;
  unsigned int seed = time(NULL);
  int errors;

  srand(seed);
  show_steps();

  errors = stress_test();
  info = get_heap_info();
  printf("\n%d operações sorteadas: %d bytes errados\n",OPERATIONS,errors);
  printf("Blocos em uso no fim: %d\n",info.used_blocks);
  printf("Vezes que pediu memória ao sistema: %d\n",info.regions);

  printf("\nTempo para as mesmas %d operações\n",OPERATIONS);
  printf("my_malloc: %.1f ms\n",measure(my_malloc,my_free,seed));
  printf("malloc:    %.1f ms\n",measure(malloc,free,seed));

  return errors!=0;
}
