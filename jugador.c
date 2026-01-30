#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h>
#include <sys/msg.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>

#include "cola.h"
#include "segmentoMC.h"

#define LINEA 5
#define TAM_BUFFER 6
#define MUTEX 1
#define NJUG 6
#define ENTRADA 7
#define TAM_MC TAM_BUFFER+2
#define TAM_BOLAS_BINGO 90
#define PID_LOC 0
#define MAX_NOMBRE 30
#define TAM_CARTON 84 // en bytes, 3x9 +1 de siguiente linea (3 porque tengo puesto que sean 3 bytes para que quede mejor, se puede hacer 2 bytes tambien) 


void gana_pierde(int sig){
  if (sig==SIGUSR1){
    printf("¡HAS GANADO!\n");
    printf("Para recoger su premio pida cita presencial en secretaría\n");
    desenlaza_segmentoMC();
    exit(0);
  }

  if (sig==SIGUSR2){
    printf("Lamentamos informarle de que usted no ha resultado el ganador de esta partida\n");
    printf("Le deseamos más suerte la próxima vez\n");
    desenlaza_segmentoMC();
    exit(0);
  }
  
}


int main() 
{
  int carton[3][9];
  int lineacorrecta;
  key_t clave;
  int tachados = 0;
  pid_t pid;
  pid_t pid2;
  pid_t pid_locutor;
  int msgqueue_id;
  int numsig;
  FILE *f;

  int numij,tachalin1,tachalin2,tachalin3; //variable para obtener un numero de fichero cartones
  int status;
  
  
  struct mymsgbuf qbuffer; 
  tachalin1=5;
  tachalin2=tachalin3=tachalin1;
 //estas variables nos van a indicar el nº de elementos tachados en cada línea, inicialmente no hay ninguno tachado, por lo tanto tienen el valor 5


  //este fork lo empleamos para poder generar los cartones en el hijo, y continuar con la ejecución normal en el padre
  pid2=fork();
  if(pid2==-1){
    printf("Error");
  } else if(pid2==0) //proceso hijo
    {
      int desc_fich; 
   
      desc_fich= open("cartones",O_CREAT|O_APPEND|O_WRONLY, 0644);  //intentará abrir el fichero cartones
      //el cual bingo.c lo creó/truncó su tamaño a 0
      dup2(desc_fich,1); //redirige la salida estándar stdin a cartones
      close(desc_fich); 
      execlp("./carton", "./carton",NULL); //y ejecuta carton
    }
  else { //proceso padre
  wait(&status); //espera a que finalice la ejecución del hijo
 
  pid=getpid();//obtiene su pid

  printf("Mi pid = %d\n",pid);
  long tipo = pid; //sólo leerá los datos que sean para su pid
  sem_t * sem_m = NULL;
  sem_m = sem_open("mutex",0);
  
  /*Semaforo pausa*/
  sem_t * sem_p = NULL;
  sem_p = sem_open("pausa",0);
  
  // OBTENER ID MC Y MAPEAR
  
  key_t claveMC; 
  int *seg = NULL;
  
  claveMC=ftok(".",'S');
  int shmid = shmget(claveMC,0,0660); //accedemos al segmento previamente creado que tiene esa clave
  
  if (shmid != -1) 
    { 
      if((seg=shmat(shmid,NULL,0))== (int *)-1) //MAPEO
	printf("Error al mapear el segmento\n"); 
      else {

	if(sem_wait(sem_m)!=-1) //bajar mutex
	  {
	    
	    /*Depositamos pid del jugador en MC, según lo que nos indique la posición ENTRADA*/
	    int ent = seg[ENTRADA];
	    numsig = ent;
	    seg[ent] = pid;

	    ent += 1; //actualizamos valor de ENTRADA
	    seg[ENTRADA] = ent;
	    pid_locutor=seg[PID_LOC];
	    
	    /*Subimos semaforo de pausa para desbloquear locutor*/
	    sleep(1);
	    sem_post(sem_p);
	    
	    //hacemos que cada jugador lea su cartón y lo imprima
	    printf("Cartón de la suerte: \n");
	    f=fopen("./cartones","r");
	    fseek(f,TAM_CARTON*(numsig-1),SEEK_SET); //para que cada jugador lea un cartón distinto
	    for (int i=0;i<3;i++){
	      for(int j=0;j<9;j++){
		fscanf(f,"%d",&numij);
		carton[i][j]=numij;
		printf("%3d ",carton[i][j]);
	      }
	    printf("\n");
	    }
	    fclose(f);
	    
	    if (sem_post(sem_m)!=0){
	      printf("Error al bajar mutex\n");
	      
	    }
	  }
	
	 
	/*ESTRUCTURA PARA SABER SI HEMOS GANADO*/
	//Dependiendo de la señal que me llegue sabré si he ganado o perdido
	struct sigaction act;
	act.sa_handler=gana_pierde;
	act.sa_flags = SA_SIGINFO;
	sigemptyset(&act.sa_mask);

	sigaction(SIGUSR1, &act, NULL);
	sigaction(SIGUSR2, &act, NULL);
	   	
	
	clave=ftok(".",'m');
	if ((msgqueue_id=msgget(clave,IPC_CREAT|0660))==-1) 
	  { 
	    printf("Error al iniciar la cola\n"); 
	  } 
	else
	  { 
	    for(int i=0;i<TAM_BOLAS_BINGO;i++){
	      /*Hacemos un sleep para darle tiempo al locutor a sacar un número, si no se bloquea el jugador*/
	      printf("Leyendo mensaje...\n");
	      leer_msg(msgqueue_id,tipo,&qbuffer);
	      printf("Tipo: %ld  Num: %d \n",qbuffer.mtype,qbuffer.mnum);


	      //int aleat=rand()%2+1;

	      //sleep(aleat);
	      
	      
	      sem_post(sem_p);
	      sleep(2);
	      
	      for (int z=0;z<3;z++){
		for(int j=0;j<9;j++){
		  
		  if(qbuffer.mnum==carton[z][j]){ //si el número sacado coincide con algún numero de mi cartón
		    tachados+=1;//incremento tachados
		    carton[z][j] = 99; //inserto este número en dicha posición
		    
		    switch(z){ //según la fila, decrementamos una variable u otra
		    case 0:
		      tachalin1--;
		      break;
		    case 1:
		      tachalin2--;
		      break;
		    default:
		      tachalin3--;
		      break;
		      
		    } //cierro switch

		  } //cierro primer if
		 
		  if (carton[z][j] == 99){//si la posición es 99, entonces imprimimos una X
		    //para que imprima una X en todos los tachados, incluso los que salieron anteriormente
		    printf("%3c",'X');
		  }else{
		    printf("%3d", carton[z][j]);//si no es 99 pues imprime el número tal cual
		  }

		  
		}
		printf("\n");
	      } //cierro for exterior

	        if(tachalin1==0 || tachalin2==0 || tachalin3 ==0){
		//accede a memoria compartida y mira la posición 5, si está a 0

		if(sem_wait(sem_m)!=-1) //bajar mutex
		  {
		    lineacorrecta = seg[LINEA];
		    if (lineacorrecta == 0){ //si todavía nadie ha hecho línea
		      printf("LINEA\n");
		      seg[LINEA]=1; //PONEMOS LA LÍNEA A 1 PARA QUE NADIE MÁS PUEDA HACERLA DESPUÉS QUE YO

		      kill(pid_locutor,SIGUSR2);
		      printf("Enviando señal de línea al locutor\n");
		    }
		    
		    
		  }
		sem_post(sem_m);
		sleep(2);
		
	      }
	       
	      if (tachados == 15){
		printf("BINGOOOO\n");
		printf("Enviando señal de bingo al locutor\n");
		kill(pid_locutor,SIGUSR1);
		break;
		
	      }
	      printf("******************************************\n");
	      //printf("tachados totales %d\n",tachados);
	      //printf("tachados %d\n",tachalin1);
	      //printf("tachados %d\n",tachalin2);
	      //printf("tachados %d\n",tachalin3);
	    }

	 
	  } 
      } 
    }

   sleep(10);
  }
   return (0); 
   
}

