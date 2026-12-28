/* Memória compartilhada
   Depois do fork, cada processo tem a sua copia das variaveis. O mmap com
   MAP_SHARED pede ao sistema um pedaço de memória que os dois enxergam.

   É a comunicação mais rapida, porque nada é copiado de um para o outro. Mas o
   sistema não organiza o acesso. Aqui o pai só lê depois que o filho termina. Se
   os dois mexessem ao mesmo tempo, seria preciso um semaforo.
*/
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define QTD 5

int main() {
  int comum[QTD] = {0};
  int *compartilhado;
  pid_t filho;

  compartilhado = mmap(NULL,QTD*sizeof(int),PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
  if(compartilhado==MAP_FAILED){
    perror("mmap");
    return 1;
  }

  filho = fork();
  if(filho==-1){
    perror("fork");
    return 1;
  }

  // O filho escreve os mesmos valores nos dois vetores
  if(filho==0){
    for(int i=0;i<QTD;i++){
      comum[i] = (i+1)*10;
      compartilhado[i] = (i+1)*10;
    }
    _exit(0);
  }

  waitpid(filho,NULL,0);

  printf("O filho escreveu 10 20 30 40 50 nos dois vetores. O pai vê:\n");
  printf("Vetor comum:         ");
  for(int i=0;i<QTD;i++){
    printf("%d ",comum[i]);
  }
  printf("\nVetor compartilhado: ");
  for(int i=0;i<QTD;i++){
    printf("%d ",compartilhado[i]);
  }
  printf("\n");

  munmap(compartilhado,QTD*sizeof(int));

  return 0;
}
