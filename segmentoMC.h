#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h> 
#include <sys/msg.h>

#define TAM_BUFFER 6
#define MUTEX 1
#define NJUG 6
#define ENTRADA 7
#define TAM_MC TAM_BUFFER+2

int desenlaza_segmentoMC(){

  //abrimos semáforos
  sem_t *sem_m = sem_open("mutex",0);
  sem_t *sem_p = sem_open("pausa",0);
  
if(sem_close(sem_p)!=0 && sem_close(sem_m)!=0)
  printf("Los semáforos no se han podido cerrar\n");

 key_t clave; 
 int shmid;
 int *seg = NULL;
   
 clave=ftok(".",'S'); 

 if((shmid=shmget(clave,TAM_MC,IPC_CREAT|IPC_EXCL|0660))==-1) //si da error
     //IPC_CREAT|IPC_EXCL crea un segmento con esa clave, si ya existe devuelve -1
   { 
     //como ya existe, lo abrimos
     shmid=shmget(clave,TAM_MC,0660);

     if((seg=shmat(shmid,NULL,0))== (int *)-1) //MAPEO
       //seg es un puntero a entero, de ahí que se necesite el cast a -1
         printf("Error al mapear el segmento\n"); 
      else {
	if (shmdt(seg)==0){
	  // printf("Segmento desenlazado con éxito\n");
	}
      }
 }
  
  return 0;
}


int crea_segmentoMC (){
   key_t clave; 
   int shmid;
   int *seg = NULL;
   
   clave=ftok(".",'S'); 

   if((shmid=shmget(clave,TAM_MC,IPC_CREAT|IPC_EXCL|0660))==-1) //si da error
     { 
      printf("El segmento de memoria compartida ya existe, lo desenlazamos y marcamos para borrado\n");
      seg=shmat(shmid,NULL,0);
      if (shmdt(seg) != 0){
	printf("Error al desenlazar el segmento\n");
      }
      shmctl(shmid,IPC_RMID,NULL);
     } 
   else //si el segmento se crea correctamente
     { 
     if((seg=shmat(shmid,NULL,0))== (int *)-1) //MAPEO
         printf("Error al mapear el segmento\n"); 
      else {
	
	int ent = 1;
	seg[ENTRADA]= ent; //la posición 7 va a ser la entrada, inicializada a 0
	int njug=0;
	seg[NJUG]=njug; //iniciamos el nº de jugadores a 0
	
      }
     }

  return 0;
} 

