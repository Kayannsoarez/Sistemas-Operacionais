#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "allocator.h"

// Os endereços precisam ser multiplos de 16, para servir para qualquer tipo
#define ALIGNMENT 16
#define REGION_SIZE (1024*1024)
#define MAGIC 0xC0FFEE

// Fica logo antes da memória entregue. O tamanho não conta o cabeçalho
struct Block {
  size_t size;
  struct Block *previous;
  struct Block *next;
  int free;
  // Se não for MAGIC, o ponteiro não veio do my_malloc
  unsigned int magic;
};

#define HEADER sizeof(struct Block)

struct Block *first = NULL, *last = NULL;
int regions = 0;

size_t align(size_t size){
  return (size+ALIGNMENT-1)/ALIGNMENT*ALIGNMENT;
}

void *memory_of(struct Block *block){
  return (char *)block+HEADER;
}

// Dois blocos seguidos na lista podem estar em regiões diferentes
int is_neighbor(struct Block *block, struct Block *next){
  return next!=NULL && (char *)block+HEADER+block->size==(char *)next;
}

// Pede uma região nova ao sistema e coloca no fim da lista, como um bloco livre
struct Block *new_region(size_t size){
  size_t total = REGION_SIZE;
  struct Block *block;

  if(size+HEADER>total){
    total = size+HEADER;
  }

  block = mmap(NULL,total,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
  if(block==MAP_FAILED){
    return NULL;
  }

  block->size = total-HEADER;
  block->free = 1;
  block->magic = MAGIC;
  block->next = NULL;
  block->previous = last;
  if(last==NULL){
    first = block;
  }else{
    last->next = block;
  }
  last = block;
  regions++;

  return block;
}

// Primeiro bloco livre que couber (first fit)
struct Block *find_free(size_t size){

  for(struct Block *b=first;b!=NULL;b=b->next){
    if(b->free && b->size>=size){
      return b;
    }
  }
  return NULL;
}

// Corta o bloco e deixa o resto livre, se couber um cabeçalho e mais alguma coisa
void split(struct Block *block, size_t size){
  struct Block *rest;

  if(block->size<size+HEADER+ALIGNMENT){
    return;
  }

  rest = (struct Block *)((char *)block+HEADER+size);
  rest->size = block->size-size-HEADER;
  rest->free = 1;
  rest->magic = MAGIC;
  rest->previous = block;
  rest->next = block->next;
  if(rest->next==NULL){
    last = rest;
  }else{
    rest->next->previous = rest;
  }

  block->next = rest;
  block->size = size;
}

// Junta com o proximo, que vira parte deste
void merge_with_next(struct Block *block){
  struct Block *next = block->next;

  block->size = block->size+HEADER+next->size;
  block->next = next->next;
  if(block->next==NULL){
    last = block;
  }else{
    block->next->previous = block;
  }
  next->magic = 0;
}

void *my_malloc(size_t size){
  struct Block *block;

  // O segundo teste evita que a conta do alinhamento passe do maximo
  if(size==0 || size>SIZE_MAX/2){
    return NULL;
  }
  size = align(size);

  block = find_free(size);
  if(block==NULL){
    block = new_region(size);
    if(block==NULL){
      return NULL;
    }
  }

  split(block,size);
  block->free = 0;
  return memory_of(block);
}

void my_free(void *pointer){
  struct Block *block;

  if(pointer==NULL){
    return;
  }

  block = (struct Block *)((char *)pointer-HEADER);
  if(block->magic!=MAGIC || block->free){
    printf("Error: Este ponteiro não está em uso\n");
    return;
  }
  block->free = 1;

  // Junta com os vizinhos livres, para diminuir a fragmentação
  if(is_neighbor(block,block->next) && block->next->free){
    merge_with_next(block);
  }
  if(block->previous!=NULL && block->previous->free && is_neighbor(block->previous,block)){
    merge_with_next(block->previous);
  }
}

void *my_realloc(void *pointer, size_t size){
  struct Block *block;
  void *copy;

  if(pointer==NULL){
    return my_malloc(size);
  }
  if(size==0){
    my_free(pointer);
    return NULL;
  }

  block = (struct Block *)((char *)pointer-HEADER);
  if(block->magic!=MAGIC || block->free){
    printf("Error: Este ponteiro não está em uso\n");
    return NULL;
  }
  if(size>SIZE_MAX/2){
    return NULL;
  }

  // Se já couber, não precisa mudar de lugar
  if(align(size)<=block->size){
    return pointer;
  }

  copy = my_malloc(size);
  if(copy==NULL){
    return NULL;
  }
  memcpy(copy,pointer,block->size);
  my_free(pointer);
  return copy;
}

struct HeapInfo get_heap_info(){
  struct HeapInfo info = {0,0,0,0,regions};

  for(struct Block *b=first;b!=NULL;b=b->next){
    if(b->free){
      info.free_blocks++;
      info.free_bytes = info.free_bytes+b->size;
    }else{
      info.used_blocks++;
      info.used_bytes = info.used_bytes+b->size;
    }
  }
  return info;
}

void print_heap(){

  printf("  ");
  for(struct Block *b=first;b!=NULL;b=b->next){
    if(b->free){
      printf("[livre %zu] ",b->size);
    }else{
      printf("[usado %zu] ",b->size);
    }
  }
  printf("\n");
}
