/* Troca de mensagens com pipe
   O pipe é um canal de um sentido só: o que entra em canal[1] sai em canal[0], na
   mesma ordem. Para conversar nos dois sentidos são usados dois.

   O pai manda leituras de um sensor de distancia, e o filho responde se o robô
   deve andar ou parar. O read bloqueia até chegar uma mensagem, então os dois
   processos se sincronizam sem precisar de mais nada.

   Cada processo fecha as pontas que não usa. O read só avisa que acabou quando
   todas as pontas de escrita estão fechadas.
*/
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#define COUNT 5

struct Reading {
  int number;
  int distance;
};

struct Command {
  int number;
  int stop;
};

// Processo filho: recebe leituras até o canal fechar
void control(int input, int output){
  struct Reading reading;
  struct Command command;

  while(read(input,&reading,sizeof(reading))==sizeof(reading)){
    command.number = reading.number;
    command.stop = reading.distance<20;
    if(write(output,&command,sizeof(command))!=sizeof(command)){
      return;
    }
  }
}

int main() {
  int to_child[2], to_parent[2];
  int distances[COUNT] = {80,45,15,8,60};
  struct Reading reading;
  struct Command command;
  pid_t child;

  if(pipe(to_child)==-1 || pipe(to_parent)==-1){
    perror("pipe");
    return 1;
  }

  child = fork();
  if(child==-1){
    perror("fork");
    return 1;
  }

  if(child==0){
    close(to_child[1]);
    close(to_parent[0]);
    control(to_child[0],to_parent[1]);
    _exit(0);
  }

  close(to_child[0]);
  close(to_parent[1]);

  for(int i=0;i<COUNT;i++){
    reading.number = i+1;
    reading.distance = distances[i];
    if(write(to_child[1],&reading,sizeof(reading))!=sizeof(reading)){
      perror("write");
      return 1;
    }
    if(read(to_parent[0],&command,sizeof(command))!=sizeof(command)){
      printf("Error: O filho não respondeu\n");
      return 1;
    }

    printf("Leitura %d: %d cm -> ",command.number,reading.distance);
    if(command.stop){
      printf("parar\n");
    }else{
      printf("andar\n");
    }
  }

  // Fechar o canal faz o read do filho retornar 0, e ele termina
  close(to_child[1]);
  close(to_parent[0]);
  waitpid(child,NULL,0);

  return 0;
}
