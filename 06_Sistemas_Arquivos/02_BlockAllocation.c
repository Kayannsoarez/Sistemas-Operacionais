/* Alocação de blocos
   O disco é dividido em blocos do mesmo tamanho. O sistema de arquivos precisa saber
   quais blocos são de cada arquivo, e em que ordem:
   - Contigua: blocos seguidos. Basta guardar o primeiro, e qualquer bloco é achado com
     uma soma. O problema é a fragmentação externa.
   - Encadeada (FAT): uma tabela diz qual é o proximo bloco. Qualquer bloco livre serve,
     mas para chegar no meio do arquivo é preciso passar por todos os anteriores.
   - I-node: cada arquivo tem uma lista dos seus blocos. Os primeiros ficam no proprio
     i-node. Se o arquivo crescer, um bloco do disco guarda o resto da lista.
*/
#include <stdio.h>

#define BLOCKS 128
#define DIRECT 4
#define INDIRECT 64
#define END -1

struct Disk {
  int used[BLOCKS];
  int total;
};

struct Contiguous {
  int first;
  int size;
};

struct Linked {
  int first;
  int size;
};

struct INode {
  int size;
  int direct[DIRECT];
  // Bloco do disco que guarda os outros, ou END se não precisou
  int indirect_block;
  int indirect[INDIRECT];
};

// Se fragmented for 1, começa com um arquivo em cada 3 blocos
void init_disk(struct Disk *d, int total, int fragmented){

  d->total = total;
  for(int i=0;i<total;i++){
    d->used[i] = fragmented && i%3==2;
  }
}

int count_free(struct Disk *d){
  int free_blocks = 0;

  for(int i=0;i<d->total;i++){
    if(!d->used[i]){
      free_blocks++;
    }
  }
  return free_blocks;
}

// Ocupa o primeiro bloco livre e retorna o numero dele. Precisa ter algum
int take_free(struct Disk *d){

  for(int i=0;i<d->total;i++){
    if(!d->used[i]){
      d->used[i] = 1;
      return i;
    }
  }
  return END;
}

// As três funções de criar retornam 1 se couber. O tamanho é em blocos, a partir de 1
int create_contiguous(struct Disk *d, struct Contiguous *file, int size){
  int streak = 0;

  for(int i=0;i<d->total;i++){
    if(d->used[i]){
      streak = 0;
    }else{
      streak++;
    }

    if(streak==size){
      file->first = i-size+1;
      file->size = size;
      for(int j=file->first;j<=i;j++){
        d->used[j] = 1;
      }
      return 1;
    }
  }

  return 0;
}

int create_linked(struct Disk *d, int fat[], struct Linked *file, int size){
  int current, next_block;

  if(count_free(d)<size){
    return 0;
  }

  current = take_free(d);
  file->first = current;
  file->size = size;
  for(int i=2;i<=size;i++){
    next_block = take_free(d);
    fat[current] = next_block;
    current = next_block;
  }
  fat[current] = END;

  return 1;
}

int create_inode(struct Disk *d, struct INode *file, int size){
  int needed = size;

  // O bloco com a lista também ocupa espaço
  if(size>DIRECT){
    needed++;
  }
  if(size>DIRECT+INDIRECT || count_free(d)<needed){
    return 0;
  }

  file->size = size;
  file->indirect_block = END;
  for(int i=0;i<size && i<DIRECT;i++){
    file->direct[i] = take_free(d);
  }
  if(size>DIRECT){
    file->indirect_block = take_free(d);
    for(int i=DIRECT;i<size;i++){
      file->indirect[i-DIRECT] = take_free(d);
    }
  }

  return 1;
}

/* Acham onde está o bloco n do arquivo, que começa em 0
   steps conta quantas posições são consultadas até saber a resposta
*/
int find_contiguous(struct Contiguous *file, int n, int *steps){
  *steps = 1;
  return file->first+n;
}

int find_linked(int fat[], struct Linked *file, int n, int *steps){
  int current = file->first;

  *steps = 1;
  for(int i=0;i<n;i++){
    current = fat[current];
    (*steps)++;
  }
  return current;
}

int find_inode(struct INode *file, int n, int *steps){

  if(n<DIRECT){
    *steps = 1;
    return file->direct[n];
  }

  // Lê o bloco indireto, e nele o numero do bloco
  *steps = 2;
  return file->indirect[n-DIRECT];
}

int main() {
  struct Disk d;
  struct Contiguous contiguous;
  struct Linked linked;
  struct INode inode;
  int fat[BLOCKS], size = 6, steps[3];

  init_disk(&d,18,1);
  printf("Disco com 18 blocos (x = ocupado): ");
  for(int i=0;i<d.total;i++){
    if(d.used[i]){
      printf("x");
    }else{
      printf(".");
    }
  }
  printf("\nCriando um arquivo de %d blocos, com %d livres\n\n",size,count_free(&d));

  if(create_contiguous(&d,&contiguous,size)){
    printf("Contigua:  a partir do bloco %d\n",contiguous.first);
  }else{
    printf("Contigua:  não coube, não tem %d blocos seguidos\n",size);
  }

  init_disk(&d,18,1);
  if(create_linked(&d,fat,&linked,size)){
    printf("Encadeada: ");
    for(int b=linked.first;b!=END;b=fat[b]){
      printf("%d -> ",b);
    }
    printf("fim\n");
  }

  init_disk(&d,18,1);
  if(create_inode(&d,&inode,size)){
    printf("I-node:    diretos");
    for(int i=0;i<DIRECT;i++){
      printf(" %d",inode.direct[i]);
    }
    printf(", e o bloco %d guarda a lista",inode.indirect_block);
    for(int i=DIRECT;i<size;i++){
      printf(" %d",inode.indirect[i-DIRECT]);
    }
    printf("\n");
  }

  printf("\nPassos para achar o ultimo bloco, em um disco vazio\n");
  printf("Tamanho   Contigua   Encadeada   I-node\n");
  for(size=4;size<=64;size=size*4){
    init_disk(&d,BLOCKS,0);
    create_contiguous(&d,&contiguous,size);
    find_contiguous(&contiguous,size-1,&steps[0]);

    init_disk(&d,BLOCKS,0);
    create_linked(&d,fat,&linked,size);
    find_linked(fat,&linked,size-1,&steps[1]);

    init_disk(&d,BLOCKS,0);
    create_inode(&d,&inode,size);
    find_inode(&inode,size-1,&steps[2]);

    printf("%7d %10d %11d %8d\n",size,steps[0],steps[1],steps[2]);
  }

  return 0;
}
