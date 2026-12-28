#include <stdio.h>
#include <string.h>

#include "fs.h"

/* Organização do disco:
   bloco 0         superbloco, que identifica o disco
   bloco 1         mapa de bits, com 1 para cada bloco ocupado
   blocos 2 a 17   tabela de i-nodes, com 8 em cada bloco
   blocos 18 a 1023   conteudo dos arquivos e das pastas
*/
#define MAGIC 0x53495354
#define BITMAP_BLOCK 1
#define INODE_START 2
#define INODES_PER_BLOCK ((int)(BLOCK_SIZE/sizeof(struct INode)))
#define DATA_START (INODE_START+INODE_COUNT/INODES_PER_BLOCK)
#define ROOT 0

// Precisa ter exatamente 64 bytes. O 0 em um bloco quer dizer que ele não existe
struct INode {
  int type;
  int size;
  int direct[DIRECT];
  int indirect;
  int reserved;
};

// Uma pasta é um arquivo cheio destes itens, com 32 bytes cada
struct Entry {
  int inode;
  char name[NAME_SIZE];
};

struct Superblock {
  int magic;
  int block_count;
  int inode_count;
  char reserved[BLOCK_SIZE-12];
};

char *fs_error(int code){

  switch(code){
    case NOT_FOUND: return "não encontrado";
    case ALREADY_EXISTS: return "já existe";
    case NOT_A_DIRECTORY: return "não é uma pasta";
    case IS_A_DIRECTORY: return "é uma pasta";
    case NO_SPACE: return "não tem espaço no disco";
    case NO_INODES: return "não tem i-node livre";
    case TOO_BIG: return "o arquivo é grande demais";
    case INVALID_NAME: return "nome invalido";
    case NOT_EMPTY: return "a pasta não está vazia";
    case DISK_ERROR: return "falha ao acessar o disco";
    case NOT_FORMATTED: return "o disco não está formatado";
  }
  return "sem erro";
}

// ---------- Mapa de bits ----------

int is_used(unsigned char bitmap[], int block){
  return (bitmap[block/8]>>(block%8)) & 1;
}

void set_used(unsigned char bitmap[], int block, int used){

  if(used){
    bitmap[block/8] = bitmap[block/8] | (1<<(block%8));
  }else{
    bitmap[block/8] = bitmap[block/8] & ~(1<<(block%8));
  }
}

int count_free(unsigned char bitmap[]){
  int count = 0;

  for(int b=DATA_START;b<BLOCK_COUNT;b++){
    if(!is_used(bitmap,b)){
      count++;
    }
  }
  return count;
}

// Marca o primeiro bloco livre e retorna o numero dele. Precisa ter algum
int take_block(unsigned char bitmap[]){

  for(int b=DATA_START;b<BLOCK_COUNT;b++){
    if(!is_used(bitmap,b)){
      set_used(bitmap,b,1);
      return b;
    }
  }
  return 0;
}

// ---------- I-nodes ----------

int read_inode(int number, struct INode *inode){
  struct INode block[BLOCK_SIZE/sizeof(struct INode)];

  if(read_block(INODE_START+number/INODES_PER_BLOCK,block)==-1){
    return DISK_ERROR;
  }
  *inode = block[number%INODES_PER_BLOCK];
  return 0;
}

// O disco só escreve blocos inteiros, então lê, muda só um i-node e escreve de volta
int write_inode(int number, struct INode *inode){
  struct INode block[BLOCK_SIZE/sizeof(struct INode)];

  if(read_block(INODE_START+number/INODES_PER_BLOCK,block)==-1){
    return DISK_ERROR;
  }
  block[number%INODES_PER_BLOCK] = *inode;
  if(write_block(INODE_START+number/INODES_PER_BLOCK,block)==-1){
    return DISK_ERROR;
  }
  return 0;
}

int find_free_inode(){
  struct INode inode;

  for(int i=0;i<INODE_COUNT;i++){
    if(read_inode(i,&inode)!=0){
      return DISK_ERROR;
    }
    if(inode.type==UNUSED){
      return i;
    }
  }
  return NO_INODES;
}

