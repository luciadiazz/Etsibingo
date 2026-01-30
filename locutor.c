#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h>
#include <sys/msg.h>
#include <signal.h>
#include <sys/stat.h>
#include <time.h>
#include <sys/times.h>
#include <sys/wait.h>

#include "cola.h"
#include "fisher_yates.h"
#include "segmentoMC.h"

#define TAM_BUFFER 6
#define MUTEX 1
#define N_JUG 6
#define LINEA 5
#define ENTRADA 7
#define TAM_MC TAM_BUFFER+2
#define TAM_BOLAS_BINGO 90
#define PID_LOC 0
#define MAX_NOMBRE 30

 struct tms InfoInicio, InfoFin;
  clock_t tinicio,tfin;
  long tickporseg;
//lo declaro fuera para poder acceder a la estructura desde la funcion bingo_recibido

 
void bingo_recibido(int sig, siginfo_t *info){

  sem_t *sem_p=NULL;
  sem_t *sem_m = sem_open("mutex",0);


  tfin=times(&InfoFin);

   printf ("Tiempo en realizar el bingo: %.2f segundos\n", (float)(tfin - tinicio)/tickporseg);

   //así accedemos al pid del proceso que nos mandó la señal
  int pid_ganador = info->si_pid;
  
   printf("El ganador ha sido el jugador con pid = %d\n",pid_ganador);

  key_t clave = ftok(".",'S');
  pid_t *seg;
  int shmid = shmget(clave,0,0660); //accedemos al segmento previamente creado que tiene esa clave

  if (shmid != -1){
    if((seg=shmat(shmid,NULL,0))== (int *)-1){ 
	printf("Error al mapear el segmento\n"); 
    }else {
      
      /*Obtenemos los pid de todos los jugadores, para ello accedemos a memoria compartida*/
      if(sem_wait(sem_m)!=-1){
	int njug;
	njug = seg[N_JUG];//obtenemos el numero de jugadores 
	int pidjug[njug];//guardo en este array el pid de cada jugador (sin contar al locutor)
	for(int kk=0;kk<njug;kk++){
	  pidjug[kk]=seg[kk+1];

	  if(pidjug[kk]==pid_ganador){
	    kill(pidjug[kk],SIGUSR1); //al ganador le mandamos la señal 1
	  } else {
	    kill(pidjug[kk],SIGUSR2);//a los demás jugadores le mandamos la señal 2
	  }
	  
	}

      }
      sem_post(sem_m);

    }
  }
  if ( sem_close(sem_m) != 0 && sem_close(sem_p) !=0){
    printf("No se han cerrado los semaforos (locutor.c)\n");
  }
  shmdt(seg);

  exit(0);
  

}



void linea_recibida(int sig, siginfo_t *info){

  int pid_ganador_linea = info->si_pid;
  
  printf("Han cantado línea, por favor, que el jugador con pid  %d recoja su premio más tarde\n",pid_ganador_linea);

  printf("Seguimos para bingo!\n");

  }





