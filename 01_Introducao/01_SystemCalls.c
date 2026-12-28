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

double now_ms(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

int main() {
  char *text = "Escrito com write\n";
  int file;
  double start;
  FILE *output;

  // 1 é a saída padrão, que normalmente é a tela
  if(write(1,text,strlen(text))==-1){
    perror("write");
    return 1;
  }
  printf("Escrito com printf\n");

  // Quando dá errado, a chamada retorna -1 e o motivo fica em errno
  file = open("nao_existe.txt",O_RDONLY);
  if(file==-1){
    printf("\nAbrindo um arquivo que não existe: erro %d (%s)\n",errno,strerror(errno));
  }else{
    close(file);
  }

  // O /dev/null descarta tudo, então só sobra o custo das chamadas
  printf("\nEscrevendo %d letras, uma de cada vez\n",TOTAL);
  file = open("/dev/null",O_WRONLY);
  output = fopen("/dev/null","w");
  if(file==-1 || output==NULL){
    perror("/dev/null");
    return 1;
  }

  start = now_ms();
  for(int i=0;i<TOTAL;i++){
    if(write(file,"a",1)==-1){
      perror("write");
      return 1;
    }
  }
  printf("write: %.1f ms, uma chamada para cada letra\n",now_ms()-start);

  start = now_ms();
  for(int i=0;i<TOTAL;i++){
    fputc('a',output);
  }
  fflush(output);
  printf("fputc: %.1f ms, junta as letras antes de chamar o sistema\n",now_ms()-start);

  close(file);
  fclose(output);

  return 0;
}
