/* Alocação de memória
   Cada processo ocupa um pedaço seguido da memória. Quando um termina, fica um
   buraco. O sistema escolhe em qual buraco colocar o proximo:
   - First fit: o primeiro que couber. É o mais rapido.
   - Best fit: o menor que couber. Costuma deixar sobras tão pequenas que quase não
     servem para nada.
   - Worst fit: o maior de todos. A sobra é grande, mas os buracos grandes acabam.

   O problema dos três é a fragmentação externa: a soma do espaço livre daria para o
   processo, mas ele está espalhado em buracos separados. A paginação resolve isso.
*/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 1000
#define FREE 0
#define REQUESTS 100000

enum Strategy {FIRST_FIT, BEST_FIT, WORST_FIT};

struct Block {
  int size;
  // Numero do processo, ou FREE
  int owner;
};

// Os blocos ficam na ordem em que aparecem na memória
struct Memory {
  struct Block blocks[MAX];
  int count;
};

void init_memory(struct Memory *m, int size){
  m->blocks[0].size = size;
  m->blocks[0].owner = FREE;
  m->count = 1;
}

// Retorna a posição do buraco escolhido, ou -1 se não couber em nenhum
int find_hole(struct Memory *m, int size, enum Strategy strategy){
  int best = -1;

  for(int i=0;i<m->count;i++){
    if(m->blocks[i].owner!=FREE || m->blocks[i].size<size){
      continue;
    }

    if(best==-1){
      best = i;
      if(strategy==FIRST_FIT){
        return best;
      }
    }else if(strategy==BEST_FIT && m->blocks[i].size<m->blocks[best].size){
      best = i;
    }else if(strategy==WORST_FIT && m->blocks[i].size>m->blocks[best].size){
      best = i;
    }
  }

  return best;
}

// Retorna 1 se conseguir. O dono precisa ser maior que 0
int allocate(struct Memory *m, int owner, int size, enum Strategy strategy){
  int pos = find_hole(m,size,strategy), leftover;

  if(pos==-1){
    return 0;
  }

  leftover = m->blocks[pos].size-size;
  if(leftover>0){
    if(m->count==MAX){
      return 0;
    }

    // Abre espaço para o bloco que sobrou
    for(int i=m->count;i>pos+1;i--){
      m->blocks[i] = m->blocks[i-1];
    }
    m->count++;
    m->blocks[pos+1].size = leftover;
    m->blocks[pos+1].owner = FREE;
  }
  m->blocks[pos].size = size;
  m->blocks[pos].owner = owner;

  return 1;
}

// Junta o bloco com o seguinte
void merge_with_next(struct Memory *m, int pos){

  m->blocks[pos].size = m->blocks[pos].size+m->blocks[pos+1].size;
  for(int i=pos+1;i<m->count-1;i++){
    m->blocks[i] = m->blocks[i+1];
  }
  m->count--;
}

void release(struct Memory *m, int owner){

  for(int i=0;i<m->count;i++){
    if(m->blocks[i].owner==owner){
      m->blocks[i].owner = FREE;

      // Dois buracos vizinhos viram um só
      if(i+1<m->count && m->blocks[i+1].owner==FREE){
        merge_with_next(m,i);
      }
      if(i>0 && m->blocks[i-1].owner==FREE){
        merge_with_next(m,i-1);
      }
      return;
    }
  }
}

int free_space(struct Memory *m){
  int sum = 0;

  for(int i=0;i<m->count;i++){
    if(m->blocks[i].owner==FREE){
      sum = sum+m->blocks[i].size;
    }
  }
  return sum;
}

void print_memory(struct Memory *m){

  printf("  ");
  for(int i=0;i<m->count;i++){
    if(m->blocks[i].owner==FREE){
      printf("[livre %d] ",m->blocks[i].size);
    }else{
      printf("[P%d %d] ",m->blocks[i].owner,m->blocks[i].size);
    }
  }
  printf("\n");
}

void run_example(char *name, enum Strategy strategy){
  struct Memory m;
  int sizes[5] = {300,60,200,40,350}, new_sizes[3] = {190,340,290};

  init_memory(&m,950);
  for(int i=0;i<5;i++){
    allocate(&m,i+1,sizes[i],strategy);
  }
  release(&m,1);
  release(&m,3);
  release(&m,5);

  printf("\n%s\n",name);
  print_memory(&m);
  for(int i=0;i<3;i++){
    if(allocate(&m,i+6,new_sizes[i],strategy)){
      printf("  P%d de %d entrou\n",i+6,new_sizes[i]);
    }else{
      printf("  P%d de %d não coube, com %d livres no total\n",i+6,new_sizes[i],free_space(&m));
    }
  }
  print_memory(&m);
}

// Pedidos e liberações sorteados. Retorna quantos pedidos não couberam
int simulate(enum Strategy strategy, unsigned int seed, int *fragmented){
  struct Memory m;
  int loaded[MAX], count = 0, failures = 0, size, pos;

  srand(seed);
  init_memory(&m,10000);
  *fragmented = 0;

  for(int i=1;i<=REQUESTS;i++){
    size = 50+rand()%950;
    pos = rand();

    if(allocate(&m,i,size,strategy)){
      loaded[count] = i;
      count++;
    }else{
      failures++;
      // Tinha espaço, mas em pedaços separados
      if(free_space(&m)>=size){
        (*fragmented)++;
      }
    }

    // Depois de encher a memória, sai um processo a cada pedido
    if(count>15){
      pos = pos%count;
      release(&m,loaded[pos]);
      count--;
      loaded[pos] = loaded[count];
    }
  }

  return failures;
}

int main() {
  char *names[3] = {"First fit","Best fit","Worst fit"};
  int failures, fragmented;
  unsigned int seed = time(NULL);

  printf("Memória de 950 KB, depois que P1, P3 e P5 terminaram\n");
  for(int i=0;i<3;i++){
    run_example(names[i],i);
  }

  // A mesma semente faz os três receberem os mesmos pedidos
  printf("\n%d pedidos sorteados em 10000 KB\n",REQUESTS);
  printf("%-10s %12s %22s\n","Escolha","Sem lugar","Por fragmentação");
  for(int i=0;i<3;i++){
    failures = simulate(i,seed,&fragmented);
    printf("%-10s %12d %20d\n",names[i],failures,fragmented);
  }

  return 0;
}