int main(){
  /*ABRIMOS LOS SEMÁFOROS*/
  sem_t *sem_m = sem_open("mutex",0);
  /*Lo inicializamos en cada ejecución para asegurarnos de que está a 0*/
  sem_t *sem_p = sem_open("pausa", O_CREAT, 0600,0);

  /*Implementamos la práctica 8 del reloj para saber en cuánto tiempos se hizo bingo*/
 
  tickporseg = sysconf(_SC_CLK_TCK); //nº interrupciones por segundo

  
  /*MAPEAMOS MEMORIA COMPARTIDA*/
  key_t clave = ftok(".",'S');
  int *seg;
  int shmid = shmget(clave,0,0660); //accedemos al segmento previamente creado que tiene esa clave

  if (shmid != -1){
    if((seg=shmat(shmid,NULL,0))== (int *)-1){ 
	printf("Error al mapear el segmento\n"); 
    }else {
      int njug;

      /*OBTENEMOS NUMERO DE JUGADORES DE LA MC Y DEPOSITAMOD PID_LOC EN LA POSICIÓN 0 DE MC*/
      if(sem_wait(sem_m)!=-1){
	njug = seg[N_JUG];
	int pidjug[njug];
	seg[PID_LOC] = getpid();
	//printf("pid_locutor: %d\n",seg[PID_LOC]);

      	sem_post(sem_m);

	
	if(njug!=1)
	  printf("Esperando a %d jugadores...\n",njug);
	else
	  {
	  printf("Esperando a 1 único jugador...\n");
	  printf("Me pregunto quién ganará\n");
	  }
	
	  
	/*BUCLE CON SEMAFOROS PARA ESPERAR A LOS JUGADORES*/
	for (int ii=0; ii<njug; ii++){
	  if (sem_wait(sem_p)==-1){ //desbloqueará a locutor
	    printf("Error semaforo pausa\n");
	  }
	  pidjug[ii] = seg[ii+1];
	  printf("Nuevo jugador con pid=%d\n",pidjug[ii]);
	}

	printf("Ya estamos todos listos!\n");
	printf("Comenzamos la partida\n");


	
	/*RELLENAMOS LA ESTRUCTURA SIGACTION PARA ARMAR LA SEÑAL DE BINGO*/
	struct sigaction act;
	act.sa_handler = bingo_recibido;
	act.sa_flags = SA_SIGINFO; //para que reciba información extra sobre la señal
	sigemptyset(&act.sa_mask);
     
	sigaction(SIGUSR1, &act, NULL);


	/*RELLENAMOS LA ESTRUCTURA SIGACTION PARA ARMAR LA SEÑAL DE LÍNEA*/
	struct sigaction act2;
	act2.sa_handler = linea_recibida;
	act2.sa_flags = SA_SIGINFO; //para que reciba información extra sobre la señal
	sigemptyset(&act2.sa_mask);
     
	sigaction(SIGUSR2, &act2, NULL);
	  

	
	/*CREAMOS COLA DE MENSAJES*/
	key_t clavecola = ftok(".",'m');
	int msgqueue_id = msgget(clavecola,IPC_CREAT|0660);
	
	if (msgqueue_id==-1){ 
	  printf("Error al iniciar la cola\n"); 
	}else{

	  srand(time(NULL)); //semilla aleatoria
	  int A[TAM_BOLAS_BINGO];
	  barajar_numeros(A); //la función se encuentra en fisher_yates.c
	  
	  tinicio=times(&InfoInicio); //guardo el tiempo de inicio de la partida
	  
	  for (int i = 0; i<TAM_BOLAS_BINGO;i++){
	    
	    struct mymsgbuf qbuffer;

	    printf("Número = %d\n",A[i]);
	    
	    for (int j=0;j<njug;j++){
	      //ponemos tantos mensajes en la cola como jugadores haya
	      //y para cada uno le especificamos en el tipo el pid del jugador
	      
	      qbuffer.mtype = (long)pidjug[j];
	      qbuffer.mnum=A[i];
	      escr_msg(msgqueue_id,&qbuffer);
	      sleep(1);
	    }
	    sleep(2);
	    printf("Enviando mensaje...\n");
	     
	   

	    //el semáforo p tiene valor inicial 0, al intentar bajarlo se bloquea
	    //los jugadores cuando quieran leer van a desbloquear al proceso
	    //hasta que todos los jugadores no hagan sem_post(sem_p), no pasa al siguiente nº
	    //es una forma de asegurarnos que ya han leído ese número de la cola
	    for(int ii=0; ii<njug; ii++){
	      if(sem_wait(sem_p)==-1){
		printf("Error semáforo pause en locutor.c\n");
	      }
	    }
	    
	  }
	  sleep(10);
	
	
      } // Cierro else cola de mensajes
      
      } // Cierro if semaforo mutex
      
      
    } // Cierro else mapeo
    
  } // Cierro if shmid

  
  return 0;
}
