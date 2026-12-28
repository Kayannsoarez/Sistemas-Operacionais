#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "executor.h"

#define MAX_JOBS 32

// Comandos com & que ainda não terminaram. 0 é um lugar livre
pid_t jobs[MAX_JOBS];

// Troca a entrada (0) ou a saída (1) do processo pelo arquivo
void redirect(char *path, int flags, int target){
  int file = open(path,flags,0644);

  if(file==-1){
    perror(path);
    _exit(1);
  }
  dup2(file,target);
  close(file);
}

// Roda no processo filho e nunca retorna
void run_child(struct Command *command, int background){

  if(background){
    // Não recebe o Ctrl+C nem disputa o teclado com o shell
    if(command->input==NULL && isatty(0)){
      redirect("/dev/null",O_RDONLY,0);
    }
  }else{
    signal(SIGINT,SIG_DFL);
  }

  if(command->input!=NULL){
    redirect(command->input,O_RDONLY,0);
  }
  if(command->output!=NULL){
    if(command->append){
      redirect(command->output,O_WRONLY|O_CREAT|O_APPEND,1);
    }else{
      redirect(command->output,O_WRONLY|O_CREAT|O_TRUNC,1);
    }
  }

  execvp(command->args[0],command->args);

  // Só chega aqui se o exec falhar
  if(errno==ENOENT){
    fprintf(stderr,"%s: comando não encontrado\n",command->args[0]);
  }else{
    perror(command->args[0]);
  }
  _exit(127);
}

/* O cd precisa rodar no proprio shell. Se fosse em um filho, só o filho mudaria de
   pasta
*/
void change_directory(struct Command *command){
  char *path = command->args[1];

  if(command->arg_count>2){
    printf("Error: O cd recebe só uma pasta\n");
    return;
  }
  if(path==NULL){
    path = getenv("HOME");
  }
  if(path==NULL || chdir(path)==-1){
    perror("cd");
  }
}

void add_job(pid_t pid){

  printf("[%d] em segundo plano\n",pid);
  for(int i=0;i<MAX_JOBS;i++){
    if(jobs[i]==0){
      jobs[i] = pid;
      return;
    }
  }
}

void check_background(){
  pid_t pid;

  // Com WNOHANG o waitpid não espera. Também limpa os zumbis
  while((pid = waitpid(-1,NULL,WNOHANG))>0){
    for(int i=0;i<MAX_JOBS;i++){
      if(jobs[i]==pid){
        printf("[%d] terminou\n",pid);
        jobs[i] = 0;
      }
    }
  }
}

/* Cria um processo para cada comando
   O pipe liga a saída de um com a entrada do proximo:
   ls | sort | wc  ->  ls =pipe=> sort =pipe=> wc
*/
void run_programs(struct Pipeline *pipeline){
  pid_t children[MAX_COMMANDS];
  int channel[2], previous = -1, created = 0, last;

  for(int i=0;i<pipeline->count;i++){
    last = i==pipeline->count-1;

    if(!last && pipe(channel)==-1){
      perror("pipe");
      break;
    }

    children[i] = fork();
    if(children[i]==-1){
      perror("fork");
      if(!last){
        close(channel[0]);
        close(channel[1]);
      }
      break;
    }

    if(children[i]==0){
      if(previous!=-1){
        dup2(previous,0);
        close(previous);
      }
      if(!last){
        close(channel[0]);
        dup2(channel[1],1);
        close(channel[1]);
      }
      run_child(&pipeline->commands[i],pipeline->background);
    }
    created++;

    // O shell fecha as pontas dele, senão o proximo comando nunca veria o fim
    if(previous!=-1){
      close(previous);
      previous = -1;
    }
    if(!last){
      close(channel[1]);
      previous = channel[0];
    }
  }

  if(previous!=-1){
    close(previous);
  }

  if(pipeline->background && created==pipeline->count){
    add_job(children[created-1]);
    return;
  }
  for(int i=0;i<created;i++){
    waitpid(children[i],NULL,0);
  }
}

int run_pipeline(struct Pipeline *pipeline){
  struct Command *first = &pipeline->commands[0];

  if(pipeline->count==1){
    if(strcmp(first->args[0],"exit")==0){
      return 0;
    }
    if(strcmp(first->args[0],"cd")==0){
      change_directory(first);
      return 1;
    }
  }

  run_programs(pipeline);
  return 1;
}
