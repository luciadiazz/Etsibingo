//fisher_yates.h
#ifndef FISHER_YATES_H
#define FISHER_YATES_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

//funciones contenidas en fisher_yates.c
void swap(int *a, int *b);
void gen_rnd(int a,int b, int *columna);
void barajar_numeros(int *vector);
#endif
