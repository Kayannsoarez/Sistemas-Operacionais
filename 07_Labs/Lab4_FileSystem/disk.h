#ifndef DISK_H
#define DISK_H

#define BLOCK_SIZE 512
#define BLOCK_COUNT 1024

// O disco é um arquivo comum, e só pode ser lido ou escrito em blocos inteiros

// Cria um disco zerado. As funções retornam 0 se der certo e -1 se não der
int disk_create(char *path);
int disk_open(char *path);
void disk_close();

int read_block(int number, void *data);
int write_block(int number, void *data);

#endif
