#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

struct HeapInfo {
  int used_blocks;
  int free_blocks;
  size_t used_bytes;
  size_t free_bytes;
  // Quantas vezes pediu memória ao sistema
  int regions;
};

// Retorna NULL se o tamanho for 0 ou se não tiver memória
void *my_malloc(size_t size);

void my_free(void *pointer);

// Muda o tamanho e mantem o conteudo. Pode mudar de lugar
void *my_realloc(void *pointer, size_t size);

struct HeapInfo get_heap_info();

// Mostra os blocos, na ordem em que estão na lista
void print_heap();

#endif
