#ifndef PILA_H
#define PILA_H

#define PILA_MAX 256

typedef struct {
    int datos[ PILA_MAX ];
    int tope;
} Pila;

void pila_init ( Pila *pila );
void pila_push ( Pila *pila, int valor );
int pila_pop ( Pila *pila );
int pila_peek ( Pila *pila );
int pila_vacia ( Pila *pila );
int pila_llena ( Pila *pila );

#endif