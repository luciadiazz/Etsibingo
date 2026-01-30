#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h>
#include <sys/msg.h>
#include <sys/wait.h>

#include "segmentoMC.h"

#define TAM_BUFFER 6
#define MUTEX 1
#define NJUG 6
#define ENTRADA 7
#define TAM_MC TAM_BUFFER+2
#define TAM 10
#define LINEA 5
#define PID_LOC 0

int main(int argc, char *argv[]){
  pid_t pid;
  int fd; //almacenará un descriptor de fichero
  int status;
  
  if (argc != 1){
    printf("Error en el nº de argumentos introducidos\n");
    printf("Estructura correcta: %s\n",argv[0]);
  } else{

    /*Creamos el segmento de MC que van a utilizar los procesos*/
    crea_segmentoMC();

    //creamos fichero cartones para lectura y escritura y si no existe lo creamos
    fd=open("cartones",O_RDWR|O_CREAT, 0660);

     //truncamos su tamaño a 0 para que se generen nuevos cartones cada partida
    if(ftruncate(fd,0)!=0){
      printf("Cartones NO SE HA PODIDO truncar a 0\n");
    }

    close(fd);
    
    
    pid = fork();
    switch (pid)
      {
      case -1:
	perror("fork");
	break;
      case  0: /*Proceso hijo*/
	{
	  
	  //Creamos semáforo mutex
	  sem_t *sem_m = NULL;
	  sem_m = sem_open("mutex",O_CREAT,0600, MUTEX);
	  
	  
	  // OBTENER ID MC Y MAPEAR
	  
	  key_t clave; 
	  int *seg = NULL;
	  clave=ftok(".",'S');
	  
	  int shmid = shmget(clave,0,0660); //accedemos al segmento previamente creado que tiene esa clave
	  
	  if (shmid != -1) 
	  {
	    if((seg=shmat(shmid,NULL,0))== (int *)-1) //MAPEO
	      printf("Error al mapear el segmento");
	    else {
	      
	      int njug=0;

	      printf("Bienvenidos a etsibingo\n");
	      printf("Por favor, introduce el número de jugadores (máx. 4):\n");
	       
	      while(njug<=0 || njug >4){ //el número máximo de jugadores es 4
		scanf("%d",&njug);
	      }
		 
	      //printf("Esperando a %d jugadores\n",njug);
	       
	      if(sem_wait(sem_m)!=-1) //bajar mutex
		{
		  seg[NJUG]=njug; //guardamos el numero de jugadores en la mc
		  seg[LINEA]=0; //inicializamos la linea a 0 (cuando alguien haga linea la modificará y la pondrá a 1)
		}
	      sem_post(sem_m);
	    }
	  }

	  if (sem_close(sem_m) !=0){
	    printf("Semaforo mutex no se ha podido cerrar (bingo.c)\n");
	  }
	  shmdt(seg); //desenlazamos el segmento de memoria
	  //?
	  exit(0);
	}
      default: /*Proceso padre*/ {
	//cambiamos la ejecución del programa a locutor.c
	char *locutor[TAM];
	locutor[0] = "./locutor";
	locutor[1] = NULL;
	wait(&status); //antes de ejecutar locutor, esperamos a que el hijo termine
	printf("Se va a cambiar la ejecución a locutor\n");
	execvp(locutor[0],locutor);
	break;
      }
      }
  }
  return 0;
}
