/* Escalonamento de processos
   Quando vários processos estão prontos, o escalonador escolhe quem usa a CPU.
   - FCFS: quem chegou primeiro, até terminar.
   - SJF: o mais curto, até terminar. Tem a menor espera média quando todos chegam
     juntos, mas é preciso saber a duração antes.
   - Round Robin: cada um usa a CPU por um tempo fixo (quantum) e volta para o fim
     da fila. Todos começam a ser atendidos cedo.
   - Prioridade: o de menor numero, e ele toma a CPU de quem estiver usando.

   Medidas de cada processo:
   - retorno: da chegada até terminar
   - espera: tempo parado na fila, que é retorno - duração
   - resposta: da chegada até usar a CPU pela primeira vez

   O custo de trocar de processo não entra na conta. Na pratica, um quantum muito
   pequeno gasta tempo demais só trocando.
*/
#include <stdio.h>

#define MAX 10
#define MAX_TEMPO 1000
#define QUANTUM 2

enum Politica {FCFS, SJF, ROUND_ROBIN, PRIORIDADE};

struct Processo {
  char nome;
  int chegada;
  int duracao;
  int prioridade;
  int restante;
  int inicio;
  int fim;
};

// Posição na fila de quem deve usar a CPU. Se empatar, fica o que está na frente
int escolher(struct Processo p[], int fila[], int qtd, enum Politica politica){
  int melhor = 0;

  for(int i=1;i<qtd;i++){
    if(politica==SJF && p[fila[i]].duracao<p[fila[melhor]].duracao){
      melhor = i;
    }
    if(politica==PRIORIDADE && p[fila[i]].prioridade<p[fila[melhor]].prioridade){
      melhor = i;
    }
  }

  return melhor;
}

/* Simula de 1 em 1 ms. linha recebe quem usou a CPU em cada ms, com '-' se ficou
   parada. Retorna o tempo total, que precisa ser menor que MAX_TEMPO
*/
int simular(struct Processo p[], int n, enum Politica politica, char linha[]){
  int fila[MAX], qtd = 0, atual = -1, usado = 0, terminados = 0, tempo = 0, pos;

  for(int i=0;i<n;i++){
    p[i].restante = p[i].duracao;
    p[i].inicio = -1;
  }

  while(terminados<n){

    // Quem chega agora entra no fim da fila
    for(int i=0;i<n;i++){
      if(p[i].chegada==tempo){
        fila[qtd] = i;
        qtd++;
      }
    }

    // Vê se o processo atual precisa largar a CPU
    if(atual!=-1 && qtd>0){
      pos = escolher(p,fila,qtd,politica);
      if((politica==ROUND_ROBIN && usado==QUANTUM) ||
         (politica==PRIORIDADE && p[fila[pos]].prioridade<p[atual].prioridade)){
        fila[qtd] = atual;
        qtd++;
        atual = -1;
      }
    }

    // CPU livre: tira o proximo da fila
    if(atual==-1 && qtd>0){
      pos = escolher(p,fila,qtd,politica);
      atual = fila[pos];
      for(int i=pos;i<qtd-1;i++){
        fila[i] = fila[i+1];
      }
      qtd--;
      usado = 0;
      if(p[atual].inicio==-1){
        p[atual].inicio = tempo;
      }
    }

    // Passa 1 ms
    if(atual==-1){
      linha[tempo] = '-';
      tempo++;
    }else{
      linha[tempo] = p[atual].nome;
      tempo++;
      p[atual].restante--;

      // Sem ninguém na fila, o quantum recomeça
      usado++;
      if(usado>QUANTUM){
        usado = 1;
      }

      if(p[atual].restante==0){
        p[atual].fim = tempo;
        atual = -1;
        terminados++;
      }
    }
  }
  linha[tempo] = '\0';

  return tempo;
}

void mostrar(char *nome, struct Processo p[], int n, enum Politica politica){
  char linha[MAX_TEMPO];
  double retorno = 0, espera = 0, resposta = 0;

  simular(p,n,politica,linha);
  for(int i=0;i<n;i++){
    retorno = retorno+p[i].fim-p[i].chegada;
    espera = espera+p[i].fim-p[i].chegada-p[i].duracao;
    resposta = resposta+p[i].inicio-p[i].chegada;
  }

  printf("%-12s %-22s %7.1f %8.1f %10.1f\n",nome,linha,retorno/n,espera/n,resposta/n);
}

int main() {
  // nome, chegada, duração e prioridade. O resto é preenchido na simulação
  struct Processo p[4] = {
    {'A',0,8,3,0,0,0},
    {'B',1,4,1,0,0,0},
    {'C',2,2,4,0,0,0},
    {'D',3,6,2,0,0,0}
  };

  printf("Processo   Chegada   Duração   Prioridade\n");
  for(int i=0;i<4;i++){
    printf("%-8c %9d %9d %12d\n",p[i].nome,p[i].chegada,p[i].duracao,p[i].prioridade);
  }

  printf("\nCada letra é 1 ms de CPU. As medidas são as médias em ms\n\n");
  printf("%-12s %-22s %7s %8s %10s\n","Politica","Linha do tempo","Retorno","Espera","Resposta");
  mostrar("FCFS",p,4,FCFS);
  mostrar("SJF",p,4,SJF);
  mostrar("Round Robin",p,4,ROUND_ROBIN);
  mostrar("Prioridade",p,4,PRIORIDADE);

  return 0;
}
