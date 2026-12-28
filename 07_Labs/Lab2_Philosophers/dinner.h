#ifndef DINNER_H
#define DINNER_H

#define PHILOSOPHERS 5
#define MEALS 40

/* Tempos em microssegundos. FORK_TIME é o tempo entre pegar um garfo e o outro. Ele é
   maior que THINK_TIME para a forma ingenua travar sempre, e não só às vezes
*/
#define THINK_TIME 1000
#define EAT_TIME 1000
#define FORK_TIME 2000

enum Strategy {NAIVE, ORDERED, MONITOR};

struct Result {
  int meals;
  // Quantos comeram ao mesmo tempo, no maximo
  int max_eating;
  // Vezes em que dois vizinhos comeram juntos. Precisa ser 0
  int conflicts;
  // Média da espera por refeição, em ms
  double average_wait;
  double elapsed;
  int deadlock;
};

/* Faz um jantar inteiro. Se travar, as threads continuam presas, então cada jantar
   precisa rodar em um processo separado
*/
struct Result run_dinner(enum Strategy chosen);

#endif
