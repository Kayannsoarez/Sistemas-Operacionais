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
char read_state(pid_t process){
  char path[64], line[512], *end;
  char state = '?';
  FILE *file;

  snprintf(path,sizeof(path),"/proc/%d/stat",process);
  file = fopen(path,"r");
  if(file==NULL){
    return '?';
  }

  // A linha é "numero (nome) estado ...". O nome pode ter espaços
  if(fgets(line,sizeof(line),file)!=NULL){
    end = strrchr(line,')');
    if(end!=NULL){
      sscanf(end+1," %c",&state);
    }
  }
  fclose(file);

  return state;
}

// A mudança não é imediata, então espera até 2 segundos pelo estado
void print_state(pid_t process, char expected, char *description){
  char state = read_state(process);

  for(int i=0;i<200 && state!=expected;i++){
    usleep(10000);
    state = read_state(process);
  }
  printf("%c   %s\n",state,description);
}

int main() {
  int channel[2];
  char letter = 'x';
  pid_t child;

  if(pipe(channel)==-1){
    perror("pipe");
    return 1;
  }

  child = fork();
  if(child==-1){
    perror("fork");
    return 1;
  }

  if(child==0){
    close(channel[1]);

    // Fica bloqueado até o pai mandar uma letra
    if(read(channel[0],&letter,1)!=1){
      _exit(1);
    }

    // Depois só usa a CPU, até ser encerrado
    while(1){
    }
  }

  close(channel[0]);

  printf("Estado do filho\n");
  print_state(child,'S',"bloqueado, esperando um dado do pai");

  if(write(channel[1],&letter,1)!=1){
    perror("write");
  }
  print_state(child,'R',"o dado chegou, está usando a CPU");

  kill(child,SIGSTOP);
  print_state(child,'T',"parado com SIGSTOP");

  kill(child,SIGCONT);
  print_state(child,'R',"continuou com SIGCONT");

  kill(child,SIGKILL);
  print_state(child,'Z',"encerrado, mas o pai ainda não chamou o waitpid");

  waitpid(child,NULL,0);
  print_state(child,'?',"depois do waitpid, não existe mais");

  close(channel[1]);

  return 0;
}
