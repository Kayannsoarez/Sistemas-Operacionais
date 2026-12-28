/* Estados de um processo
   - Pronto: pode executar, mas espera a vez na CPU.
   - Executando: está usando a CPU.
   - Bloqueado: espera alguma coisa, como um dado que ainda não chegou.

   Aqui o pai coloca o filho em cada situação e lê o estado em /proc. As letras do
   Linux são:
   R = pronto ou executando (ele não separa os dois)
   S = bloqueado
   T = parado por um sinal
   Z = zumbi: já terminou, mas o pai ainda não leu o código de saída
*/
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// Retorna a letra do estado ou '?' se o processo não existir mais
char lerEstado(pid_t processo){
  char caminho[64], linha[512], *fim;
  char estado = '?';
  FILE *arquivo;

  snprintf(caminho,sizeof(caminho),"/proc/%d/stat",processo);
  arquivo = fopen(caminho,"r");
  if(arquivo==NULL){
    return '?';
  }

  // A linha é "numero (nome) estado ...". O nome pode ter espaços
  if(fgets(linha,sizeof(linha),arquivo)!=NULL){
    fim = strrchr(linha,')');
    if(fim!=NULL){
      sscanf(fim+1," %c",&estado);
    }
  }
  fclose(arquivo);

  return estado;
}

// A mudança não é imediata, então espera até 2 segundos pelo estado
void mostrarEstado(pid_t processo, char esperado, char *situacao){
  char estado = lerEstado(processo);

  for(int i=0;i<200 && estado!=esperado;i++){
    usleep(10000);
    estado = lerEstado(processo);
  }
  printf("%c   %s\n",estado,situacao);
}

int main() {
  int canal[2];
  char letra = 'x';
  pid_t filho;

  if(pipe(canal)==-1){
    perror("pipe");
    return 1;
  }

  filho = fork();
  if(filho==-1){
    perror("fork");
    return 1;
  }

  if(filho==0){
    close(canal[1]);

    // Fica bloqueado até o pai mandar uma letra
    if(read(canal[0],&letra,1)!=1){
      _exit(1);
    }

    // Depois só usa a CPU, até ser encerrado
    while(1){
    }
  }

  close(canal[0]);

  printf("Estado do filho\n");
  mostrarEstado(filho,'S',"bloqueado, esperando um dado do pai");

  if(write(canal[1],&letra,1)!=1){
    perror("write");
  }
  mostrarEstado(filho,'R',"o dado chegou, está usando a CPU");

  kill(filho,SIGSTOP);
  mostrarEstado(filho,'T',"parado com SIGSTOP");

  kill(filho,SIGCONT);
  mostrarEstado(filho,'R',"continuou com SIGCONT");

  kill(filho,SIGKILL);
  mostrarEstado(filho,'Z',"encerrado, mas o pai ainda não chamou o waitpid");

  waitpid(filho,NULL,0);
  mostrarEstado(filho,'?',"depois do waitpid, não existe mais");

  close(canal[1]);

  return 0;
}
