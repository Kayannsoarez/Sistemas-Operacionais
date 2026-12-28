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
#define TIPOS 3

enum Resposta {ENTREGUE, FALTA_RECURSO, INSEGURO, PASSOU_DO_MAXIMO};

struct Sistema {
  int n;
  int livre[TIPOS];
  int maximo[MAX][TIPOS];
  int alocado[MAX][TIPOS];
};

// Verifica se o que falta para o processo cabe no que está livre
int consegueTerminar(struct Sistema *s, int processo, int livre[]){

  for(int r=0;r<TIPOS;r++){
    if(s->maximo[processo][r]-s->alocado[processo][r]>livre[r]){
      return 0;
    }
  }
  return 1;
}

// Retorna 1 se o estado for seguro, e guarda a ordem em que todos terminam
int estadoSeguro(struct Sistema *s, int ordem[]){
  int livre[TIPOS], terminou[MAX], qtd = 0, achou = 1;

  for(int r=0;r<TIPOS;r++){
    livre[r] = s->livre[r];
  }
  for(int i=0;i<s->n;i++){
    terminou[i] = 0;
  }

  while(achou){
    achou = 0;
    for(int i=0;i<s->n;i++){
      if(!terminou[i] && consegueTerminar(s,i,livre)){
        for(int r=0;r<TIPOS;r++){
          livre[r] = livre[r]+s->alocado[i][r];
        }
        terminou[i] = 1;
        ordem[qtd] = i;
        qtd++;
        achou = 1;
      }
    }
  }

  return qtd==s->n;
}

// Só muda o sistema se a resposta for ENTREGUE
enum Resposta pedir(struct Sistema *s, int processo, int pedido[], int ordem[]){

  for(int r=0;r<TIPOS;r++){
    if(s->alocado[processo][r]+pedido[r]>s->maximo[processo][r]){
      return PASSOU_DO_MAXIMO;
    }
  }
  for(int r=0;r<TIPOS;r++){
    if(pedido[r]>s->livre[r]){
      return FALTA_RECURSO;
    }
  }

  // Finge que entregou e vê se continua seguro
  for(int r=0;r<TIPOS;r++){
    s->livre[r] = s->livre[r]-pedido[r];
    s->alocado[processo][r] = s->alocado[processo][r]+pedido[r];
  }
  if(estadoSeguro(s,ordem)){
    return ENTREGUE;
  }

  // Desfaz
  for(int r=0;r<TIPOS;r++){
    s->livre[r] = s->livre[r]+pedido[r];
    s->alocado[processo][r] = s->alocado[processo][r]-pedido[r];
  }
  return INSEGURO;
}

void mostrarOrdem(int ordem[], int n){

  for(int i=0;i<n;i++){
    printf("P%d ",ordem[i]+1);
  }
  printf("\n");
}

void mostrarPedido(struct Sistema *s, int processo, int a, int b, int c){
  int pedido[TIPOS] = {a,b,c}, ordem[MAX];

  printf("\nP%d pede (%d,%d,%d): ",processo+1,a,b,c);
  switch(pedir(s,processo,pedido,ordem)){
    case ENTREGUE:
      printf("entregue. Ordem segura: ");
      mostrarOrdem(ordem,s->n);
      break;
    case FALTA_RECURSO:
      printf("espera, não tem recurso livre\n");
      break;
    case INSEGURO:
      printf("espera, tem recurso livre mas o estado ficaria inseguro\n");
      break;
    case PASSOU_DO_MAXIMO:
      printf("recusado, passou do maximo que ele disse\n");
      break;
  }
  printf("Livre: (%d,%d,%d)\n",s->livre[0],s->livre[1],s->livre[2]);
}

int main() {
  // Tarefas de um robô que dividem motores, sensores e canais de comunicação
  struct Sistema s = {
    4,
    {2,2,2},
    {{4,3,2},{3,2,2},{6,3,4},{4,4,3}},
    {{1,1,0},{2,0,1},{2,1,2},{1,1,1}}
  };
  int ordem[MAX];

  printf("Recursos: motores, sensores e canais\n\n");
  printf("Processo   Maximo     Alocado    Falta\n");
  for(int i=0;i<s.n;i++){
    printf("P%-9d (%d,%d,%d)    (%d,%d,%d)    (%d,%d,%d)\n",i+1,
           s.maximo[i][0],s.maximo[i][1],s.maximo[i][2],
           s.alocado[i][0],s.alocado[i][1],s.alocado[i][2],
           s.maximo[i][0]-s.alocado[i][0],s.maximo[i][1]-s.alocado[i][1],s.maximo[i][2]-s.alocado[i][2]);
  }
  printf("Livre: (%d,%d,%d)\n",s.livre[0],s.livre[1],s.livre[2]);

  if(!estadoSeguro(&s,ordem)){
    printf("Error: O estado inicial já é inseguro\n");
    return 1;
  }
  printf("Estado seguro. Ordem: ");
  mostrarOrdem(ordem,s.n);

  mostrarPedido(&s,1,1,0,0);
  mostrarPedido(&s,2,1,1,0);
  mostrarPedido(&s,3,2,0,0);
  mostrarPedido(&s,0,0,3,0);

  return 0;
}
