/* Segmentação
   A memória do processo é dividida pelo significado de cada parte: código, dados e
   pilha. Cada segmento tem um tamanho diferente e uma linha na tabela:
   - base: onde ele começa na memória fisica
   - limite: o tamanho dele
   - permissão: se pode ler, escrever ou executar

   O endereço tem duas partes, o segmento e a posição dentro dele. O endereço fisico é
   base + posição, mas só depois de conferir o limite e a permissão. Se não passar, é
   a falha de segmentação (segmentation fault).

   A vantagem é proteger e compartilhar pelo significado. Dois processos do mesmo
   programa usam o mesmo código, cada um com os seus dados. A desvantagem é voltar a
   ter fragmentação externa, porque os tamanhos são diferentes.
*/
#include <stdio.h>

#define SEGMENTS 3

// Cada permissão usa um bit, para poder juntar com |
#define READ 1
#define WRITE 2
#define EXECUTE 4

#define NO_SEGMENT -1
#define OUT_OF_BOUNDS -2
#define NO_PERMISSION -3

struct Segment {
  char *name;
  int base;
  int limit;
  int permission;
};

// Retorna o endereço fisico, ou um dos erros, que são negativos
int translate(struct Segment table[], int segment, int offset, int access){

  if(segment<0 || segment>=SEGMENTS){
    return NO_SEGMENT;
  }
  if(offset<0 || offset>=table[segment].limit){
    return OUT_OF_BOUNDS;
  }
  if((table[segment].permission & access)!=access){
    return NO_PERMISSION;
  }

  return table[segment].base+offset;
}

void print_access(struct Segment table[], int segment, int offset, int access){
  int physical = translate(table,segment,offset,access);

  if(access==READ){
    printf("Ler      ");
  }else if(access==WRITE){
    printf("Escrever ");
  }else{
    printf("Executar ");
  }
  printf("(%d,%4d) -> ",segment,offset);

  if(physical==NO_SEGMENT){
    printf("falha: o segmento não existe\n");
  }else if(physical==OUT_OF_BOUNDS){
    printf("falha: passou do limite de %d\n",table[segment].limit);
  }else if(physical==NO_PERMISSION){
    printf("falha: sem permissão em %s\n",table[segment].name);
  }else{
    printf("%d\n",physical);
  }
}

void print_table(char *name, struct Segment table[]){

  printf("%s\n",name);
  printf("Segmento   Nome       Base   Limite   Permissão\n");
  for(int i=0;i<SEGMENTS;i++){
    printf("%-10d %-7s %7d %8d   ",i,table[i].name,table[i].base,table[i].limit);
    if(table[i].permission & READ){
      printf("ler ");
    }
    if(table[i].permission & WRITE){
      printf("escrever ");
    }
    if(table[i].permission & EXECUTE){
      printf("executar ");
    }
    printf("\n");
  }
}

int main() {
  // Dois processos do mesmo programa, com a mesma base no código
  struct Segment a[SEGMENTS] = {
    {"codigo",4000,1000,READ|EXECUTE},
    {"dados",8000,500,READ|WRITE},
    {"pilha",2000,300,READ|WRITE}
  };
  struct Segment b[SEGMENTS] = {
    {"codigo",4000,1000,READ|EXECUTE},
    {"dados",6000,700,READ|WRITE},
    {"pilha",9000,300,READ|WRITE}
  };

  print_table("Processo A",a);
  printf("\n");
  print_table("Processo B",b);

  printf("\nAcessos do processo A, com (segmento, posição)\n");
  print_access(a,0,120,EXECUTE);
  print_access(a,1,499,WRITE);
  print_access(a,1,500,READ);
  print_access(a,0,120,WRITE);
  print_access(a,2,10,EXECUTE);
  print_access(a,3,0,READ);

  printf("\nOs mesmos endereços no processo B\n");
  print_access(b,0,120,EXECUTE);
  print_access(b,1,499,WRITE);
  printf("O código é compartilhado, e os dados são separados\n");

  return 0;
}
