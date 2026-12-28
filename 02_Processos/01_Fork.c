/* Criação de processo
   Um processo é um programa em execução. O fork cria uma copia do processo atual.
   Os dois continuam na linha seguinte, e só muda o valor que o fork retorna:
   - no filho, retorna 0
   - no pai, retorna o numero do filho
   - se der errado, retorna -1

   Cada um tem a sua memória. Se o filho muda uma variavel, a do pai não muda.
*/
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int velocidade = 10;
  pid_t filho;

  printf("Antes do fork: processo %d, velocidade = %d\n",getpid(),velocidade);

  // Esvazia o printf, senão o filho copia o texto que ainda não saiu
  fflush(stdout);

  filho = fork();
  if(filho==-1){
    perror("fork");
    return 1;
  }

  if(filho==0){
    velocidade = 50;
    printf("Filho: processo %d, meu pai é %d, velocidade = %d\n",getpid(),getppid(),velocidade);
    return 0;
  }

  // Espera o filho terminar
  waitpid(filho,NULL,0);
  printf("Pai: processo %d, meu filho foi %d, velocidade = %d\n",getpid(),filho,velocidade);

  return 0;
}
