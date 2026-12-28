#include <stdio.h>
#include <string.h>

#include "parser.h"

enum TokenType {WORD, PIPE, INPUT, OUTPUT, APPEND, BACKGROUND, END, INVALID};

int is_space(char c){
  return c==' ' || c=='\t' || c=='\n' || c=='\r';
}

int is_operator(char c){
  return c=='|' || c=='<' || c=='>' || c=='&';
}

/* Lê a proxima parte da linha e avança *line
   Se for uma palavra, copia para *text, que avança também
*/
enum TokenType next_token(char **line, char **text){
  char quote = '\0';

  while(is_space(**line)){
    (*line)++;
  }

  switch(**line){
    case '\0':
      return END;
    case '|':
      (*line)++;
      return PIPE;
    case '<':
      (*line)++;
      return INPUT;
    case '&':
      (*line)++;
      return BACKGROUND;
    case '>':
      (*line)++;
      if(**line=='>'){
        (*line)++;
        return APPEND;
      }
      return OUTPUT;
  }

  // Dentro das aspas, espaços e operadores são letras comuns
  while(**line!='\0' && (quote!='\0' || (!is_space(**line) && !is_operator(**line)))){
    if(quote=='\0' && (**line=='"' || **line=='\'')){
      quote = **line;
    }else if(quote!='\0' && **line==quote){
      quote = '\0';
    }else{
      **text = **line;
      (*text)++;
    }
    (*line)++;
  }
  **text = '\0';
  (*text)++;

  if(quote!='\0'){
    printf("Error: Faltou fechar as aspas\n");
    return INVALID;
  }
  return WORD;
}

int parse_line(char *line, struct Pipeline *pipeline){
  char *text = pipeline->text, *word;
  struct Command *command = &pipeline->commands[0];
  enum TokenType type;

  memset(pipeline->commands,0,sizeof(pipeline->commands));
  pipeline->count = 1;
  pipeline->background = 0;

  while(1){
    word = text;
    type = next_token(&line,&text);

    if(type==INVALID){
      return -1;
    }
    if(type==END){
      break;
    }
    if(pipeline->background){
      printf("Error: O & só pode ficar no fim da linha\n");
      return -1;
    }

    if(type==WORD){
      if(command->arg_count==MAX_ARGS){
        printf("Error: O maximo é de %d argumentos\n",MAX_ARGS);
        return -1;
      }
      command->args[command->arg_count] = word;
      command->arg_count++;

    }else if(type==PIPE){
      if(command->arg_count==0){
        printf("Error: Falta um comando antes do |\n");
        return -1;
      }
      if(pipeline->count==MAX_COMMANDS){
        printf("Error: O maximo é de %d comandos\n",MAX_COMMANDS);
        return -1;
      }
      command = &pipeline->commands[pipeline->count];
      pipeline->count++;

    }else if(type==BACKGROUND){
      pipeline->background = 1;

    }else{
      // Depois de <, > ou >> vem o nome do arquivo
      word = text;
      if(next_token(&line,&text)!=WORD){
        printf("Error: Falta o nome do arquivo\n");
        return -1;
      }
      if(type==INPUT){
        command->input = word;
      }else{
        command->output = word;
        command->append = type==APPEND;
      }
    }
  }

  if(command->arg_count==0){
    if(pipeline->count==1 && !pipeline->background && command->input==NULL && command->output==NULL){
      return 0;
    }
    printf("Error: Falta um comando\n");
    return -1;
  }

  return 1;
}
