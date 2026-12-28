/* Troca de mensagens com pipe
   O pipe é um canal de um sentido só: o que entra em canal[1] sai em canal[0], na
   mesma ordem. Para conversar nos dois sentidos são usados dois.

   O pai manda leituras de um sensor de distancia, e o filho responde se o robô
   deve andar ou parar. O read bloqueia até chegar uma mensagem, então os dois
   processos se sincronizam sem precisar de mais nada.

   Cada processo fecha as pontas que não usa. O read só avisa que acabou quando
   todas as pontas de escrita estão fechadas.
*/
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#define QTD 5

struct Leitura {
  int numero;
  int distancia;
};

struct Comando {
  int numero;
  int parar;
};

// Processo filho: recebe leituras até o canal fechar
void controlar(int entrada, int saida){
  struct Leitura leitura;
  struct Comando comando;

  while(read(entrada,&leitura,sizeof(leitura))==sizeof(leitura)){
    comando.numero = leitura.numero;
    comando.parar = leitura.distancia<20;
    if(write(saida,&comando,sizeof(comando))!=sizeof(comando)){
      return;
    }
  }
}

int main() {
  int ida[2], volta[2];
  int distancias[QTD] = {80,45,15,8,60};
  struct Leitura leitura;
  struct Comando comando;
  pid_t filho;

  if(pipe(ida)==-1 || pipe(volta)==-1){
    perror("pipe");
    return 1;
  }

  filho = fork();
  if(filho==-1){
    perror("fork");
    return 1;
  }

  if(filho==0){
    close(ida[1]);
    close(volta[0]);
    controlar(ida[0],volta[1]);
    _exit(0);
  }

  close(ida[0]);
  close(volta[1]);

  for(int i=0;i<QTD;i++){
    leitura.numero = i+1;
    leitura.distancia = distancias[i];
    if(write(ida[1],&leitura,sizeof(leitura))!=sizeof(leitura)){
      perror("write");
      return 1;
    }
    if(read(volta[0],&comando,sizeof(comando))!=sizeof(comando)){
      printf("Error: O filho não respondeu\n");
      return 1;
    }

    printf("Leitura %d: %d cm -> ",comando.numero,leitura.distancia);
    if(comando.parar){
      printf("parar\n");
    }else{
      printf("andar\n");
    }
  }

  // Fechar o canal faz o read do filho retornar 0, e ele termina
  close(ida[1]);
  close(volta[0]);
  waitpid(filho,NULL,0);

  return 0;
}
