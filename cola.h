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
#include <signal.h>


#define MSGSIZE sizeof(int)

struct mymsgbuf{ 
   long mtype; 
   int mnum; 
}; 

int escr_msg(int qid,struct mymsgbuf *qbuf) 
{ 
   int resultado;
   
   resultado=msgsnd(qid,qbuf,MSGSIZE,0);
      
   return (resultado);

   } 

int leer_msg(int qid,long type,struct mymsgbuf *qbuf) 
{ 
   int resultado;
   
   resultado=msgrcv(qid,qbuf,MSGSIZE,type,0); 
    
   return (resultado); 
} 
