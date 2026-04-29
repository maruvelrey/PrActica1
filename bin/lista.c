/*
 * bin/lista.c
 * Implementacion de operaciones sobre listas enlazadas
 * de Clientes y Mensajes. 
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../libs/lista.h"
#include "../libs/estructura.h"
#include "../libs/zstring.h"

//INICIALIZACIÓN
void lista_clientes_init(ListaClientes *lista) {
    lista->cabeza   = NULL;
    lista->cantidad = 0;
    pthread_mutex_init(&lista->mutex, NULL);
}

void lista_mensajes_init(ListaMensajes *lista) {
    lista->cabeza   = NULL;
    lista->cantidad = 0;
    pthread_mutex_init(&lista->mutex, NULL);
}

//CLIENTES AGREGAR
int lista_clientes_agregar(ListaClientes *lista, int *contador,
                            const char *nombre,   const char *apellidos,
                            const char *dpi,      const char *domicilio,
                            const char *tel_mov,  const char *tel_res,
                            const char *correo)
{
    pthread_mutex_lock(&lista->mutex);

    /* Verificar DPI unico */
    NodoCliente *tmp = lista->cabeza;
    while (tmp) {
        if (strcmp(tmp->dpi, dpi) == 0) {
            pthread_mutex_unlock(&lista->mutex);
            return -1; 
        }
        tmp = tmp->siguiente;
    }

    NodoCliente *nuevo = (NodoCliente *)malloc(sizeof(NodoCliente));
    if (!nuevo) { pthread_mutex_unlock(&lista->mutex); return -1; }

    nuevo->id = ++(*contador);
    zstr_cpy(nuevo->nombre,          nombre,    sizeof(nuevo->nombre));
    zstr_cpy(nuevo->apellidos,       apellidos, sizeof(nuevo->apellidos));
    zstr_cpy(nuevo->dpi,             dpi,       sizeof(nuevo->dpi));
    zstr_cpy(nuevo->domicilio,       domicilio, sizeof(nuevo->domicilio));
    zstr_cpy(nuevo->tel_movil,       tel_mov,   sizeof(nuevo->tel_movil));
    zstr_cpy(nuevo->tel_residencial, tel_res,   sizeof(nuevo->tel_residencial));
    zstr_cpy(nuevo->correo,          correo,    sizeof(nuevo->correo));
    nuevo->siguiente = lista->cabeza;
    lista->cabeza    = nuevo;
    lista->cantidad++;

    pthread_mutex_unlock(&lista->mutex);
    return nuevo->id;
}

//CLIENTES BUSCAR
NodoCliente *lista_clientes_buscar_id(ListaClientes *lista, int id) {
    
    NodoCliente *c = lista->cabeza;
    while (c) { if (c->id == id) return c; c = c->siguiente; }
    return NULL;
}

NodoCliente *lista_clientes_buscar_dpi(ListaClientes *lista, const char *dpi) {
    NodoCliente *c = lista->cabeza;
    while (c) { if (strcmp(c->dpi, dpi) == 0) return c; c = c->siguiente; }
    return NULL;
}

//CLIENTES TEXTO
void lista_clientes_serializar(ListaClientes *lista, char *buf, int tam) {
    pthread_mutex_lock(&lista->mutex);
    char tmp[512];
    zstr_cpy(buf, "OK|LISTA_CLIENTES|", tam);

    NodoCliente *c = lista->cabeza;
    if (!c) {
        zstr_cat(buf, "Sin clientes registrados", tam);
    } else {
        while (c) {
            zstr_fmt(tmp, sizeof(tmp),
                     "[ID=%d|%s %s|DPI=%s|MOVIL=%s|CORREO=%s]",
                     c->id, c->nombre, c->apellidos,
                     c->dpi, c->tel_movil, c->correo);
            zstr_cat(buf, tmp, tam);
            c = c->siguiente;
        }
    }
    pthread_mutex_unlock(&lista->mutex);
}

