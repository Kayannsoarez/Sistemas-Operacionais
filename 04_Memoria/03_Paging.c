/* Paginação
   O processo enxerga uma memória só dele, que começa no 0 e é seguida (virtual). Ela
   é dividida em paginas, e a memória de verdade (fisica) em quadros do mesmo tamanho.
   Uma pagina pode ficar em qualquer quadro, então não existe fragmentação externa.

   Para traduzir um endereço de 16 bits, com paginas de 4096 bytes:
   - os 4 bits da esquerda são o numero da pagina
   - os 12 bits da direita são a posição dentro dela, que não muda
   A tabela de paginas diz em qual quadro a pagina está.

   A tabela também fica na memória, então cada acesso viraria dois. A TLB é uma
   memória pequena e rapida que guarda as ultimas traduções. Funciona bem porque um
   programa costuma usar várias vezes a mesma pagina.

   Falta de pagina: a pagina só ganha um quadro no primeiro uso.
*/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define PAGE_SIZE 4096
#define PAGES 16
#define FRAMES 16
#define TLB 4
#define INVALID -1
#define ACCESSES 65536

struct Entry {
  int page;
  int frame;
};

struct Process {
  // Quadro de cada pagina, ou INVALID se ainda não foi usada
  int page_table[PAGES];
  // Quantas paginas o processo pode usar
  int pages;
  struct Entry tlb[TLB];
  // Qual entrada da TLB vai ser trocada, em ordem de chegada
  int next_entry;
  int used_frames;
  int tlb_hits;
  int page_faults;
  int memory_accesses;
};

unsigned char memory[FRAMES*PAGE_SIZE];

void init_process(struct Process *p, int pages){

  for(int i=0;i<PAGES;i++){
    p->page_table[i] = INVALID;
  }
  for(int i=0;i<TLB;i++){
    p->tlb[i].page = INVALID;
  }
  p->pages = pages;
  p->next_entry = 0;
  p->used_frames = 0;
  p->tlb_hits = 0;
  p->page_faults = 0;
  p->memory_accesses = 0;
}

// Entrega os quadros fora de ordem, para mostrar que a ordem não importa
int take_frame(struct Process *p){
  int frame = (p->used_frames*7+3)%FRAMES;

  p->used_frames++;
  return frame;
}

// Retorna o endereço fisico, ou INVALID se a pagina não for do processo
int translate(struct Process *p, int virtual_address){
  int page = virtual_address/PAGE_SIZE, offset = virtual_address%PAGE_SIZE, frame;

  if(virtual_address<0 || page>=p->pages){
    return INVALID;
  }

  // Primeiro olha na TLB
  for(int i=0;i<TLB;i++){
    if(p->tlb[i].page==page){
      p->tlb_hits++;
      p->memory_accesses++;
      return p->tlb[i].frame*PAGE_SIZE+offset;
    }
  }

  // Se não achou, olha na tabela, que é um acesso a mais na memória
  p->memory_accesses = p->memory_accesses+2;
  if(p->page_table[page]==INVALID){
    p->page_faults++;
    p->page_table[page] = take_frame(p);
  }
  frame = p->page_table[page];

  // Guarda na TLB, no lugar da mais antiga
  p->tlb[p->next_entry].page = page;
  p->tlb[p->next_entry].frame = frame;
  p->next_entry = (p->next_entry+1)%TLB;

  return frame*PAGE_SIZE+offset;
}

void print_translation(struct Process *p, int virtual_address){
  int hits = p->tlb_hits, faults = p->page_faults, physical;

  physical = translate(p,virtual_address);
  printf("0x%04X  %6d   0x%03X  ",virtual_address,virtual_address/PAGE_SIZE,virtual_address%PAGE_SIZE);
  if(physical==INVALID){
    printf("%6s   %s\n","-","endereço invalido");
    return;
  }

  printf("0x%04X   ",physical);
  if(p->tlb_hits>hits){
    printf("estava na TLB\n");
  }else if(p->page_faults>faults){
    printf("falta de pagina, ganhou o quadro %d\n",physical/PAGE_SIZE);
  }else{
    printf("estava na tabela\n");
  }
}

void print_usage(char *name, struct Process *p){
  printf("%-12s %13.2f%% %20.2f\n",name,100.0*p->tlb_hits/ACCESSES,(double)p->memory_accesses/ACCESSES);
}

int main() {
  struct Process p;
  int addresses[9] = {0x0010,0x0014,0x1FFF,0x2000,0x3ABC,0x4000,0x0018,0x2004,0xF000};
  char text[] = "texto que passa de uma pagina para outra";
  int start = 2*PAGE_SIZE-10, correct = 1;

  srand(time(NULL));

  init_process(&p,8);
  printf("Virtual  Pagina  Posição  Fisico   O que aconteceu\n");
  for(int i=0;i<9;i++){
    print_translation(&p,addresses[i]);
  }

  // Para o processo o texto é seguido, mas ele fica em dois quadros separados
  for(int i=0;text[i]!='\0';i++){
    memory[translate(&p,start+i)] = text[i];
  }
  for(int i=0;text[i]!='\0';i++){
    if(memory[translate(&p,start+i)]!=text[i]){
      correct = 0;
    }
  }
  printf("\nTexto gravado nas paginas 1 e 2, que estão nos quadros %d e %d: ",p.page_table[1],p.page_table[2]);
  if(correct){
    printf("lido certo\n");
  }else{
    printf("lido errado\n");
  }

  printf("\n%d acessos em %d paginas, com %d lugares na TLB\n",ACCESSES,PAGES,TLB);
  printf("%-12s %14s %20s\n","Acesso","Acertos TLB","Memória por acesso");

  init_process(&p,PAGES);
  for(int i=0;i<ACCESSES;i++){
    translate(&p,i%(PAGES*PAGE_SIZE));
  }
  print_usage("Em ordem",&p);

  init_process(&p,PAGES);
  for(int i=0;i<ACCESSES;i++){
    translate(&p,rand()%(PAGES*PAGE_SIZE));
  }
  print_usage("Sorteado",&p);

  return 0;
}
