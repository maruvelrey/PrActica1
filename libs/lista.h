//Prototipos para manejo de listas enlazadas de Clientes y Mensajes.
//Todas las operaciones son thread-safe.
 

#ifndef LISTA_H
#define LISTA_H

#include "estructura.h"

//Inicialización
void lista_clientes_init(ListaClientes *lista);
void lista_mensajes_init(ListaMensajes *lista);

//Clientes
int         lista_clientes_agregar(ListaClientes *lista, int *contador,
                                   const char *nombre, const char *apellidos,
                                   const char *dpi,    const char *domicilio,
                                   const char *tel_mov,const char *tel_res,
                                   const char *correo);

NodoCliente *lista_clientes_buscar_id (ListaClientes *lista, int id);
NodoCliente *lista_clientes_buscar_dpi(ListaClientes *lista, const char *dpi);
void         lista_clientes_serializar(ListaClientes *lista, char *buf, int tam);

//Mensajes
int          lista_mensajes_agregar(ListaMensajes *lista, int *contador,
                                    int id_emisor, int id_receptor,
                                    const char *contenido);
void         lista_mensajes_para_receptor(ListaMensajes *lista,
                                          int id_receptor,
                                          char *buf, int tam);
void         lista_mensajes_serializar(ListaMensajes *lista,
                                       char *buf, int tam);

//Persistencia
void lista_clientes_guardar(ListaClientes *lista, const char *archivo);
void lista_clientes_cargar (ListaClientes *lista, int *contador,
                             const char *archivo);
void lista_mensajes_guardar(ListaMensajes *lista, const char *archivo);
void lista_mensajes_cargar (ListaMensajes *lista, int *contador,
                             const char *archivo);

#endif 