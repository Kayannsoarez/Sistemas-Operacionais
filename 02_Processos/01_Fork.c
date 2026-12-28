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
  int speed = 10;
  pid_t child;

  printf("Antes do fork: processo %d, velocidade = %d\n",getpid(),speed);

  // Esvazia o printf, senão o filho copia o texto que ainda não saiu
  fflush(stdout);

  child = fork();
  if(child==-1){
    perror("fork");
    return 1;
  }

  if(child==0){
    speed = 50;
    printf("Filho: processo %d, meu pai é %d, velocidade = %d\n",getpid(),getppid(),speed);
    return 0;
  }

  // Espera o filho terminar
  waitpid(child,NULL,0);
  printf("Pai: processo %d, meu filho foi %d, velocidade = %d\n",getpid(),child,speed);

  return 0;
}
