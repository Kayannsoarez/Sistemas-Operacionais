/* Executar outro programa
   O exec troca o programa do processo atual por outro. Por isso o terminal usa
   dois passos: o fork cria um filho, e o filho vira o outro programa com o exec.
   O pai usa o waitpid para esperar e saber como o filho terminou.

   O código de saída 0 quer dizer que deu certo. Qualquer outro é um erro.
*/
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

// command[0] é o programa, e o vetor precisa terminar em NULL
void run_command(char *command[]){
  int status;
  pid_t child;

  printf("Executando:");
  for(int i=0;command[i]!=NULL;i++){
    printf(" %s",command[i]);
  }
  printf("\n");
  fflush(stdout);

  child = fork();
  if(child==-1){
    perror("fork");
    return;
  }

  if(child==0){
    execvp(command[0],command);

    // Só chega aqui se o exec falhar. 127 é o código que o terminal usa
    perror(command[0]);
    _exit(127);
  }

  if(waitpid(child,&status,0)==-1){
    perror("waitpid");
    return;
  }

  if(WIFEXITED(status)){
    printf("-> terminou com o código %d\n\n",WEXITSTATUS(status));
  }else if(WIFSIGNALED(status)){
    printf("-> foi encerrado pelo sinal %d\n\n",WTERMSIG(status));
  }
}

int main() {
  char *working[] = {"echo","motor","ligado",NULL};
  char *failing[] = {"ls","pasta_que_nao_existe",NULL};
  char *missing[] = {"programa_que_nao_existe",NULL};
  char *killed[] = {"sh","-c","kill -9 $$",NULL};

  run_command(working);
  run_command(failing);
  run_command(missing);
  run_command(killed);

  return 0;
}
