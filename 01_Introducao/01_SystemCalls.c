/* Chamadas de sistema
   Um programa comum não acessa a tela nem o disco direto. Ele pede ao sistema
   operacional, com uma chamada de sistema. O write é uma chamada de sistema.
   O printf é uma função da linguagem C: guarda o texto na memória e só chama o
   write quando precisa.

   Cada chamada tem um custo, porque a CPU sai do programa, entra no sistema e
   depois volta. Por isso é melhor juntar os dados e fazer poucas chamadas.
*/
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TOTAL 1000000

double agora(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

int main() {
  char *texto = "Escrito com write\n";
  int arquivo;
  double inicio;
  FILE *saida;

  // 1 é a saída padrão, que normalmente é a tela
  if(write(1,texto,strlen(texto))==-1){
    perror("write");
    return 1;
  }
  printf("Escrito com printf\n");

  // Quando dá errado, a chamada retorna -1 e o motivo fica em errno
  arquivo = open("nao_existe.txt",O_RDONLY);
  if(arquivo==-1){
    printf("\nAbrindo um arquivo que não existe: erro %d (%s)\n",errno,strerror(errno));
  }else{
    close(arquivo);
  }

  // O /dev/null descarta tudo, então só sobra o custo das chamadas
  printf("\nEscrevendo %d letras, uma de cada vez\n",TOTAL);
  arquivo = open("/dev/null",O_WRONLY);
  saida = fopen("/dev/null","w");
  if(arquivo==-1 || saida==NULL){
    perror("/dev/null");
    return 1;
  }

  inicio = agora();
  for(int i=0;i<TOTAL;i++){
    if(write(arquivo,"a",1)==-1){
      perror("write");
      return 1;
    }
  }
  printf("write: %.1f ms, uma chamada para cada letra\n",agora()-inicio);

  inicio = agora();
  for(int i=0;i<TOTAL;i++){
    fputc('a',saida);
  }
  fflush(saida);
  printf("fputc: %.1f ms, junta as letras antes de chamar o sistema\n",agora()-inicio);

  close(arquivo);
  fclose(saida);

  return 0;
}
