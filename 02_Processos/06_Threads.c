/* Threads
   Um processo pode ter várias linhas de execução, as threads. Elas dividem a mesma
   memória, e o sistema pode colocar cada uma em uma CPU.

   Aqui a conta de pi é dividida em partes iguais. Cada thread guarda a soma dela
   em um lugar só seu, então uma não atrapalha a outra. O pthread_join espera a
   thread terminar, e só depois as partes são somadas.

   O ganho depende de quantas CPUs o computador tem livres.
*/
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define MAX_THREADS 8
#define STEPS 100000000

struct Part {
  long start;
  long end;
  double sum;
};

double now_ms(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

// Área embaixo da curva 4/(1+x²) de 0 a 1, que é igual a pi
void *calculate(void *argument){
  struct Part *part = argument;
  double x, sum = 0;

  for(long i=part->start;i<part->end;i++){
    x = (i+0.5)/STEPS;
    sum = sum+4/(1+x*x);
  }
  part->sum = sum/STEPS;

  return NULL;
}

// Retorna o valor de pi ou -1 se não conseguir criar as threads
double calculate_pi(int n){
  pthread_t threads[MAX_THREADS];
  struct Part parts[MAX_THREADS];
  double pi = 0;
  int created = 0;

  for(int i=0;i<n;i++){
    parts[i].start = (long)((long long)STEPS*i/n);
    parts[i].end = (long)((long long)STEPS*(i+1)/n);
    if(pthread_create(&threads[i],NULL,calculate,&parts[i])!=0){
      break;
    }
    created++;
  }

  for(int i=0;i<created;i++){
    pthread_join(threads[i],NULL);
    pi = pi+parts[i].sum;
  }

  if(created<n){
    return -1;
  }
  return pi;
}

int main() {
  double start, elapsed, first = 0, pi;

  printf("CPUs disponiveis: %ld\n\n",sysconf(_SC_NPROCESSORS_ONLN));
  printf("Threads            Pi    Tempo (ms)    Ganho\n");

  for(int n=1;n<=MAX_THREADS;n=n*2){
    start = now_ms();
    pi = calculate_pi(n);
    elapsed = now_ms()-start;
    if(pi==-1){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }

    if(n==1){
      first = elapsed;
    }
    printf("%7d  %.10f  %12.1f  %6.1fx\n",n,pi,elapsed,first/elapsed);
  }

  return 0;
}
