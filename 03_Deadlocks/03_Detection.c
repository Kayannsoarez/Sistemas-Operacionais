/* Detecção e recuperação de deadlock
   Em vez de prevenir, o sistema deixa acontecer e procura o problema de tempos em
   tempos. Cada recurso tem um dono, e cada processo espera no maximo um recurso.

   Detecção: começa em um processo e vai seguindo quem ele espera. Se voltar em um
   processo que já passou, existe um ciclo, e esses processos estão em deadlock.
   Quem só espera por alguém do ciclo também está parado, mas não faz parte dele.

   Recuperação: encerra um processo do ciclo e entrega os recursos dele para quem
   está esperando. O escolhido é o que trabalhou menos, para perder pouco.

   Isso vale quando existe uma unidade de cada recurso. Com várias unidades iguais,
   um ciclo nem sempre é um deadlock.
*/
#include <stdio.h>

#define MAX 10
#define NENHUM -1

struct Processo {
  char nome;
  // Recurso que ele espera, ou NENHUM
  int espera;
  // Tempo de CPU que já usou, em ms
  int trabalho;
  int ativo;
};

struct Sistema {
  struct Processo p[MAX];
  int n;
  // Processo dono de cada recurso, ou NENHUM se estiver livre
  int dono[MAX];
  int recursos;
};

// Retorna o processo que atual está esperando, ou NENHUM
int proximo(struct Sistema *s, int atual){

  if(s->p[atual].espera==NENHUM){
    return NENHUM;
  }
  return s->dono[s->p[atual].espera];
}

// Guarda os processos do ciclo e retorna quantos são. Sem deadlock, retorna 0
int acharCiclo(struct Sistema *s, int ciclo[]){
  int visto[MAX], atual, qtd;

  for(int inicio=0;inicio<s->n;inicio++){
    if(!s->p[inicio].ativo){
      continue;
    }

    for(int i=0;i<s->n;i++){
      visto[i] = 0;
    }

    // Segue o caminho até acabar ou repetir um processo
    atual = inicio;
    while(atual!=NENHUM && !visto[atual]){
      visto[atual] = 1;
      atual = proximo(s,atual);
    }

    // O processo repetido está no ciclo, então dá uma volta a partir dele
    if(atual!=NENHUM){
      qtd = 0;
      do{
        ciclo[qtd] = atual;
        qtd++;
        atual = proximo(s,atual);
      }while(atual!=ciclo[0]);
      return qtd;
    }
  }

  return 0;
}

// Encerra o processo e entrega cada recurso dele para o primeiro que espera
void liberar(struct Sistema *s, int processo){

  s->p[processo].ativo = 0;
  s->p[processo].espera = NENHUM;

  for(int r=0;r<s->recursos;r++){
    if(s->dono[r]!=processo){
      continue;
    }

    s->dono[r] = NENHUM;
    for(int i=0;i<s->n;i++){
      if(s->p[i].ativo && s->p[i].espera==r){
        s->dono[r] = i;
        s->p[i].espera = NENHUM;
        printf("  R%d passa para %c\n",r+1,s->p[i].nome);
        break;
      }
    }
  }
}

int escolherVitima(struct Sistema *s, int ciclo[], int qtd){
  int vitima = ciclo[0];

  for(int i=1;i<qtd;i++){
    if(s->p[ciclo[i]].trabalho<s->p[vitima].trabalho){
      vitima = ciclo[i];
    }
  }

  return vitima;
}

// Encerra processos até não ter mais deadlock. Retorna quantos foram encerrados
int recuperar(struct Sistema *s){
  int ciclo[MAX], qtd, vitima, encerrados = 0;

  qtd = acharCiclo(s,ciclo);
  while(qtd>0){
    printf("\nDeadlock: ");
    for(int i=0;i<qtd;i++){
      printf("%c -> ",s->p[ciclo[i]].nome);
    }
    printf("%c\n",s->p[ciclo[0]].nome);

    vitima = escolherVitima(s,ciclo,qtd);
    printf("Encerrando %c, que só usou %d ms de CPU\n",s->p[vitima].nome,s->p[vitima].trabalho);
    liberar(s,vitima);
    encerrados++;

    qtd = acharCiclo(s,ciclo);
  }

  return encerrados;
}

// Quem não espera nada termina e libera os recursos. Retorna quantos terminaram
int terminar(struct Sistema *s){
  int qtd = 0, mudou = 1;

  while(mudou){
    mudou = 0;
    for(int i=0;i<s->n;i++){
      if(s->p[i].ativo && s->p[i].espera==NENHUM){
        printf("%c terminou\n",s->p[i].nome);
        liberar(s,i);
        qtd++;
        mudou = 1;
      }
    }
  }

  return qtd;
}

int main() {
  // nome, recurso que espera (o 0 é R1), trabalho em ms e ativo
  struct Sistema s = {
    {
      {'A',1,50,1},
      {'B',2,20,1},
      {'C',0,90,1},
      {'D',0,10,1},
      {'E',NENHUM,30,1}
    },
    5,
    {0,1,2,3,4},
    5
  };
  int encerrados, terminados;

  printf("Processo   Segura   Espera   CPU (ms)\n");
  for(int i=0;i<s.n;i++){
    printf("%-10c R%-7d ",s.p[i].nome,i+1);
    if(s.p[i].espera==NENHUM){
      printf("%-8s ","-");
    }else{
      printf("R%-7d ",s.p[i].espera+1);
    }
    printf("%d\n",s.p[i].trabalho);
  }

  encerrados = recuperar(&s);

  printf("\nSem deadlock, os outros continuam\n");
  terminados = terminar(&s);
  printf("\nTerminaram: %d, encerrados: %d\n",terminados,encerrados);

  return 0;
}
