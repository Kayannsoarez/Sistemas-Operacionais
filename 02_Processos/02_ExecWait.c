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

// comando[0] é o programa, e o vetor precisa terminar em NULL
void executar(char *comando[]){
  int estado;
  pid_t filho;

  printf("Executando:");
  for(int i=0;comando[i]!=NULL;i++){
    printf(" %s",comando[i]);
  }
  printf("\n");
  fflush(stdout);

  filho = fork();
  if(filho==-1){
    perror("fork");
    return;
  }

  if(filho==0){
    execvp(comando[0],comando);

    // Só chega aqui se o exec falhar. 127 é o código que o terminal usa
    perror(comando[0]);
    _exit(127);
  }

  if(waitpid(filho,&estado,0)==-1){
    perror("waitpid");
    return;
  }

  if(WIFEXITED(estado)){
    printf("-> terminou com o código %d\n\n",WEXITSTATUS(estado));
  }else if(WIFSIGNALED(estado)){
    printf("-> foi encerrado pelo sinal %d\n\n",WTERMSIG(estado));
  }
}

int main() {
  char *ok[] = {"echo","motor","ligado",NULL};
  char *erro[] = {"ls","pasta_que_nao_existe",NULL};
  char *inexistente[] = {"programa_que_nao_existe",NULL};
  char *encerrado[] = {"sh","-c","kill -9 $$",NULL};

  executar(ok);
  executar(erro);
  executar(inexistente);
  executar(encerrado);

  return 0;
}
