//Definicion de todas las estructuras de datos del sistema
//de telecomunicaciones multihilo con sockets.


#ifndef ESTRUCTURA_H
#define ESTRUCTURA_H

#include <pthread.h>

//NODO CLIENTE
typedef struct NodoCliente {
    int    id;
    char   nombre[64];
    char   apellidos[64];
    char   dpi[20];
    char   domicilio[128];
    char   tel_movil[20];
    char   tel_residencial[20];
    char   correo[64];
    struct NodoCliente *siguiente;
} NodoCliente;

//NODO MENSAJE
typedef struct NodoMensaje {
    int    id;
    int    id_emisor;
    int    id_receptor;
    char   contenido[512];
    char   timestamp[32];
    struct NodoMensaje *siguiente;
} NodoMensaje;

//LISTA CLIENTES
typedef struct {
    NodoCliente    *cabeza;
    int             cantidad;
    pthread_mutex_t mutex;
} ListaClientes;

//LISTA DE MENSAES
typedef struct {
    NodoMensaje    *cabeza;
    int             cantidad;
    pthread_mutex_t mutex;
} ListaMensajes;

//ARGUMENTOS PARA HILOS
typedef struct {
    int            fd_cliente;
    ListaClientes *clientes;
    ListaMensajes *mensajes;
    int           *contador_clientes;
    int           *contador_mensajes;
} ArgHilo;

//ARGUMENTOS PARA HILOS
typedef struct {
    int  id_thread;
    int  id_emisor;
    int  id_receptor;
    char mensaje[512];
    char servidor_ip[32];
    int  servidor_puerto;
} ArgEstres;

//BLOQUE DE DATOS
typedef struct {
    int  id;
    char nombre[64];
    char apellidos[64];
    char dpi[20];
    char domicilio[128];
    char tel_movil[20];
    char tel_residencial[20];
    char correo[64];
} RegistroCliente;

typedef struct {
    int  id;
    int  id_emisor;
    int  id_receptor;
    char contenido[512];
    char timestamp[32];
} RegistroMensaje;

#endif 

