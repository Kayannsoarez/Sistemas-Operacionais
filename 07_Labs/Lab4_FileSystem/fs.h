#ifndef FS_H
#define FS_H

#include "disk.h"

#define INODE_COUNT 128
#define DIRECT 12
#define INDIRECT (BLOCK_SIZE/4)

// Maior arquivo possivel: 12 blocos diretos e 128 indiretos, que são 70 KB
#define MAX_FILE_SIZE ((DIRECT+INDIRECT)*BLOCK_SIZE)

// Nome com o \0 no fim
#define NAME_SIZE 28

enum FileType {UNUSED, REGULAR, DIRECTORY};

// Todas as funções retornam 0 se der certo, ou um destes erros
enum FsError {
  NOT_FOUND = -1,
  ALREADY_EXISTS = -2,
  NOT_A_DIRECTORY = -3,
  IS_A_DIRECTORY = -4,
  NO_SPACE = -5,
  NO_INODES = -6,
  TOO_BIG = -7,
  INVALID_NAME = -8,
  NOT_EMPTY = -9,
  DISK_ERROR = -10,
  NOT_FORMATTED = -11
};

struct Usage {
  int free_blocks;
  int data_blocks;
  int free_inodes;
};

// Texto que explica o erro
char *fs_error(int code);

int fs_format(char *path);
int fs_open(char *path);
void fs_close();

// Os caminhos começam na raiz: /pasta/arquivo
int fs_mkdir(char *path);

// Cria o arquivo ou troca todo o conteudo dele
int fs_write(char *path, void *data, int size);

// data precisa ter MAX_FILE_SIZE bytes. size recebe quantos foram lidos
int fs_read(char *path, void *data, int *size);

// Apaga um arquivo ou uma pasta vazia
int fs_remove(char *path);

// Mostra o que tem na pasta
int fs_list(char *path);

int fs_usage(struct Usage *usage);

#endif
