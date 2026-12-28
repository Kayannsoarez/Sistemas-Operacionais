/* Informações do sistema
   O sistema operacional controla a CPU, a memória e os processos. No Linux, a
   pasta /proc mostra o que ele sabe. Os arquivos dela não estão no disco: o
   sistema monta o conteudo na hora da leitura.
*/
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>

// Procura uma linha como "MemTotal: 8000000 kB". Retorna -1 se não encontrar
long lerMemoria(char *campo){
  char linha[256];
  long valor = -1;
  FILE *arquivo = fopen("/proc/meminfo","r");

  if(arquivo==NULL){
    return -1;
  }

  while(fgets(linha,sizeof(linha),arquivo)!=NULL){
    if(strncmp(linha,campo,strlen(campo))==0){
      sscanf(linha+strlen(campo),"%ld",&valor);
      break;
    }
  }
  fclose(arquivo);

  return valor;
}

// Cada processo tem uma pasta em /proc, e o nome dela é o numero do processo
int contarProcessos(){
  int qtd = 0;
  struct dirent *item;
  DIR *pasta = opendir("/proc");

  if(pasta==NULL){
    return -1;
  }

  while((item = readdir(pasta))!=NULL){
    if(isdigit((unsigned char)item->d_name[0])){
      qtd++;
    }
  }
  closedir(pasta);

  return qtd;
}

int main() {
  struct utsname sistema;
  double segundos;
  long total, livre;
  int minutos;
  FILE *arquivo;

  if(uname(&sistema)==-1){
    perror("uname");
    return 1;
  }
  printf("Sistema: %s %s\n",sistema.sysname,sistema.release);
  printf("Arquitetura: %s\n",sistema.machine);
  printf("CPUs disponiveis: %ld\n",sysconf(_SC_NPROCESSORS_ONLN));
  printf("Tamanho da pagina de memória: %ld bytes\n",sysconf(_SC_PAGESIZE));

  total = lerMemoria("MemTotal:");
  livre = lerMemoria("MemAvailable:");
  if(total==-1 || livre==-1){
    printf("Error: Não foi possivel ler /proc/meminfo\n");
    return 1;
  }
  printf("Memória: %ld MB, com %ld MB disponiveis\n",total/1024,livre/1024);

  arquivo = fopen("/proc/uptime","r");
  if(arquivo==NULL || fscanf(arquivo,"%lf",&segundos)!=1){
    printf("Error: Não foi possivel ler /proc/uptime\n");
    return 1;
  }
  fclose(arquivo);
  minutos = segundos/60;
  printf("Ligado há: %d h e %d min\n",minutos/60,minutos%60);

  printf("Processos: %d\n",contarProcessos());

  return 0;
}
