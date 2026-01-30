#include <sys/stat.h>
#include <sys/mman.h> 
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "fisher_yates.h"

int main(){
  int a=1;
  int b=10; //variables para generar los vectores
  int carton[3][9];
  int col[3]; //variable para almacenar las columnas temporalmente y asi poder llamar bien a gen_rnd;
  int rnd;
  int i,j;
  srand(time(NULL)); //inicializamos semilla para que no se repita patrón

  for(j=0;j<9;j++){
    gen_rnd(a,b,col); //generamos vector columna del cartón con valores desde a hasta b (1-->10,11-->20,etc)
    for (i=0;i<3;i++){
      carton[i][j]=col[i]; //vamos guardando los valores de ese vector columna en cada columna del cartón
    }
    a=b+1; //aumentamos variables cuando al cambiar de columna del cartón
    b=b+10;
  }

  //bucle para generar los huecos del cartón (serán ceros)
  for ( i=0;i<3;i++) //hasta 3 porque hay tres filas 
    for (int z=0;z<4;z++) //hasta 4 porque hay cuatro huecos por fila
      {
	rnd=rand()% 9; //nº aleatorio entre 1 y 8 (nº columnas)
	if(carton[i][rnd]==0 || ((carton[0][rnd]==0) && (carton[1][rnd]==0))){ //miramos si se ha repetido índice o si en esa índice las dos filas anteriores son huecos (0)
	    z--; //decrementamos z para que lo haga otra vuelta, si se cumplen las condiciones anteriores
	}
	else{ //sino se cumple lo anterior estamos listos para poner un hueco (0)
	  carton[i][rnd]=0; //metemos hueco de forma aletaoria en la fila
	}
      }

  //imprimimos carton para cuando se haga dup2 en el jugador
  for ( i=0;i<3;i++){
    
    for (j=0;j<9;j++)
      printf("%3d",carton[i][j]);
  printf("\n");
  }
  
  


  return 0;
}
