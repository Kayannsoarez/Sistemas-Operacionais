/* Lab 2 - Jantar dos filosofos
   Cinco filosofos ficam em uma mesa redonda, com um garfo entre cada dois. Eles pensam
   e comem, e para comer cada um precisa dos dois garfos ao lado.

   - Ingenua: pega o da esquerda e depois o da direita. Se todos pegarem o da esquerda
     juntos, ninguem consegue o segundo, e todos esperam para sempre.
   - Ordem: pega sempre o garfo de menor numero primeiro. Não trava, mas alguns seguram
     um garfo sem poder comer.
   - Monitor: só pega os garfos se os dois estiverem livres. Não segura garfo à toa.
     Ainda pode acontecer inanição, se os dois vizinhos se revezarem para comer.

   Com 5 garfos, no maximo 2 comem ao mesmo tempo.
*/
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "dinner.h"

void print_result(char *name, struct Result r){

  printf("%-10s %5d de %d %8d %11d ",name,r.meals,PHILOSOPHERS*MEALS,r.max_eating,r.conflicts);
  if(r.deadlock){
    printf("%12s %12s   travou\n","-","-");
  }else{
    printf("%12.2f %12.0f   terminou\n",r.average_wait,r.elapsed);
  }
}

int main() {
  char *names[3] = {"Ingenua","Ordem","Monitor"};
  pid_t child;

  printf("%d filosofos, com %d refeições para cada um\n\n",PHILOSOPHERS,MEALS);
  printf("Forma       Refeições   Juntos   Conflitos  Espera (ms)   Total (ms)   Fim\n");
  fflush(stdout);

  // Um processo para cada jantar, porque o primeiro pode deixar as threads presas
  for(int s=NAIVE;s<=MONITOR;s++){
    child = fork();
    if(child==-1){
      perror("fork");
      return 1;
    }
    if(child==0){
      print_result(names[s],run_dinner(s));
      fflush(stdout);
      _exit(0);
    }
    waitpid(child,NULL,0);
  }

  return 0;
}