// MENSAJES AGREGAR
int lista_mensajes_agregar(ListaMensajes *lista, int *contador,
                            int id_emisor, int id_receptor,
                            const char *contenido)
{
    pthread_mutex_lock(&lista->mutex);

    NodoMensaje *nuevo = (NodoMensaje *)malloc(sizeof(NodoMensaje));
    if (!nuevo) { pthread_mutex_unlock(&lista->mutex); return -1; }

    nuevo->id          = ++(*contador);
    nuevo->id_emisor   = id_emisor;
    nuevo->id_receptor = id_receptor;
    zstr_cpy(nuevo->contenido, contenido, sizeof(nuevo->contenido));
    zstr_timestamp(nuevo->timestamp, sizeof(nuevo->timestamp));
    nuevo->siguiente   = lista->cabeza;
    lista->cabeza      = nuevo;
    lista->cantidad++;

    pthread_mutex_unlock(&lista->mutex);
    return nuevo->id;
}

//MENSAJES RECEPTOR
void lista_mensajes_para_receptor(ListaMensajes *lista,
                                   int id_receptor,
                                   char *buf, int tam)
{
    pthread_mutex_lock(&lista->mutex);
    char tmp[700];
    zstr_fmt(buf, tam, "OK|MENSAJES_PARA_ID=%d|", id_receptor);

    NodoMensaje *m = lista->cabeza;
    int count = 0;
    while (m) {
        if (m->id_receptor == id_receptor) {
            zstr_fmt(tmp, sizeof(tmp),
                     "[MSG#%d|DE_ID=%d|%s|%s]",
                     m->id, m->id_emisor, m->timestamp, m->contenido);
            zstr_cat(buf, tmp, tam);
            count++;
        }
        m = m->siguiente;
    }
    if (count == 0) zstr_cat(buf, "Sin mensajes", tam);

    pthread_mutex_unlock(&lista->mutex);
}

//MENSAJES SERIALIZAR
void lista_mensajes_serializar(ListaMensajes *lista, char *buf, int tam) {
    pthread_mutex_lock(&lista->mutex);
    char tmp[700];
    zstr_cpy(buf, "OK|LISTA_MENSAJES|", tam);

    NodoMensaje *m = lista->cabeza;
    if (!m) {
        zstr_cat(buf, "Sin mensajes almacenados", tam);
    } else {
        while (m) {
            zstr_fmt(tmp, sizeof(tmp),
                     "[ID=%d|DE=%d|PARA=%d|%s|%s]",
                     m->id, m->id_emisor, m->id_receptor,
                     m->timestamp, m->contenido);
            zstr_cat(buf, tmp, tam);
            m = m->siguiente;
        }
    }
    pthread_mutex_unlock(&lista->mutex);
}

//PERSISTENCIA GUARDAR CLIENTES
void lista_clientes_guardar(ListaClientes *lista, const char *archivo) {
    pthread_mutex_lock(&lista->mutex);
    FILE *f = fopen(archivo, "wb");
    if (!f) { pthread_mutex_unlock(&lista->mutex); return; }

    fwrite(&lista->cantidad, sizeof(int), 1, f);

    NodoCliente *c = lista->cabeza;
    while (c) {
        RegistroCliente reg;
        reg.id = c->id;
        zstr_cpy(reg.nombre,          c->nombre,          sizeof(reg.nombre));
        zstr_cpy(reg.apellidos,       c->apellidos,       sizeof(reg.apellidos));
        zstr_cpy(reg.dpi,             c->dpi,             sizeof(reg.dpi));
        zstr_cpy(reg.domicilio,       c->domicilio,       sizeof(reg.domicilio));
        zstr_cpy(reg.tel_movil,       c->tel_movil,       sizeof(reg.tel_movil));
        zstr_cpy(reg.tel_residencial, c->tel_residencial, sizeof(reg.tel_residencial));
        zstr_cpy(reg.correo,          c->correo,          sizeof(reg.correo));
        fwrite(&reg, sizeof(RegistroCliente), 1, f);
        c = c->siguiente;
    }
    fclose(f);
    pthread_mutex_unlock(&lista->mutex);
}

