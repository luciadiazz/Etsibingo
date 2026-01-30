#include <stdio.h>
#include <stdlib.h>
#include <time.h>


// Función para intercambiar los valores del vector que conteiene los 90 numeros, del que se genera para las columnas de los cartones
void swap(int *a, int *b) {
  int temp = *a; //varaiable temporal para poder hacer el intercambio
    *a = *b;
    *b = temp;
}

void  gen_rnd(int a, int b,int *columna) { //funcion que crea un vector desde a hasta b aleatoriamente
  int  cantidad=b-a+1;
  int i;
  int vector[cantidad]; //va a contener los numeros desde a hasta b en orden

    for (i = 0; i < cantidad; i++) {
        
        vector[i] = a + i; 
    }

    //Algoritmo fisher_yates
    for (i = cantidad-1; i > 0 ; i--) {
        
        int j = rand() % (i + 1);

        // Intercambiamos posiciones de forma aleatoria
        swap(&vector[i], &vector[j]);
    }
    for (i=0;i<3;i++){
      columna[i]=vector[i]; //se lo pasamaos a columna que lo recibe como parametro para que lo use
                            //el programa que llama a la funcion
    }
}

#define NUMEROS_BINGO 90

void barajar_numeros(int *numerosDesordenados){
  /*Generamos el array con los 90 numeros*/
  for (int j=0;j<NUMEROS_BINGO;j++){
    numerosDesordenados[j]= j+1;
  }
  
  /*Aplicamos el algoritmo de Fisher-Yates: consiste en recorrer el array desde el final e intercambiar los numeros utilizando un indice aleatorio*/
  for (int j=NUMEROS_BINGO-1; j>0; j--){
    /*Elegimos un indice aleatorio entre 0 y jj*/
    int jj = rand() % (j+1);
    /*Intercambiamos el número en la posición actual con el número en la posicion aleatoria*/
    swap(&numerosDesordenados[j], &numerosDesordenados[jj]);
  }
}
