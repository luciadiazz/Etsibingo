#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h>
#include <sys/msg.h>



int main (){

 
  //DESTRUIR SEMÁFOROS

  if (sem_unlink("mutex")==0){
    printf("Semáforo mutex con éxito\n");
  }
   if (sem_unlink("pausa")==0){
    printf("Semáforo pausa con éxito\n");
  }
 
  //desenlazar segmento en memoria del proceso: shmdt

   //destruir segmento en memoria:

   key_t clave;
   clave=ftok(".",'S');
  int shmid = shmget(clave,0,0660);
  
  
  if(shmctl(shmid, IPC_RMID, NULL)==0)
    printf("El segmento de memoria se ha marcado para borrado\n");

  key_t clavecola;
  int msgqueue_id;
  clavecola=ftok(".",'m');
  msgqueue_id=msgget(clavecola,0);

  if( msgctl(msgqueue_id,IPC_RMID,0)!=-1)
    printf("La cola de mensaje se ha marcado para borrar\n");

  return 0;
} 
