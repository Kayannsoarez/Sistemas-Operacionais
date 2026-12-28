/* Controle de acesso
   O sistema confere quem pode ler (r), escrever (w) e executar (x) cada arquivo.

   Permissões do Unix: três grupos de 3 bits, para o dono, o grupo e os outros. Em 640,
   o dono tem 6 (ler + escrever), o grupo tem 4 (ler) e os outros não têm nada.

   Lista de acesso (ACL): resolve o caso em que uma pessoa precisa de uma permissão
   diferente, sem criar um grupo só para ela. Cada item é um usuario e o que ele pode.

   Só o primeiro caso que servir é usado, nesta ordem: dono, lista, grupo e outros. Por
   isso um dono sem permissão não entra, mesmo que o grupo dele possa.
   O administrador (root) lê e escreve em tudo, mas só executa se alguém puder executar.
*/
#include <stdio.h>
#include <string.h>

#define READ 4
#define WRITE 2
#define EXECUTE 1
#define MAX_ACL 4

struct User {
  char *name;
  char *group;
};

struct AclEntry {
  char *user;
  int permission;
};

struct File {
  char *name;
  char *owner;
  char *group;
  // Em octal: 0640 são os três numeros 6, 4 e 0
  int mode;
  struct AclEntry acl[MAX_ACL];
  int acl_count;
};

// Retorna a soma do que o usuario pode fazer no arquivo
int get_permissions(struct User *u, struct File *a){
  int can_execute = a->mode & 0111;

  if(strcmp(u->name,"root")==0){
    for(int i=0;i<a->acl_count;i++){
      can_execute = can_execute | (a->acl[i].permission & EXECUTE);
    }
    if(can_execute){
      return READ|WRITE|EXECUTE;
    }
    return READ|WRITE;
  }

  if(strcmp(u->name,a->owner)==0){
    return (a->mode>>6) & 7;
  }

  for(int i=0;i<a->acl_count;i++){
    if(strcmp(u->name,a->acl[i].user)==0){
      return a->acl[i].permission;
    }
  }

  if(strcmp(u->group,a->group)==0){
    return (a->mode>>3) & 7;
  }

  return a->mode & 7;
}

// Retorna 1 se puder fazer tudo o que foi pedido
int can_access(struct User *u, struct File *a, int access){
  return (get_permissions(u,a) & access)==access;
}

void print_permission(int permission){
  char text[4] = "---";

  if(permission & READ){
    text[0] = 'r';
  }
  if(permission & WRITE){
    text[1] = 'w';
  }
  if(permission & EXECUTE){
    text[2] = 'x';
  }
  printf("%-10s",text);
}

void try_access(struct User *u, struct File *a, int access, char *action){

  printf("%s quer %s %s: ",u->name,action,a->name);
  if(can_access(u,a,access)){
    printf("permitido\n");
  }else{
    printf("negado\n");
  }
}

int main() {
  struct User users[4] = {
    {"ana","robotica"},{"bruno","robotica"},{"carla","visita"},{"root","root"}
  };
  struct File files[4] = {
    {"mapa.txt","ana","robotica",0640,{{NULL,0}},0},
    {"mover.sh","ana","robotica",0750,{{"carla",READ|EXECUTE}},1},
    {"aviso.txt","bruno","robotica",0664,{{NULL,0}},0},
    {"prova.txt","bruno","robotica",0040,{{NULL,0}},0}
  };

  printf("Arquivo      Dono    Grupo      Modo   Lista de acesso\n");
  for(int i=0;i<4;i++){
    printf("%-12s %-7s %-10s %03o    ",files[i].name,files[i].owner,files[i].group,files[i].mode);
    for(int j=0;j<files[i].acl_count;j++){
      printf("%s ",files[i].acl[j].user);
      print_permission(files[i].acl[j].permission);
    }
    printf("\n");
  }

  printf("\nO que cada um pode fazer\n%-12s ","");
  for(int u=0;u<4;u++){
    printf("%-10s",users[u].name);
  }
  printf("\n");
  for(int i=0;i<4;i++){
    printf("%-12s ",files[i].name);
    for(int u=0;u<4;u++){
      print_permission(get_permissions(&users[u],&files[i]));
    }
    printf("\n");
  }

  printf("\n");
  try_access(&users[1],&files[0],WRITE,"escrever em");
  try_access(&users[2],&files[1],EXECUTE,"executar");
  try_access(&users[1],&files[3],READ,"ler");
  printf("O bruno é o dono, e o dono não tem permissão. A do grupo não conta para ele\n");

  return 0;
}
