/* Lab 1 - Mini shell
   O shell é um programa comum, que repete: lê uma linha, separa em partes, cria um
   processo para cada comando e espera terminar.

   O que ele aceita:
   ls -l /etc                 programa com argumentos
   ls | sort | wc -l          a saída de um vira a entrada do outro
   sort < a.txt > b.txt       entrada e saída em arquivos (>> escreve no fim)
   sleep 5 &                  não espera terminar
   echo "a  b"                aspas simples ou duplas
   cd pasta, exit             comandos do proprio shell

   O Ctrl+C encerra o programa que está rodando, mas não o shell.
   Não tem variaveis ($HOME), * nos nomes de arquivos nem 2> para a saída de erro.
*/
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "executor.h"
#include "parser.h"

void print_prompt(){
  char directory[MAX_LINE];

  if(getcwd(directory,sizeof(directory))==NULL){
    strcpy(directory,"?");
  }
  printf("%s$ ",directory);
}

// Retorna 0 quando a entrada acabar. Linhas grandes demais são ignoradas
int read_line(char line[]){
  int c;

  if(fgets(line,MAX_LINE,stdin)==NULL){
    return 0;
  }

  if(strchr(line,'\n')==NULL && !feof(stdin)){
    c = getchar();
    if(c!=EOF){
      while(c!='\n' && c!=EOF){
        c = getchar();
      }
      printf("Error: A linha é grande demais\n");
      line[0] = '\0';
    }
  }

  return 1;
}

int main() {
  static struct Pipeline pipeline;
  char line[MAX_LINE];
  // Só mostra o prompt se tiver alguém digitando
  int interactive = isatty(0), running = 1;

  signal(SIGINT,SIG_IGN);

  while(running){
    check_background();
    if(interactive){
      print_prompt();
    }
    fflush(stdout);

    if(!read_line(line)){
      break;
    }
    if(parse_line(line,&pipeline)==1){
      // Esvazia o printf, senão os filhos copiam o que ainda não saiu
      fflush(stdout);
      running = run_pipeline(&pipeline);
    }
  }

  if(interactive){
    printf("\n");
  }
  return 0;
}