//PERSISTENCIA CARGAR CLIENTES
void lista_clientes_cargar(ListaClientes *lista, int *contador,
                            const char *archivo)
{
    FILE *f = fopen(archivo, "rb");
    if (!f) return;

    int total = 0;
    if (fread(&total, sizeof(int), 1, f) != 1) { fclose(f); return; }
    *contador = total;

    RegistroCliente reg;
    while (fread(&reg, sizeof(RegistroCliente), 1, f) == 1) {
        NodoCliente *nuevo = (NodoCliente *)malloc(sizeof(NodoCliente));
        nuevo->id = reg.id;
        zstr_cpy(nuevo->nombre,          reg.nombre,          sizeof(nuevo->nombre));
        zstr_cpy(nuevo->apellidos,       reg.apellidos,       sizeof(nuevo->apellidos));
        zstr_cpy(nuevo->dpi,             reg.dpi,             sizeof(nuevo->dpi));
        zstr_cpy(nuevo->domicilio,       reg.domicilio,       sizeof(nuevo->domicilio));
        zstr_cpy(nuevo->tel_movil,       reg.tel_movil,       sizeof(nuevo->tel_movil));
        zstr_cpy(nuevo->tel_residencial, reg.tel_residencial, sizeof(nuevo->tel_residencial));
        zstr_cpy(nuevo->correo,          reg.correo,          sizeof(nuevo->correo));
        nuevo->siguiente = lista->cabeza;
        lista->cabeza    = nuevo;
        lista->cantidad++;
    }
    fclose(f);
}

//PERSISTENCIA GUARDAR MENSAJES
void lista_mensajes_guardar(ListaMensajes *lista, const char *archivo) {
    pthread_mutex_lock(&lista->mutex);
    FILE *f = fopen(archivo, "wb");
    if (!f) { pthread_mutex_unlock(&lista->mutex); return; }

    fwrite(&lista->cantidad, sizeof(int), 1, f);

    NodoMensaje *m = lista->cabeza;
    while (m) {
        RegistroMensaje reg;
        reg.id          = m->id;
        reg.id_emisor   = m->id_emisor;
        reg.id_receptor = m->id_receptor;
        zstr_cpy(reg.contenido,  m->contenido,  sizeof(reg.contenido));
        zstr_cpy(reg.timestamp,  m->timestamp,  sizeof(reg.timestamp));
        fwrite(&reg, sizeof(RegistroMensaje), 1, f);
        m = m->siguiente;
    }
    fclose(f);
    pthread_mutex_unlock(&lista->mutex);
}

//CARGAR MENSAJES
void lista_mensajes_cargar(ListaMensajes *lista, int *contador,
                            const char *archivo)
{
    FILE *f = fopen(archivo, "rb");
    if (!f) return;

    int total = 0;
    if (fread(&total, sizeof(int), 1, f) != 1) { fclose(f); return; }
    *contador = total;

    RegistroMensaje reg;
    while (fread(&reg, sizeof(RegistroMensaje), 1, f) == 1) {
        NodoMensaje *nuevo = (NodoMensaje *)malloc(sizeof(NodoMensaje));
        nuevo->id          = reg.id;
        nuevo->id_emisor   = reg.id_emisor;
        nuevo->id_receptor = reg.id_receptor;
        zstr_cpy(nuevo->contenido, reg.contenido, sizeof(nuevo->contenido));
        zstr_cpy(nuevo->timestamp, reg.timestamp, sizeof(nuevo->timestamp));
        nuevo->siguiente = lista->cabeza;
        lista->cabeza    = nuevo;
        lista->cantidad++;
    }
    fclose(f);
}