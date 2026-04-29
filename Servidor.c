//SERVIDOR (RAÍZ DEL PROYECTO)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "libs/estructura.h"
#include "libs/lista.h"
#include "libs/scanner.h"
#include "libs/zstring.h"

/* ── Configuracion ── */
#define PUERTO           8080
#define MAX_CONEXIONES   50
#define BUF_SIZE         4096
#define ARCHIVO_CLIENTES "archivos/clientes.dat"
#define ARCHIVO_MENSAJES "archivos/mensajes.dat"

/* ── Estado global del servidor ── */
static ListaClientes clientes;
static ListaMensajes mensajes;
static int           contador_clientes = 0;
static int           contador_mensajes = 0;
/* Mutex para los contadores */
static pthread_mutex_t mutex_contadores = PTHREAD_MUTEX_INITIALIZER;

/* ── Prototipos ── */
void *manejar_cliente(void *arg);
void  procesar_crear_cliente   (char *params, char *resp);
void  procesar_enviar_mensaje  (char *params, char *resp);
void  procesar_obtener_mensajes(char *params, char *resp);
void  procesar_lista           (char *params, char *resp);

// MAIN
int main(void) {
    int    fd_srv, fd_cli;
    struct sockaddr_in dir_srv, dir_cli;
    socklen_t tam_cli = sizeof(dir_cli);
    pthread_t hilo;

    printf("*************************************************\n");
    printf("  SERVIDOR TELECOMUNICACIONES - v2.0 (modular)  \n");
    printf("  Puerto: %d | pthreads | Persistencia binaria  \n", PUERTO);
    printf("*************************************************\n");

    /* Inicializar listas */
    lista_clientes_init(&clientes);
    lista_mensajes_init(&mensajes);

    /* Cargar datos previos */
    lista_clientes_cargar(&clientes, &contador_clientes, ARCHIVO_CLIENTES);
    lista_mensajes_cargar(&mensajes, &contador_mensajes, ARCHIVO_MENSAJES);
    printf("[INFO] Clientes en memoria: %d | Mensajes: %d\n\n",
           contador_clientes, contador_mensajes);

    /* Crear socket TCP */
    fd_srv = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_srv < 0) { perror("[ERROR] socket"); exit(1); }

    int opt = 1;
    setsockopt(fd_srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    dir_srv.sin_family      = AF_INET;
    dir_srv.sin_addr.s_addr = INADDR_ANY;
    dir_srv.sin_port        = htons(PUERTO);

    if (bind(fd_srv, (struct sockaddr *)&dir_srv, sizeof(dir_srv)) < 0)
        { perror("[ERROR] bind"); exit(1); }
    if (listen(fd_srv, MAX_CONEXIONES) < 0)
        { perror("[ERROR] listen"); exit(1); }

    printf("[SERVIDOR] Escuchando en puerto %d...\n", PUERTO);

    /* Bucle: aceptar y despachar un hilo por cliente */
    while (1) {
        fd_cli = accept(fd_srv, (struct sockaddr *)&dir_cli, &tam_cli);
        if (fd_cli < 0) { perror("[WARN] accept"); continue; }

        printf("[CONN] %s:%d -> fd=%d\n",
               inet_ntoa(dir_cli.sin_addr), ntohs(dir_cli.sin_port), fd_cli);

        ArgHilo *arg = (ArgHilo *)malloc(sizeof(ArgHilo));
        arg->fd_cliente         = fd_cli;
        arg->clientes           = &clientes;
        arg->mensajes           = &mensajes;
        arg->contador_clientes  = &contador_clientes;
        arg->contador_mensajes  = &contador_mensajes;

        if (pthread_create(&hilo, NULL, manejar_cliente, arg) != 0) {
            perror("[ERROR] pthread_create");
            close(fd_cli);
            free(arg);
        } else {
            pthread_detach(hilo);
        }
    }

    close(fd_srv);
    return 0;
}

//HILO: Atiende a un cliente 
void *manejar_cliente(void *arg) {
    ArgHilo *a = (ArgHilo *)arg;
    int fd     = a->fd_cliente;
    free(a);  

    /* Re-acceder via punteros globales directamente */
    char buf[BUF_SIZE];
    char resp[BUF_SIZE];

    while (1) {
        memset(buf,  0, BUF_SIZE);
        memset(resp, 0, BUF_SIZE);

        int bytes = recv(fd, buf, BUF_SIZE - 1, 0);
        if (bytes <= 0) break;

        buf[bytes] = '\0';
        str_trim_newline(buf);

        printf("[HILO %lu] <- %s\n", (unsigned long)pthread_self(), buf);

        /* Separar comando del resto */
        scanner_init(buf);
        char *cmd    = scanner_next_token();
        char *params = scanner_rest();

        if (!cmd || zstr_vacia(cmd)) {
            zstr_cpy(resp, "ERROR|Comando vacio", BUF_SIZE);
        } else if (strcmp(cmd, "CREAR_CLIENTE")    == 0) {
            procesar_crear_cliente(params, resp);
        } else if (strcmp(cmd, "ENVIAR_MENSAJE")   == 0) {
            procesar_enviar_mensaje(params, resp);
        } else if (strcmp(cmd, "OBTENER_MENSAJES") == 0) {
            procesar_obtener_mensajes(params, resp);
        } else if (strcmp(cmd, "LISTA")            == 0) {
            procesar_lista(params, resp);
        } else {
            zstr_fmt(resp, BUF_SIZE, "ERROR|Comando desconocido: %s", cmd);
        }

        zstr_cat(resp, "\n", BUF_SIZE);
        send(fd, resp, strlen(resp), 0);
        printf("[HILO %lu] -> %s", (unsigned long)pthread_self(), resp);
    }

    printf("[HILO %lu] Desconectado. fd=%d\n",
           (unsigned long)pthread_self(), fd);
    close(fd);
    return NULL;
}

