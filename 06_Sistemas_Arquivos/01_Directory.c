/* Diretorio
   Um diretorio é uma lista de nomes, e cada nome aponta para um i-node. O i-node guarda
   o resto: tipo, permissões, dono, tamanho, data e onde estão os blocos. O nome não fica
   nele, por isso dois nomes podem apontar para o mesmo arquivo.

   Este programa é um "ls -l" simples. Sem argumento, mostra a pasta atual:
   ./directory /etc
   Os bits especiais, como o t da pasta /tmp, não aparecem.
*/
#include <dirent.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define PATH_SIZE 4096

// A primeira letra é o tipo, e as outras 9 são as permissões do dono, grupo e outros
void format_permissions(mode_t mode, char text[]){
  char letters[] = "rwxrwxrwx";

  if(S_ISDIR(mode)){
    text[0] = 'd';
  }else if(S_ISLNK(mode)){
    text[0] = 'l';
  }else if(S_ISREG(mode)){
    text[0] = '-';
  }else{
    // Dispositivo, pipe ou socket
    text[0] = '?';
  }

  // Cada permissão é um bit, do dono (bit 8) até os outros (bit 0)
  for(int i=0;i<9;i++){
    if(mode & (1<<(8-i))){
      text[i+1] = letters[i];
    }else{
      text[i+1] = '-';
    }
  }
  text[10] = '\0';
}

// Retorna 0 se der certo
int print_file(char *directory, char *name){
  char path[PATH_SIZE], permissions[11], date[20], target[PATH_SIZE];
  struct stat info;
  struct passwd *owner;
  ssize_t length;

  if(snprintf(path,sizeof(path),"%s/%s",directory,name)>=(int)sizeof(path)){
    printf("Error: Caminho muito grande\n");
    return 1;
  }

  // O lstat lê o i-node. Em um atalho, lê o dele, e não o do arquivo que ele aponta
  if(lstat(path,&info)==-1){
    perror(path);
    return 1;
  }

  format_permissions(info.st_mode,permissions);
  strftime(date,sizeof(date),"%d/%m/%Y %H:%M",localtime(&info.st_mtime));
  printf("%20lu  %s %5lu  ",(unsigned long)info.st_ino,permissions,(unsigned long)info.st_nlink);

  // O i-node só guarda o numero do dono. O nome vem de outro lugar
  owner = getpwuid(info.st_uid);
  if(owner!=NULL){
    printf("%-10s",owner->pw_name);
  }else{
    printf("%-10u",(unsigned int)info.st_uid);
  }
  printf(" %10lld  %s  %s",(long long)info.st_size,date,name);

  if(S_ISLNK(info.st_mode)){
    length = readlink(path,target,sizeof(target)-1);
    if(length!=-1){
      target[length] = '\0';
      printf(" -> %s",target);
    }
  }
  printf("\n");

  return 0;
}

int main(int argc, char *argv[]) {
  char *directory = ".";
  struct dirent **entries;
  int count, errors = 0;

  if(argc>1){
    directory = argv[1];
  }

  // Lê todos os nomes, já em ordem alfabetica
  count = scandir(directory,&entries,NULL,alphasort);
  if(count==-1){
    perror(directory);
    return 1;
  }

  printf("Pasta: %s\n\n",directory);
  printf("              I-node  Permissões Nomes  Dono          Tamanho  Modificado        Nome\n");
  for(int i=0;i<count;i++){
    errors = errors+print_file(directory,entries[i]->d_name);
    free(entries[i]);
  }
  free(entries);

  if(errors>0){
    return 1;
  }
  return 0;
}
