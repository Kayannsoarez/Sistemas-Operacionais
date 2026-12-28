/* Substituição de paginas
   Quando falta uma pagina e todos os quadros estão ocupados, uma precisa sair:
   - FIFO: a que entrou primeiro. É simples, mas pode tirar uma muito usada.
   - LRU: a que está há mais tempo sem uso. Supõe que o passado recente se repete.
   - Relogio: parecido com o FIFO, mas quem foi usada desde a ultima passada ganha
     uma segunda chance. É uma aproximação barata do LRU.
   - Otimo: a que vai demorar mais para ser usada. Não dá para fazer de verdade,
     porque precisa conhecer o futuro. Serve para comparar.

   Anomalia de Belady: no FIFO, ter mais quadros pode causar mais faltas. No LRU e no
   Otimo isso nunca acontece, porque as paginas que ficam em n quadros também
   estariam em n+1.
*/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 64
#define EMPTY -1
#define USES 20000
#define PAGES 60

enum Policy {FIFO, LRU, CLOCK, OPTIMAL};

struct Frame {
  int page;
  int loaded_at;
  int last_use;
  int referenced;
};

// Quando a pagina vai ser usada de novo. Se não for mais, retorna count
int next_use(int uses[], int count, int now, int page){

  for(int i=now+1;i<count;i++){
    if(uses[i]==page){
      return i;
    }
  }
  return count;
}

// Retorna qual quadro vai ser trocado. Todos precisam estar ocupados
int choose_victim(struct Frame q[], int n, enum Policy policy, int *hand, int uses[], int count, int now){
  int victim = 0, farthest, distance;

  if(policy==CLOCK){
    // Quem foi usada perde a marca e ganha mais uma volta
    while(q[*hand].referenced){
      q[*hand].referenced = 0;
      *hand = (*hand+1)%n;
    }
    victim = *hand;
    *hand = (*hand+1)%n;
    return victim;
  }

  if(policy==OPTIMAL){
    farthest = next_use(uses,count,now,q[0].page);
    for(int i=1;i<n;i++){
      distance = next_use(uses,count,now,q[i].page);
      if(distance>farthest){
        farthest = distance;
        victim = i;
      }
    }
    return victim;
  }

  for(int i=1;i<n;i++){
    if(policy==FIFO && q[i].loaded_at<q[victim].loaded_at){
      victim = i;
    }
    if(policy==LRU && q[i].last_use<q[victim].last_use){
      victim = i;
    }
  }
  return victim;
}

// Retorna a quantidade de faltas. Se verbose for 1, marca as faltas com F
int simulate(int uses[], int count, int n, enum Policy policy, int verbose){
  struct Frame q[MAX];
  int faults = 0, hand = 0, pos;

  for(int i=0;i<n;i++){
    q[i].page = EMPTY;
  }

  for(int t=0;t<count;t++){

    // Procura a pagina, ou então um quadro vazio
    pos = -1;
    for(int i=0;i<n && pos==-1;i++){
      if(q[i].page==uses[t] || q[i].page==EMPTY){
        pos = i;
      }
    }

    if(pos==-1 || q[pos].page==EMPTY){
      faults++;
      if(pos==-1){
        pos = choose_victim(q,n,policy,&hand,uses,count,t);
      }
      q[pos].page = uses[t];
      q[pos].loaded_at = t;
      if(verbose){
        printf("F ");
      }
    }else if(verbose){
      printf(". ");
    }

    q[pos].last_use = t;
    q[pos].referenced = 1;
  }

  return faults;
}

// Na maior parte do tempo usa um grupo pequeno de paginas, que muda aos poucos
void generate_uses(int uses[], int count){
  int group = 0;

  for(int i=0;i<count;i++){
    if(rand()%200==0){
      group = rand()%PAGES;
    }
    if(rand()%10==0){
      uses[i] = rand()%PAGES;
    }else{
      uses[i] = (group+rand()%8)%PAGES;
    }
  }
}

int main() {
  char *names[4] = {"FIFO","LRU","Relogio","Otimo"};
  int example[12] = {1,2,3,4,1,2,5,1,2,3,4,5};
  static int uses[USES];
  int faults;

  srand(time(NULL));

  printf("Com 3 quadros. F é uma falta de pagina\n");
  printf("%-10s ","Paginas");
  for(int i=0;i<12;i++){
    printf("%d ",example[i]);
  }
  printf("  Faltas\n");
  for(int p=0;p<4;p++){
    printf("%-10s ",names[p]);
    faults = simulate(example,12,3,p,1);
    printf("%8d\n",faults);
  }

  printf("\nAs mesmas paginas com mais quadros\n");
  printf("%-10s %8s %8s %8s\n","Quadros","3","4","5");
  for(int p=0;p<4;p++){
    printf("%-10s ",names[p]);
    for(int n=3;n<=5;n++){
      printf("%8d ",simulate(example,12,n,p,0));
    }
    printf("\n");
  }
  printf("No FIFO, 4 quadros causam mais faltas que 3: é a anomalia de Belady\n");

  generate_uses(uses,USES);
  printf("\n%d usos sorteados em %d paginas\n",USES,PAGES);
  printf("%-10s %8s %8s %8s\n","Quadros","8","16","32");
  for(int p=0;p<4;p++){
    printf("%-10s ",names[p]);
    for(int n=8;n<=32;n=n*2){
      printf("%8d ",simulate(uses,USES,n,p,0));
    }
    printf("\n");
  }

  return 0;
}