// ---------- Conteudo ----------

int blocks_for(int size){
  return (size+BLOCK_SIZE-1)/BLOCK_SIZE;
}

// Conta também o bloco que guarda a lista dos indiretos
int blocks_with_list(int size){
  int count = blocks_for(size);

  if(count>DIRECT){
    count++;
  }
  return count;
}

// Coloca em blocks o numero de cada bloco do arquivo, em ordem
int load_block_list(struct INode *inode, int blocks[]){
  int count = blocks_for(inode->size), indirect[INDIRECT];

  // Um tamanho impossivel quer dizer que o disco está corrompido
  if(inode->size<0 || inode->size>MAX_FILE_SIZE){
    return DISK_ERROR;
  }
  if(count>DIRECT && read_block(inode->indirect,indirect)==-1){
    return DISK_ERROR;
  }
  for(int i=0;i<count;i++){
    if(i<DIRECT){
      blocks[i] = inode->direct[i];
    }else{
      blocks[i] = indirect[i-DIRECT];
    }
  }
  return 0;
}

int read_data(struct INode *inode, char data[]){
  int blocks[DIRECT+INDIRECT], part;
  char block[BLOCK_SIZE];

  if(load_block_list(inode,blocks)!=0){
    return DISK_ERROR;
  }

  for(int i=0;i<blocks_for(inode->size);i++){
    if(read_block(blocks[i],block)==-1){
      return DISK_ERROR;
    }

    // O ultimo bloco pode estar só com uma parte usada
    part = inode->size-i*BLOCK_SIZE;
    if(part>BLOCK_SIZE){
      part = BLOCK_SIZE;
    }
    memcpy(data+i*BLOCK_SIZE,block,part);
  }
  return 0;
}

/* Troca todo o conteudo do arquivo. Só muda alguma coisa se couber
   Primeiro solta os blocos antigos no mapa, que ainda está só na memória. Por isso os
   blocos antigos contam como livres
*/
int write_data(int number, struct INode *inode, char data[], int size){
  unsigned char bitmap[BLOCK_SIZE];
  int blocks[DIRECT+INDIRECT], indirect[INDIRECT] = {0}, count = blocks_for(size), part;
  char block[BLOCK_SIZE];

  if(size>MAX_FILE_SIZE){
    return TOO_BIG;
  }
  if(read_block(BITMAP_BLOCK,bitmap)==-1 || load_block_list(inode,blocks)!=0){
    return DISK_ERROR;
  }

  for(int i=0;i<blocks_for(inode->size);i++){
    set_used(bitmap,blocks[i],0);
  }
  if(inode->indirect!=0){
    set_used(bitmap,inode->indirect,0);
  }
  if(count_free(bitmap)<blocks_with_list(size)){
    return NO_SPACE;
  }

  memset(inode->direct,0,sizeof(inode->direct));
  inode->indirect = 0;
  inode->size = size;

  for(int i=0;i<count;i++){
    blocks[i] = take_block(bitmap);
    if(i<DIRECT){
      inode->direct[i] = blocks[i];
    }else{
      indirect[i-DIRECT] = blocks[i];
    }

    part = size-i*BLOCK_SIZE;
    if(part>BLOCK_SIZE){
      part = BLOCK_SIZE;
    }
    memset(block,0,BLOCK_SIZE);
    memcpy(block,data+i*BLOCK_SIZE,part);
    if(write_block(blocks[i],block)==-1){
      return DISK_ERROR;
    }
  }

  if(count>DIRECT){
    inode->indirect = take_block(bitmap);
    if(write_block(inode->indirect,indirect)==-1){
      return DISK_ERROR;
    }
  }

  if(write_block(BITMAP_BLOCK,bitmap)==-1){
    return DISK_ERROR;
  }
  return write_inode(number,inode);
}

// ---------- Pastas ----------

// Lê os itens da pasta e retorna quantos são, ou um erro
int read_directory(int number, struct Entry entries[]){
  struct INode inode;

  if(read_inode(number,&inode)!=0){
    return DISK_ERROR;
  }
  if(inode.type!=DIRECTORY){
    return NOT_A_DIRECTORY;
  }
  if(inode.size>(int)(INODE_COUNT*sizeof(struct Entry)) || read_data(&inode,(char *)entries)!=0){
    return DISK_ERROR;
  }
  return inode.size/sizeof(struct Entry);
}

