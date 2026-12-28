#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"

// Executa a linha. Retorna 0 se for o comando exit, ou 1 para continuar
int run_pipeline(struct Pipeline *pipeline);

// Avisa quais comandos com & já terminaram
void check_background();

#endif
