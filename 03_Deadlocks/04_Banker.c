/* Algoritmo do banqueiro
   Evita o deadlock na hora de entregar um recurso. Cada processo diz antes o maximo
   que pode precisar. O sistema só entrega se o estado continuar seguro.

   Um estado é seguro quando existe uma ordem em que todos conseguem terminar, mesmo
   se cada um pedir o seu maximo. Para achar essa ordem:
   - Procura um processo que consegue terminar com o que está livre.
   - Supõe que ele terminou e devolveu tudo o que tinha.
   - Repete, até todos terminarem ou ninguem mais conseguir.
   Não precisa testar outras ordens: quando um processo termina, os recursos livres
   só aumentam, então quem já conseguia terminar continua conseguindo.

   Um estado inseguro não é um deadlock, mas pode virar um.
   Custo: O(m*n²), com n processos e m tipos de recurso.
   Na pratica é pouco usado, porque quase nunca se sabe o maximo antes.
*/
#include <stdio.h>

#define MAX 10
#define TYPES 3

enum Answer {GRANTED, NOT_AVAILABLE, UNSAFE, OVER_MAXIMUM};

struct System {
  int n;
  int available[TYPES];
  int maximum[MAX][TYPES];
  int allocated[MAX][TYPES];
};

// Verifica se o que falta para o processo cabe no que está livre
int can_finish(struct System *s, int process, int available[]){

  for(int r=0;r<TYPES;r++){
    if(s->maximum[process][r]-s->allocated[process][r]>available[r]){
      return 0;
    }
  }
  return 1;
}

// Retorna 1 se o estado for seguro, e guarda a ordem em que todos terminam
int is_safe(struct System *s, int order[]){
  int available[TYPES], finished[MAX], count = 0, found = 1;

  for(int r=0;r<TYPES;r++){
    available[r] = s->available[r];
  }
  for(int i=0;i<s->n;i++){
    finished[i] = 0;
  }

  while(found){
    found = 0;
    for(int i=0;i<s->n;i++){
      if(!finished[i] && can_finish(s,i,available)){
        for(int r=0;r<TYPES;r++){
          available[r] = available[r]+s->allocated[i][r];
        }
        finished[i] = 1;
        order[count] = i;
        count++;
        found = 1;
      }
    }
  }

  return count==s->n;
}

// Só muda o sistema se a resposta for GRANTED
enum Answer request_resources(struct System *s, int process, int request[], int order[]){

  for(int r=0;r<TYPES;r++){
    if(s->allocated[process][r]+request[r]>s->maximum[process][r]){
      return OVER_MAXIMUM;
    }
  }
  for(int r=0;r<TYPES;r++){
    if(request[r]>s->available[r]){
      return NOT_AVAILABLE;
    }
  }

  // Finge que entregou e vê se continua seguro
  for(int r=0;r<TYPES;r++){
    s->available[r] = s->available[r]-request[r];
    s->allocated[process][r] = s->allocated[process][r]+request[r];
  }
  if(is_safe(s,order)){
    return GRANTED;
  }

  // Desfaz
  for(int r=0;r<TYPES;r++){
    s->available[r] = s->available[r]+request[r];
    s->allocated[process][r] = s->allocated[process][r]-request[r];
  }
  return UNSAFE;
}

void print_order(int order[], int n){

  for(int i=0;i<n;i++){
    printf("P%d ",order[i]+1);
  }
  printf("\n");
}

void print_request(struct System *s, int process, int a, int b, int c){
  int request[TYPES] = {a,b,c}, order[MAX];

  printf("\nP%d pede (%d,%d,%d): ",process+1,a,b,c);
  switch(request_resources(s,process,request,order)){
    case GRANTED:
      printf("entregue. Ordem segura: ");
      print_order(order,s->n);
      break;
    case NOT_AVAILABLE:
      printf("espera, não tem recurso livre\n");
      break;
    case UNSAFE:
      printf("espera, tem recurso livre mas o estado ficaria inseguro\n");
      break;
    case OVER_MAXIMUM:
      printf("recusado, passou do maximo que ele disse\n");
      break;
  }
  printf("Livre: (%d,%d,%d)\n",s->available[0],s->available[1],s->available[2]);
}

int main() {
  // Tarefas de um robô que dividem motores, sensores e canais de comunicação
  struct System s = {
    4,
    {2,2,2},
    {{4,3,2},{3,2,2},{6,3,4},{4,4,3}},
    {{1,1,0},{2,0,1},{2,1,2},{1,1,1}}
  };
  int order[MAX];

  printf("Recursos: motores, sensores e canais\n\n");
  printf("Processo   Maximo     Alocado    Falta\n");
  for(int i=0;i<s.n;i++){
    printf("P%-9d (%d,%d,%d)    (%d,%d,%d)    (%d,%d,%d)\n",i+1,
           s.maximum[i][0],s.maximum[i][1],s.maximum[i][2],
           s.allocated[i][0],s.allocated[i][1],s.allocated[i][2],
           s.maximum[i][0]-s.allocated[i][0],s.maximum[i][1]-s.allocated[i][1],s.maximum[i][2]-s.allocated[i][2]);
  }
  printf("Livre: (%d,%d,%d)\n",s.available[0],s.available[1],s.available[2]);

  if(!is_safe(&s,order)){
    printf("Error: O estado inicial já é inseguro\n");
    return 1;
  }
  printf("Estado seguro. Ordem: ");
  print_order(order,s.n);

  print_request(&s,1,1,0,0);
  print_request(&s,2,1,1,0);
  print_request(&s,3,2,0,0);
  print_request(&s,0,0,3,0);

  return 0;
}
