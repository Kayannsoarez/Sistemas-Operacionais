/* Espera ocupada e interrupção
   Um dispositivo é muito mais lento que a CPU. Existem formas diferentes de saber que
   ele tem um dado pronto:
   - Espera ocupada: pergunta sem parar. Responde rapido, mas gasta toda a CPU.
   - Perguntar de tempos em tempos: gasta pouco, mas o dado pode ficar esperando.
   - Interrupção: o processo dorme, e o dispositivo avisa. Gasta pouco e responde
     rapido.

   O dispositivo aqui é um sensor que entrega uma leitura a cada 130 ms. Um programa
   comum não recebe interrupções do hardware. O mais parecido é um sinal: o relogio do
   sistema interrompe o processo e executa a função handle_signal.
*/
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define READINGS 5
#define PERIOD 130
#define INTERVAL 50

// Muda dentro do tratador, então o programa precisa ler sempre da memória
volatile sig_atomic_t ready_count = 0;

void handle_signal(int signal_number){

  (void)signal_number;
  ready_count++;
}

// Em ms. O relogio pode ser o comum ou o que só conta o uso da CPU
double read_clock(clockid_t timer){
  struct timespec t;

  clock_gettime(timer,&t);
  return t.tv_sec*1000.0+t.tv_nsec/1000000.0;
}

void print_result(char *name, long checks, double cpu, double delay){
  printf("%-22s %12ld %10.2f %14.2f\n",name,checks,cpu,delay/READINGS);
}

// Se interval for 0, é a espera ocupada
void poll_device(char *name, int interval){
  double start = read_clock(CLOCK_MONOTONIC), cpu = read_clock(CLOCK_PROCESS_CPUTIME_ID);
  double ready_at, delay = 0;
  long checks = 0;

  for(int i=1;i<=READINGS;i++){
    ready_at = start+i*PERIOD;

    checks++;
    while(read_clock(CLOCK_MONOTONIC)<ready_at){
      if(interval>0){
        usleep(interval*1000);
      }
      checks++;
    }
    delay = delay+read_clock(CLOCK_MONOTONIC)-ready_at;
  }

  print_result(name,checks,read_clock(CLOCK_PROCESS_CPUTIME_ID)-cpu,delay);
}

// Retorna 0 se der certo
int wait_for_signals(){
  struct sigaction action;
  struct itimerval timer, disabled;
  sigset_t blocked, previous;
  double start, cpu, delay = 0;

  memset(&action,0,sizeof(action));
  action.sa_handler = handle_signal;
  sigemptyset(&action.sa_mask);
  if(sigaction(SIGALRM,&action,NULL)==-1){
    perror("sigaction");
    return 1;
  }

  // O sinal só entra durante o sigsuspend. Assim ele não chega entre o teste do
  // while e a hora de dormir, o que deixaria o processo dormindo sem ver o aviso
  sigemptyset(&blocked);
  sigaddset(&blocked,SIGALRM);
  sigprocmask(SIG_BLOCK,&blocked,&previous);

  memset(&disabled,0,sizeof(disabled));
  timer.it_value.tv_sec = 0;
  timer.it_value.tv_usec = PERIOD*1000;
  timer.it_interval = timer.it_value;

  start = read_clock(CLOCK_MONOTONIC);
  cpu = read_clock(CLOCK_PROCESS_CPUTIME_ID);
  if(setitimer(ITIMER_REAL,&timer,NULL)==-1){
    perror("setitimer");
    return 1;
  }

  for(int i=1;i<=READINGS;i++){
    while(ready_count<i){
      // Dorme até chegar um sinal
      sigsuspend(&previous);
    }
    delay = delay+read_clock(CLOCK_MONOTONIC)-(start+i*PERIOD);
  }
  cpu = read_clock(CLOCK_PROCESS_CPUTIME_ID)-cpu;

  setitimer(ITIMER_REAL,&disabled,NULL);
  sigprocmask(SIG_SETMASK,&previous,NULL);

  print_result("Com sinal",0,cpu,delay);
  return 0;
}

int main() {
  printf("%d leituras, uma a cada %d ms\n\n",READINGS,PERIOD);
  printf("Forma                     Perguntas   CPU (ms)    Atraso (ms)\n");

  poll_device("Espera ocupada",0);
  poll_device("De 50 em 50 ms",INTERVAL);
  fflush(stdout);

  return wait_for_signals();
}
