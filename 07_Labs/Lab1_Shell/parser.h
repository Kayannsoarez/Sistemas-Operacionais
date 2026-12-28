#ifndef PARSER_H
#define PARSER_H

#define MAX_LINE 1024
#define MAX_ARGS 32
#define MAX_COMMANDS 8

// Um programa com os argumentos. args termina em NULL
struct Command {
  char *args[MAX_ARGS+1];
  int arg_count;
  // Arquivos do < e do >, ou NULL se não tiver
  char *input;
  char *output;
  // 1 se for >>, que escreve no fim do arquivo
  int append;
};

// Comandos ligados por |
struct Pipeline {
  struct Command commands[MAX_COMMANDS];
  int count;
  // 1 se a linha termina com &
  int background;
  // Onde ficam as palavras. Cada uma pode precisar de um \0 a mais
  char text[2*MAX_LINE];
};

/* Separa a linha em comandos. A linha precisa ter menos de MAX_LINE letras
   Retorna 1 se tiver o que executar, 0 se estiver vazia e -1 se estiver errada
*/
int parse_line(char *line, struct Pipeline *pipeline);

#endif
