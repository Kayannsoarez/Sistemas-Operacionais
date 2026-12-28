/* Lab 4 - Mini sistema de arquivos
   Um arquivo comum (disco.img) faz o papel de um disco de 512 KB. O programa organiza os
   blocos dele em arquivos e pastas, como um sistema de arquivos de verdade. O conteudo
   continua lá quando o programa fecha.

   São três camadas, e cada uma só usa a de baixo:
   main.c   comandos digitados
   fs.c     arquivos, pastas, i-nodes e mapa de blocos livres
   disk.c   leitura e escrita de blocos

   Se o programa for encerrado no meio de uma escrita, o disco pode ficar errado. Os
   sistemas de verdade evitam isso com um journal, que anota a mudança antes de fazer.
*/
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "fs.h"

#define MAX_LINE 1024

void print_help(){
  printf("ls [pasta]               mostra tipo, i-node, tamanho e nome\n");
  printf("mkdir pasta              cria uma pasta\n");
  printf("write arquivo texto      cria ou troca o conteudo\n");
  printf("cat arquivo              mostra o conteudo\n");
  printf("rm caminho               apaga um arquivo ou uma pasta vazia\n");
  printf("import real arquivo      copia do Linux para o disco\n");
  printf("export arquivo real      copia do disco para o Linux\n");
  printf("info                     mostra o espaço livre\n");
  printf("format                   apaga tudo\n");
  printf("exit                     sai\n");
}

void show_error(int code){

  if(code<0){
    printf("Error: %s\n",fs_error(code));
  }
}

void import_file(char *real, char *path){
  static char data[MAX_FILE_SIZE+1];
  FILE *file = fopen(real,"rb");
  int size;

  if(file==NULL){
    perror(real);
    return;
  }

  // Tenta ler um byte a mais, para saber se passou do maximo
  size = fread(data,1,sizeof(data),file);
  if(ferror(file)){
    perror(real);
  }else{
    show_error(fs_write(path,data,size));
  }
  fclose(file);
}

void export_file(char *path, char *real){
  static char data[MAX_FILE_SIZE];
  FILE *file;
  int size, code = fs_read(path,data,&size);

  if(code<0){
    show_error(code);
    return;
  }
  file = fopen(real,"wb");
  if(file==NULL){
    perror(real);
    return;
  }
  if((int)fwrite(data,1,size,file)!=size){
    perror(real);
  }
  fclose(file);
}

void print_file(char *path){
  static char data[MAX_FILE_SIZE];
  int size, code = fs_read(path,data,&size);

  if(code<0){
    show_error(code);
    return;
  }
  fwrite(data,1,size,stdout);
  printf("\n");
}

void print_usage(){
  struct Usage usage;
  int code = fs_usage(&usage);

  if(code<0){
    show_error(code);
    return;
  }
  printf("Livre: %d de %d blocos (%d KB)\n",usage.free_blocks,usage.data_blocks,
         usage.free_blocks*BLOCK_SIZE/1024);
  printf("I-nodes livres: %d de %d\n",usage.free_inodes,INODE_COUNT);
}

// Retorna 0 se for para sair
int run_command(char *line, char *disk_path){
  char *command, *first, *second = NULL;

  // O segundo argumento é todo o resto da linha, para o texto poder ter espaços
  command = strtok(line," ");
  if(command==NULL){
    return 1;
  }
  first = strtok(NULL," ");
  if(first!=NULL){
    second = strtok(NULL,"");
  }

  if(strcmp(command,"exit")==0){
    return 0;
  }else if(strcmp(command,"help")==0){
    print_help();
  }else if(strcmp(command,"info")==0){
    print_usage();
  }else if(strcmp(command,"format")==0){
    fs_close();
    show_error(fs_format(disk_path));
  }else if(strcmp(command,"ls")==0){
    if(first==NULL){
      first = "/";
    }
    show_error(fs_list(first));
  }else if(strcmp(command,"mkdir")==0 && first!=NULL){
    show_error(fs_mkdir(first));
  }else if(strcmp(command,"cat")==0 && first!=NULL){
    print_file(first);
  }else if(strcmp(command,"rm")==0 && first!=NULL){
    show_error(fs_remove(first));
  }else if(strcmp(command,"write")==0 && second!=NULL){
    show_error(fs_write(first,second,strlen(second)));
  }else if(strcmp(command,"import")==0 && second!=NULL){
    import_file(first,second);
  }else if(strcmp(command,"export")==0 && second!=NULL){
    export_file(first,second);
  }else{
    printf("Error: Comando errado ou incompleto. Digite help\n");
  }

  return 1;
}

int main(int argc, char *argv[]) {
  char *disk_path = "disco.img";
  char line[MAX_LINE];
  // Só mostra o prompt se tiver alguém digitando
  int interactive = isatty(0), running = 1, code;

  if(argc>1){
    disk_path = argv[1];
  }

  // Nunca formata por cima de um arquivo que já existe
  if(access(disk_path,F_OK)==0){
    code = fs_open(disk_path);
  }else{
    printf("Criando o disco %s\n",disk_path);
    code = fs_format(disk_path);
  }
  if(code<0){
    printf("Error: %s: %s\n",disk_path,fs_error(code));
    return 1;
  }
  if(interactive){
    printf("Digite help para ver os comandos\n");
  }

  while(running){
    if(interactive){
      printf("disco> ");
      fflush(stdout);
    }
    if(fgets(line,sizeof(line),stdin)==NULL){
      break;
    }
    line[strcspn(line,"\r\n")] = '\0';
    running = run_command(line,disk_path);
  }

  fs_close();
  return 0;
}
