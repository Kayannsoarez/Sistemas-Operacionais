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
#define PASSOS 100000000

struct Parte {
  long inicio;
  long fim;
  double soma;
};

double agora(){
  struct timespec t;

  clock_gettime(CLOCK_MONOTONIC,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

// Área embaixo da curva 4/(1+x²) de 0 a 1, que é igual a pi
void *calcular(void *argumento){
  struct Parte *parte = argumento;
  double x, soma = 0;

  for(long i=parte->inicio;i<parte->fim;i++){
    x = (i+0.5)/PASSOS;
    soma = soma+4/(1+x*x);
  }
  parte->soma = soma/PASSOS;

  return NULL;
}

// Retorna o valor de pi ou -1 se não conseguir criar as threads
double calcularPi(int n){
  pthread_t threads[MAX_THREADS];
  struct Parte partes[MAX_THREADS];
  double pi = 0;
  int criadas = 0;

  for(int i=0;i<n;i++){
    partes[i].inicio = (long)((long long)PASSOS*i/n);
    partes[i].fim = (long)((long long)PASSOS*(i+1)/n);
    if(pthread_create(&threads[i],NULL,calcular,&partes[i])!=0){
      break;
    }
    criadas++;
  }

  for(int i=0;i<criadas;i++){
    pthread_join(threads[i],NULL);
    pi = pi+partes[i].soma;
  }

  if(criadas<n){
    return -1;
  }
  return pi;
}

int main() {
  double inicio, tempo, primeiro = 0, pi;

  printf("CPUs disponiveis: %ld\n\n",sysconf(_SC_NPROCESSORS_ONLN));
  printf("Threads            Pi    Tempo (ms)    Ganho\n");

  for(int n=1;n<=MAX_THREADS;n=n*2){
    inicio = agora();
    pi = calcularPi(n);
    tempo = agora()-inicio;
    if(pi==-1){
      printf("Error: Não foi possivel criar as threads\n");
      return 1;
    }

    if(n==1){
      primeiro = tempo;
    }
    printf("%7d  %.10f  %12.1f  %6.1fx\n",n,pi,tempo,primeiro/tempo);
  }

  return 0;
}
