#ifndef COLA_H
#define COLA_H

#include <pthread.h>

#define COLA_MAX 256

typedef struct {
    int     datos[ COLA_MAX ];
    int     frente;
    int     fin;
    int     cantidad;
    pthread_mutex_t mutex;
    pthread_cond_t no_vacia;
    pthread_cond_t no_llena;
} Cola;

//Inicializa la cola
void cola_init( Cola *cola );

//Encola un fd
void cola_encolar( Cola *cola, int fd );

//Desencola un fd
int cola_desencolar( Cola *cola );

//Retorna 
int cola_cantidad( Cola *cola );

//Retorna 1
int cola_vacia( Cola *cola );

#endif