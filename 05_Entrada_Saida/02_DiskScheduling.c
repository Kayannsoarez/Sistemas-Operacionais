/* Escalonamento de disco
   Em um HD, a cabeça de leitura precisa ir até o cilindro certo, e isso demora mais do
   que ler. O sistema escolhe a ordem dos pedidos para ela andar menos:
   - FCFS: na ordem em que chegaram.
   - SSTF: o mais perto da cabeça. Anda pouco, mas um pedido longe pode esperar muito.
   - SCAN: vai até o fim do disco atendendo, e volta atendendo, como um elevador.
   - C-SCAN: só atende indo. No fim, volta direto para o começo. Anda mais que o SCAN,
     mas a espera fica parecida para todos os cilindros.

   Em um SSD não existe cabeça, então essa ordem não faz diferença.
*/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CYLINDERS 200
#define MAX 50
#define QUEUE_SIZE 20
#define SERVED 100000

enum Policy {FCFS, SSTF, SCAN, CSCAN};

struct Request {
  int cylinder;
  // Quanto a cabeça já tinha andado quando ele chegou
  long arrival;
};

struct Disk {
  int head;
  // 1 está subindo e -1 está descendo
  int direction;
  long traveled;
};

void move_head(struct Disk *d, int cylinder){
  d->traveled = d->traveled+abs(cylinder-d->head);
  d->head = cylinder;
}

// Pedido mais perto. Se direction não for 0, só olha para aquele lado. -1 se não tiver
int find_nearest(struct Disk *d, struct Request queue[], int count, int direction){
  int best = -1, distance;

  for(int i=0;i<count;i++){
    distance = queue[i].cylinder-d->head;
    if(distance*direction<0){
      continue;
    }
    if(best==-1 || abs(distance)<abs(queue[best].cylinder-d->head)){
      best = i;
    }
  }

  return best;
}

// Escolhe um pedido, leva a cabeça até ele e retorna a posição dele na fila
int serve_next(struct Disk *d, struct Request queue[], int count, enum Policy policy){
  int pos = 0;

  if(policy==SSTF){
    pos = find_nearest(d,queue,count,0);
  }

  if(policy==SCAN || policy==CSCAN){
    pos = find_nearest(d,queue,count,d->direction);

    // Acabou deste lado: vai até a ponta e troca
    if(pos==-1){
      if(policy==CSCAN){
        move_head(d,CYLINDERS-1);
        move_head(d,0);
      }else if(d->direction==1){
        move_head(d,CYLINDERS-1);
        d->direction = -1;
      }else{
        move_head(d,0);
        d->direction = 1;
      }
      pos = find_nearest(d,queue,count,d->direction);
    }
  }

  move_head(d,queue[pos].cylinder);
  return pos;
}

// Tira da fila, sem mudar a ordem dos outros
void remove_request(struct Request queue[], int *count, int pos){

  for(int i=pos;i<*count-1;i++){
    queue[i] = queue[i+1];
  }
  (*count)--;
}

void run_example(char *name, int cylinders[], int n, enum Policy policy){
  struct Disk d = {60,1,0};
  struct Request queue[MAX];
  int count = n, pos;

  for(int i=0;i<n;i++){
    queue[i].cylinder = cylinders[i];
    queue[i].arrival = 0;
  }

  printf("%-8s",name);
  while(count>0){
    pos = serve_next(&d,queue,count,policy);
    printf("%4d",queue[pos].cylinder);
    remove_request(queue,&count,pos);
  }
  printf("%10ld\n",d.traveled);
}

// Sempre com a mesma quantidade na fila: quando um sai, outro chega
void simulate(char *name, enum Policy policy){
  struct Disk d = {0,1,0};
  struct Request queue[MAX];
  int count = QUEUE_SIZE, pos;
  long waited, longest = 0;

  for(int i=0;i<QUEUE_SIZE;i++){
    queue[i].cylinder = rand()%CYLINDERS;
    queue[i].arrival = 0;
  }

  for(int i=0;i<SERVED;i++){
    pos = serve_next(&d,queue,count,policy);
    waited = d.traveled-queue[pos].arrival;
    if(waited>longest){
      longest = waited;
    }
    remove_request(queue,&count,pos);

    queue[count].cylinder = rand()%CYLINDERS;
    queue[count].arrival = d.traveled;
    count++;
  }

  printf("%-8s %16.1f %16ld\n",name,(double)d.traveled/SERVED,longest);
}

int main() {
  char *names[4] = {"FCFS","SSTF","SCAN","C-SCAN"};
  int cylinders[8] = {150,30,170,75,10,110,55,65};
  unsigned int seed = time(NULL);

  printf("Disco de %d cilindros, com a cabeça no 60 e subindo\n",CYLINDERS);
  printf("Pedidos:");
  for(int i=0;i<8;i++){
    printf(" %d",cylinders[i]);
  }
  printf("\n\n%-8s%-32s%10s\n","","Ordem","Andou");
  for(int p=0;p<4;p++){
    run_example(names[p],cylinders,8,p);
  }

  // A espera é medida em cilindros que a cabeça andou
  printf("\n%d pedidos sorteados, com %d sempre na fila\n",SERVED,QUEUE_SIZE);
  printf("%-8s %16s %16s\n","","Andou por pedido","Maior espera");
  for(int p=0;p<4;p++){
    srand(seed);
    simulate(names[p],p);
  }

  return 0;
}