//CREAR CLIENTE: Nombre|Apellido|DPI|Domicilio|TelMov|TelRes|Correo
void procesar_crear_cliente(char *params, char *resp) {
    if (!params || zstr_vacia(params)) {
        zstr_cpy(resp, "ERROR|Parametros requeridos para CREAR_CLIENTE", BUF_SIZE);
        return;
    }
    scanner_init(params);
    char *nombre    = scanner_next_token();
    char *apellidos = scanner_next_token();
    char *dpi       = scanner_next_token();
    char *domicilio = scanner_next_token();
    char *tel_mov   = scanner_next_token();
    char *tel_res   = scanner_next_token();
    char *correo    = scanner_next_token();

    if (!nombre || !apellidos || !dpi || !domicilio ||
        !tel_mov || !tel_res  || !correo)
    {
        zstr_cpy(resp, "ERROR|Faltan campos en CREAR_CLIENTE", BUF_SIZE);
        return;
    }

    pthread_mutex_lock(&mutex_contadores);
    int id = lista_clientes_agregar(&clientes, &contador_clientes,
                                    nombre, apellidos, dpi, domicilio,
                                    tel_mov, tel_res, correo);
    pthread_mutex_unlock(&mutex_contadores);

    if (id == -1) {
        zstr_cpy(resp, "ERROR|DPI ya registrado o error de memoria", BUF_SIZE);
        return;
    }

    lista_clientes_guardar(&clientes, ARCHIVO_CLIENTES);
    zstr_fmt(resp, BUF_SIZE, "OK|ID_CLIENTE=%d|%s %s registrado", id, nombre, apellidos);
    printf("[OK] CREAR_CLIENTE id=%d dpi=%s\n", id, dpi);
}

//ENVIAR MENSAJE: ID_Emisor|ID_Receptor|Mensaje
void procesar_enviar_mensaje(char *params, char *resp) {
    if (!params || zstr_vacia(params)) {
        zstr_cpy(resp, "ERROR|Parametros requeridos para ENVIAR_MENSAJE", BUF_SIZE);
        return;
    }
    scanner_init(params);
    char *s_emisor   = scanner_next_token();
    char *s_receptor = scanner_next_token();
    char *contenido  = scanner_rest();

    if (!s_emisor || !s_receptor || !contenido || zstr_vacia(contenido)) {
        zstr_cpy(resp, "ERROR|Faltan campos en ENVIAR_MENSAJE", BUF_SIZE);
        return;
    }
    if (!str_es_numero(s_emisor) || !str_es_numero(s_receptor)) {
        zstr_cpy(resp, "ERROR|IDs deben ser numericos", BUF_SIZE);
        return;
    }

    int id_emisor   = atoi(s_emisor);
    int id_receptor = atoi(s_receptor);

    /* Verificar que ambos clientes existen */
    pthread_mutex_lock(&clientes.mutex);
    NodoCliente *emisor   = lista_clientes_buscar_id(&clientes, id_emisor);
    NodoCliente *receptor = lista_clientes_buscar_id(&clientes, id_receptor);
    pthread_mutex_unlock(&clientes.mutex);

    if (!emisor)   { zstr_cpy(resp, "ERROR|ID emisor no existe",   BUF_SIZE); return; }
    if (!receptor) { zstr_cpy(resp, "ERROR|ID receptor no existe", BUF_SIZE); return; }

    pthread_mutex_lock(&mutex_contadores);
    int id_msg = lista_mensajes_agregar(&mensajes, &contador_mensajes,
                                        id_emisor, id_receptor, contenido);
    pthread_mutex_unlock(&mutex_contadores);

    lista_mensajes_guardar(&mensajes, ARCHIVO_MENSAJES);
    zstr_fmt(resp, BUF_SIZE, "OK|MSG_ID=%d|Almacenado de ID=%d a ID=%d",
             id_msg, id_emisor, id_receptor);
}

//OBTENER MENSAJE: ID_Cliente
void procesar_obtener_mensajes(char *params, char *resp) {
    if (!params || zstr_vacia(params)) {
        zstr_cpy(resp, "ERROR|Falta ID de cliente", BUF_SIZE);
        return;
    }
    str_trim(params);
    if (!str_es_numero(params)) {
        zstr_cpy(resp, "ERROR|ID debe ser numerico", BUF_SIZE);
        return;
    }

    int id = atoi(params);

    pthread_mutex_lock(&clientes.mutex);
    NodoCliente *c = lista_clientes_buscar_id(&clientes, id);
    pthread_mutex_unlock(&clientes.mutex);

    if (!c) { zstr_cpy(resp, "ERROR|Cliente no encontrado", BUF_SIZE); return; }

    lista_mensajes_para_receptor(&mensajes, id, resp, BUF_SIZE);
}

//LISTA C o LISTA M
void procesar_lista(char *params, char *resp) {
    if (!params || zstr_vacia(params)) {
        zstr_cpy(resp, "ERROR|Especifique C (clientes) o M (mensajes)", BUF_SIZE);
        return;
    }
    str_trim(params);
    char codigo = params[0];

    if (codigo == 'C' || codigo == 'c') {
        lista_clientes_serializar(&clientes, resp, BUF_SIZE);
    } else if (codigo == 'M' || codigo == 'm') {
        lista_mensajes_serializar(&mensajes, resp, BUF_SIZE);
    } else {
        zstr_fmt(resp, BUF_SIZE,
                 "ERROR|Codigo '%c' invalido. Use C o M", codigo);
    }
}