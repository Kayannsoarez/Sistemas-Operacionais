#ifndef SCHEDULER_H
#define SCHEDULER_H

#define MAX_TASKS 8
#define MAX_TIME 1000
#define NO_LOCK -1

enum Policy {RATE_MONOTONIC, EARLIEST_DEADLINE};

// Tempos em ms. Cada tarefa se repete a cada period e precisa terminar antes da proxima
struct Task {
  char *name;
  char letter;
  int start;
  int period;
  int duration;
  // Parte da duração em que usa o barramento: de lock_begin até antes de lock_end
  int lock_begin;
  int lock_end;

  // Preenchido na simulação
  int pending;
  int active;
  int executed;
  int release;
  int deadline;
  int late;
  int completed;
  int missed;
  int worst_response;
};

/* Simula de 1 em 1 ms. timeline recebe a letra de quem usou a CPU em cada ms:
   maiuscula se for normal, minuscula se estava com o barramento e '-' se ninguem usou
   duration precisa ser menor que MAX_TIME
   Com inheritance em 1, quem segura o barramento herda a prioridade de quem espera
*/
void simulate(struct Task tasks[], int n, enum Policy policy, int inheritance, int duration, char timeline[]);

// Fração da CPU que as tarefas precisam
double total_usage(struct Task tasks[], int n);

#endif