int write_directory(int number, struct Entry entries[], int count){
  struct INode inode;

  if(read_inode(number,&inode)!=0){
    return DISK_ERROR;
  }
  return write_data(number,&inode,(char *)entries,count*sizeof(struct Entry));
}

// Retorna o i-node do nome, ou um erro
int find_entry(int directory, char *name){
  struct Entry entries[INODE_COUNT];
  int count = read_directory(directory,entries);

  if(count<0){
    return count;
  }
  for(int i=0;i<count;i++){
    if(strcmp(entries[i].name,name)==0){
      return entries[i].inode;
    }
  }
  return NOT_FOUND;
}

/* Separa o caminho: retorna o i-node da pasta e copia o ultimo nome para name
   Em /a/b/c, entra na raiz, acha a, entra em a, acha b, e retorna b com o nome c
   Se for a propria raiz, name fica vazio
*/
int find_parent(char *path, char name[]){
  int directory = ROOT, length;

  name[0] = '\0';
  while(1){
    while(*path=='/'){
      path++;
    }
    if(*path=='\0'){
      return directory;
    }

    // Ainda tem mais caminho, então o nome anterior precisa ser uma pasta
    if(name[0]!='\0'){
      directory = find_entry(directory,name);
      if(directory<0){
        return directory;
      }
    }

    length = strcspn(path,"/");
    if(length>=NAME_SIZE){
      return INVALID_NAME;
    }
    memcpy(name,path,length);
    name[length] = '\0';
    path = path+length;
  }
}

// Retorna o i-node do caminho, ou um erro
int find_path(char *path){
  char name[NAME_SIZE];
  int parent = find_parent(path,name);

  if(parent<0 || name[0]=='\0'){
    return parent;
  }
  return find_entry(parent,name);
}

// Cria um arquivo ou pasta vazia. Retorna o i-node, ou um erro
int create(char *path, enum FileType type){
  struct Entry entries[INODE_COUNT];
  struct INode inode;
  char name[NAME_SIZE];
  int parent = find_parent(path,name), number, count, code;

  if(parent<0){
    return parent;
  }
  if(name[0]=='\0'){
    return ALREADY_EXISTS;
  }

  number = find_entry(parent,name);
  if(number>=0){
    return ALREADY_EXISTS;
  }
  if(number!=NOT_FOUND){
    return number;
  }

  number = find_free_inode();
  if(number<0){
    return number;
  }

  // Primeiro coloca o nome na pasta, porque é a parte que pode não caber
  count = read_directory(parent,entries);
  if(count<0){
    return count;
  }
  memset(&entries[count],0,sizeof(struct Entry));
  entries[count].inode = number;
  strcpy(entries[count].name,name);
  code = write_directory(parent,entries,count+1);
  if(code!=0){
    return code;
  }

  memset(&inode,0,sizeof(inode));
  inode.type = type;
  code = write_inode(number,&inode);
  if(code!=0){
    return code;
  }
  return number;
}

// ---------- Funções usadas por fora ----------

int fs_format(char *path){
  struct Superblock super;
  unsigned char bitmap[BLOCK_SIZE] = {0};
  struct INode root;

  if(disk_create(path)==-1){
    return DISK_ERROR;
  }

  memset(&super,0,sizeof(super));
  super.magic = MAGIC;
  super.block_count = BLOCK_COUNT;
  super.inode_count = INODE_COUNT;

  // Os blocos do proprio sistema já começam ocupados
  for(int b=0;b<DATA_START;b++){
    set_used(bitmap,b,1);
  }

  memset(&root,0,sizeof(root));
  root.type = DIRECTORY;

  if(write_block(0,&super)==-1 || write_block(BITMAP_BLOCK,bitmap)==-1){
    return DISK_ERROR;
  }
  return write_inode(ROOT,&root);
}

