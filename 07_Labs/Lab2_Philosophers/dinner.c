#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "dinner.h"

// Sem nenhuma refeição nova por este tempo, considera que travou
#define CHECK_TIME 100000
#define MAX_CHECKS 10

enum State {THINKING, HUNGRY, EATING};

enum Strategy strategy;

// Usados nas duas primeiras formas. O garfo i fica à esquerda do filosofo i
pthread_mutex_t forks[PHILOSOPHERS];

// Usados no monitor
pthread_mutex_t monitor = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t can_eat[PHILOSOPHERS];
enum State states[PHILOSOPHERS];

// Medidas, protegidas por stats
pthread_mutex_t stats = PTHREAD_MUTEX_INITIALIZER;
int eating[PHILOSOPHERS];
int eating_count = 0, finished = 0;
double total_wait = 0;
struct Result result;

double now_ms(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

int left_of(int i){
  return (i+PHILOSOPHERS-1)%PHILOSOPHERS;
}

int right_of(int i){
  return (i+1)%PHILOSOPHERS;
}

void lock_two(int first, int second){
  pthread_mutex_lock(&forks[first]);
  // O tempo de esticar o braço até o outro garfo
  usleep(FORK_TIME);
  pthread_mutex_lock(&forks[second]);
}

// Só come se nenhum vizinho estiver comendo. Precisa estar dentro do monitor
void try_to_eat(int i){

  if(states[i]==HUNGRY && states[left_of(i)]!=EATING && states[right_of(i)]!=EATING){
    states[i] = EATING;
    pthread_cond_signal(&can_eat[i]);
  }
}

void take_forks(int i){
  int left = i, right = right_of(i);

  if(strategy==NAIVE){
    lock_two(left,right);

  }else if(strategy==ORDERED){
    // Só o ultimo pega ao contrario, e isso quebra a espera circular
    if(left<right){
      lock_two(left,right);
    }else{
      lock_two(right,left);
    }

  }else{
    pthread_mutex_lock(&monitor);
    states[i] = HUNGRY;
    try_to_eat(i);
    while(states[i]!=EATING){
      pthread_cond_wait(&can_eat[i],&monitor);
    }
    pthread_mutex_unlock(&monitor);
    usleep(FORK_TIME);
  }
}

void put_forks(int i){

  if(strategy!=MONITOR){
    pthread_mutex_unlock(&forks[i]);
    pthread_mutex_unlock(&forks[right_of(i)]);
    return;
  }

  // Quem termina vê se os vizinhos já podem comer
  pthread_mutex_lock(&monitor);
  states[i] = THINKING;
  try_to_eat(left_of(i));
  try_to_eat(right_of(i));
  pthread_mutex_unlock(&monitor);
}

void start_eating(int i, double waited){

  pthread_mutex_lock(&stats);
  if(eating[left_of(i)] || eating[right_of(i)]){
    result.conflicts++;
  }
  eating[i] = 1;
  eating_count++;
  if(eating_count>result.max_eating){
    result.max_eating = eating_count;
  }
  total_wait = total_wait+waited;
  pthread_mutex_unlock(&stats);
}

void stop_eating(int i){

  pthread_mutex_lock(&stats);
  eating[i] = 0;
  eating_count--;
  result.meals++;
  pthread_mutex_unlock(&stats);
}

void *philosopher(void *argument){
  int i = *(int *)argument;
  // Cada thread tem o seu sorteio, porque o rand é compartilhado
  unsigned int seed = time(NULL)+i;
  double start;

  for(int meal=0;meal<MEALS;meal++){
    usleep(rand_r(&seed)%THINK_TIME);

    start = now_ms();
    take_forks(i);
    start_eating(i,now_ms()-start);
    usleep(EAT_TIME);
    stop_eating(i);
    put_forks(i);
  }

  pthread_mutex_lock(&stats);
  finished++;
  pthread_mutex_unlock(&stats);

  return NULL;
}

// Espera todos terminarem. Retorna 1 se as refeições pararem de aumentar
int wait_or_detect(){
  int last_meals = -1, unchanged = 0, meals, done;

  while(unchanged<MAX_CHECKS){
    usleep(CHECK_TIME/10);

    pthread_mutex_lock(&stats);
    meals = result.meals;
    done = finished==PHILOSOPHERS;
    pthread_mutex_unlock(&stats);

    if(done){
      return 0;
    }
    if(meals==last_meals){
      unchanged++;
      usleep(CHECK_TIME);
    }else{
      unchanged = 0;
    }
    last_meals = meals;
  }

  return 1;
}

struct Result run_dinner(enum Strategy chosen){
  pthread_t threads[PHILOSOPHERS];
  int numbers[PHILOSOPHERS];
  double start = now_ms();
  struct Result copy;

  strategy = chosen;
  for(int i=0;i<PHILOSOPHERS;i++){
    pthread_mutex_init(&forks[i],NULL);
    pthread_cond_init(&can_eat[i],NULL);
  }

  for(int i=0;i<PHILOSOPHERS;i++){
    numbers[i] = i;
    if(pthread_create(&threads[i],NULL,philosopher,&numbers[i])!=0){
      printf("Error: Não foi possivel criar as threads\n");
      exit(1);
    }
  }

  result.deadlock = wait_or_detect();
  if(!result.deadlock){
    for(int i=0;i<PHILOSOPHERS;i++){
      pthread_join(threads[i],NULL);
    }
  }

  pthread_mutex_lock(&stats);
  result.elapsed = now_ms()-start;
  if(result.meals>0){
    result.average_wait = total_wait/result.meals;
  }
  copy = result;
  pthread_mutex_unlock(&stats);

  return copy;
}
