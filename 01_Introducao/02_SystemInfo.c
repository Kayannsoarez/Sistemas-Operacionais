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
long read_memory(char *field){
  char line[256];
  long value = -1;
  FILE *file = fopen("/proc/meminfo","r");

  if(file==NULL){
    return -1;
  }

  while(fgets(line,sizeof(line),file)!=NULL){
    if(strncmp(line,field,strlen(field))==0){
      sscanf(line+strlen(field),"%ld",&value);
      break;
    }
  }
  fclose(file);

  return value;
}

// Cada processo tem uma pasta em /proc, e o nome dela é o numero do processo
int count_processes(){
  int count = 0;
  struct dirent *entry;
  DIR *directory = opendir("/proc");

  if(directory==NULL){
    return -1;
  }

  while((entry = readdir(directory))!=NULL){
    if(isdigit((unsigned char)entry->d_name[0])){
      count++;
    }
  }
  closedir(directory);

  return count;
}

int main() {
  struct utsname system_info;
  double seconds;
  long total, available;
  int minutes;
  FILE *file;

  if(uname(&system_info)==-1){
    perror("uname");
    return 1;
  }
  printf("Sistema: %s %s\n",system_info.sysname,system_info.release);
  printf("Arquitetura: %s\n",system_info.machine);
  printf("CPUs disponiveis: %ld\n",sysconf(_SC_NPROCESSORS_ONLN));
  printf("Tamanho da pagina de memória: %ld bytes\n",sysconf(_SC_PAGESIZE));

  total = read_memory("MemTotal:");
  available = read_memory("MemAvailable:");
  if(total==-1 || available==-1){
    printf("Error: Não foi possivel ler /proc/meminfo\n");
    return 1;
  }
  printf("Memória: %ld MB, com %ld MB disponiveis\n",total/1024,available/1024);

  file = fopen("/proc/uptime","r");
  if(file==NULL || fscanf(file,"%lf",&seconds)!=1){
    printf("Error: Não foi possivel ler /proc/uptime\n");
    return 1;
  }
  fclose(file);
  minutes = seconds/60;
  printf("Ligado há: %d h e %d min\n",minutes/60,minutes%60);

  printf("Processos: %d\n",count_processes());

  return 0;
}
