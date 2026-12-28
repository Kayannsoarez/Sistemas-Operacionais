#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "disk.h"

int disk = -1;

int disk_create(char *path){

  disk = open(path,O_RDWR|O_CREAT|O_TRUNC,0644);
  if(disk==-1){
    return -1;
  }

  // Deixa o arquivo com o tamanho do disco, cheio de zeros
  if(ftruncate(disk,BLOCK_SIZE*BLOCK_COUNT)==-1){
    disk_close();
    return -1;
  }
  return 0;
}

int disk_open(char *path){
  struct stat info;

  disk = open(path,O_RDWR);
  if(disk==-1){
    return -1;
  }
  if(fstat(disk,&info)==-1 || info.st_size!=BLOCK_SIZE*BLOCK_COUNT){
    disk_close();
    return -1;
  }
  return 0;
}

void disk_close(){

  if(disk!=-1){
    close(disk);
    disk = -1;
  }
}

int read_block(int number, void *data){

  if(number<0 || number>=BLOCK_COUNT){
    return -1;
  }
  if(pread(disk,data,BLOCK_SIZE,(off_t)number*BLOCK_SIZE)!=BLOCK_SIZE){
    return -1;
  }
  return 0;
}

int write_block(int number, void *data){

  if(number<0 || number>=BLOCK_COUNT){
    return -1;
  }
  if(pwrite(disk,data,BLOCK_SIZE,(off_t)number*BLOCK_SIZE)!=BLOCK_SIZE){
    return -1;
  }
  return 0;
}