int fs_open(char *path){
  struct Superblock super;

  if(disk_open(path)==-1 || read_block(0,&super)==-1){
    return DISK_ERROR;
  }
  if(super.magic!=MAGIC || super.block_count!=BLOCK_COUNT || super.inode_count!=INODE_COUNT){
    disk_close();
    return NOT_FORMATTED;
  }
  return 0;
}

void fs_close(){
  disk_close();
}

int fs_mkdir(char *path){
  int number = create(path,DIRECTORY);

  if(number<0){
    return number;
  }
  return 0;
}

int fs_write(char *path, void *data, int size){
  struct INode inode;
  int number = find_path(path), created = 0, code;

  if(size>MAX_FILE_SIZE){
    return TOO_BIG;
  }
  if(number==NOT_FOUND){
    number = create(path,REGULAR);
    created = 1;
  }
  if(number<0){
    return number;
  }

  if(read_inode(number,&inode)!=0){
    return DISK_ERROR;
  }
  if(inode.type==DIRECTORY){
    return IS_A_DIRECTORY;
  }

  code = write_data(number,&inode,data,size);
  if(code!=0 && created){
    // Não coube, então não deixa um arquivo vazio para trás
    fs_remove(path);
  }
  return code;
}

int fs_read(char *path, void *data, int *size){
  struct INode inode;
  int number = find_path(path);

  if(number<0){
    return number;
  }
  if(read_inode(number,&inode)!=0){
    return DISK_ERROR;
  }
  if(inode.type==DIRECTORY){
    return IS_A_DIRECTORY;
  }

  *size = inode.size;
  return read_data(&inode,data);
}

int fs_remove(char *path){
  struct Entry entries[INODE_COUNT];
  struct INode inode;
  char name[NAME_SIZE];
  int parent = find_parent(path,name), number, count, code;

  if(parent<0){
    return parent;
  }
  if(name[0]=='\0'){
    // A raiz nunca pode ser apagada
    return INVALID_NAME;
  }
  number = find_entry(parent,name);
  if(number<0){
    return number;
  }
  if(read_inode(number,&inode)!=0){
    return DISK_ERROR;
  }
  if(inode.type==DIRECTORY && inode.size>0){
    return NOT_EMPTY;
  }

  // Tira o nome da pasta, colocando o ultimo no lugar dele
  count = read_directory(parent,entries);
  if(count<0){
    return count;
  }
  for(int i=0;i<count;i++){
    if(entries[i].inode==number){
      entries[i] = entries[count-1];
      break;
    }
  }
  code = write_directory(parent,entries,count-1);
  if(code!=0){
    return code;
  }

  // Escrever 0 bytes solta todos os blocos
  code = write_data(number,&inode,"",0);
  if(code!=0){
    return code;
  }
  inode.type = UNUSED;
  return write_inode(number,&inode);
}

int fs_list(char *path){
  struct Entry entries[INODE_COUNT];
  struct INode inode;
  int number = find_path(path), count;

  if(number<0){
    return number;
  }
  count = read_directory(number,entries);
  if(count<0){
    return count;
  }

  for(int i=0;i<count;i++){
    if(read_inode(entries[i].inode,&inode)!=0){
      return DISK_ERROR;
    }
    if(inode.type==DIRECTORY){
      printf("pasta    %4d %8s  %s/\n",entries[i].inode,"-",entries[i].name);
    }else{
      printf("arquivo  %4d %8d  %s\n",entries[i].inode,inode.size,entries[i].name);
    }
  }
  return 0;
}

int fs_usage(struct Usage *usage){
  unsigned char bitmap[BLOCK_SIZE];
  struct INode inode;

  if(read_block(BITMAP_BLOCK,bitmap)==-1){
    return DISK_ERROR;
  }
  usage->free_blocks = count_free(bitmap);
  usage->data_blocks = BLOCK_COUNT-DATA_START;
  usage->free_inodes = 0;
  for(int i=0;i<INODE_COUNT;i++){
    if(read_inode(i,&inode)!=0){
      return DISK_ERROR;
    }
    if(inode.type==UNUSED){
      usage->free_inodes++;
    }
  }
  return 0;
}
