#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include "libs/estructura.h"
#include "libs/scanner.h"
#include "libs/zstring.h"

/* ── Configuracion ── */
#define SERVIDOR_IP     "127.0.0.1"
#define SERVIDOR_PUERTO  8080
#define BUF_SIZE         4096

/* ── Prototipos ── */
int   conectar(void);
int   enviar_comando(int fd, const char *cmd, char *resp);
void  ejecutar_estresar(const char *params);
void *hilo_estres(void *arg);
void  mostrar_ayuda(void);

// MAIN 
int main(void) {
    char input[BUF_SIZE];
    char resp [BUF_SIZE];

    printf("*************************************************\n");
    printf("  CLIENTE TELECOMUNICACIONES              \n");
    printf("  Servidor: %s:%d                           \n",
           SERVIDOR_IP, SERVIDOR_PUERTO);
    printf("*************************************************\n");
    mostrar_ayuda();

    while (1) {
        printf("\n> ");
        fflush(stdout);
        if (!fgets(input, BUF_SIZE, stdin)) break;

        str_trim_newline(input);
        str_trim(input);
        if (strlen(input) == 0)          continue;
        if (strcmp(input, "salir") == 0) { printf("Hasta luego.\n"); break; }
        if (strcmp(input, "ayuda") == 0) { mostrar_ayuda(); continue; }

        /* ESTRESAR tiene manejo especial (lanza hilos) */
        if (strncmp(input, "ESTRESAR|", 9) == 0) {
            ejecutar_estresar(input + 9);
            continue;
        }

        /* Cualquier otro comando: conectar → enviar → respuesta → cerrar */
        int fd = conectar();
        if (fd < 0) {
            fprintf(stderr, "[ERROR] No se puede conectar a %s:%d\n",
                    SERVIDOR_IP, SERVIDOR_PUERTO);
            continue;
        }

        memset(resp, 0, BUF_SIZE);
        if (enviar_comando(fd, input, resp) == 0)
            printf("[RESP] %s\n", resp);

        close(fd);
    }
    return 0;
}

//CONCECTAR AL SERVIDOR
int conectar(void) {
    struct sockaddr_in dir;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    dir.sin_family      = AF_INET;
    dir.sin_port        = htons(SERVIDOR_PUERTO);
    dir.sin_addr.s_addr = inet_addr(SERVIDOR_IP);

    if (connect(fd, (struct sockaddr *)&dir, sizeof(dir)) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

//ENVIAR COMANDO Y RECIBIR RESPUESTA
int enviar_comando(int fd, const char *cmd, char *resp) {
    char buf[BUF_SIZE];
    zstr_fmt(buf, BUF_SIZE, "%s\n", cmd);

    if (send(fd, buf, strlen(buf), 0) < 0) {
        zstr_cpy(resp, "ERROR|Fallo al enviar", BUF_SIZE);
        return -1;
    }
    int bytes = recv(fd, resp, BUF_SIZE - 1, 0);
    if (bytes <= 0) { zstr_cpy(resp, "ERROR|Sin respuesta", BUF_SIZE); return -1; }
    resp[bytes] = '\0';
    str_trim_newline(resp);
    return 0;
}

//HILO ESTRES: Conexión independiente por hilo
void *hilo_estres(void *arg) {
    ArgEstres *a = (ArgEstres *)arg;
    char cmd [BUF_SIZE];
    char resp[BUF_SIZE];

    zstr_fmt(cmd, BUF_SIZE, "ENVIAR_MENSAJE|%d|%d|%s [hilo#%d]",
             a->id_emisor, a->id_receptor, a->mensaje, a->id_thread);

    int fd = conectar();
    if (fd < 0) {
        printf("[ESTRESAR][Hilo %3d] ERROR: sin conexion\n", a->id_thread);
        free(a);
        return NULL;
    }

    memset(resp, 0, BUF_SIZE);
    enviar_comando(fd, cmd, resp);
    printf("[ESTRESAR][Hilo %3d] %s\n", a->id_thread, resp);
    close(fd);
    free(a);
    return NULL;
}

//ESTRESAR: N|ID_Emisor|ID_Receptor|Mensaje
void ejecutar_estresar(const char *params) {
    char copia[BUF_SIZE];
    zstr_cpy(copia, params, BUF_SIZE);

    scanner_init(copia);
    char *s_n        = scanner_next_token();
    char *s_emisor   = scanner_next_token();
    char *s_receptor = scanner_next_token();
    char *mensaje    = scanner_rest();

    if (!s_n || !s_emisor || !s_receptor || !mensaje) {
        printf("[ERROR] ESTRESAR|N|ID_Emisor|ID_Receptor|Mensaje\n");
        return;
    }

    int n          = atoi(s_n);
    int id_emisor  = atoi(s_emisor);
    int id_receptor= atoi(s_receptor);

    if (n < 1 || n > 1000) { printf("[ERROR] N entre 1 y 1000\n"); return; }

    printf("[ESTRESAR] Lanzando %d hilos concurrentes...\n", n);

    pthread_t *hilos = malloc(sizeof(pthread_t) * n);
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    for (int i = 0; i < n; i++) {
        ArgEstres *a    = malloc(sizeof(ArgEstres));
        a->id_thread    = i + 1;
        a->id_emisor    = id_emisor;
        a->id_receptor  = id_receptor;
        zstr_cpy(a->mensaje, mensaje, sizeof(a->mensaje));
        pthread_create(&hilos[i], NULL, hilo_estres, a);
    }

    for (int i = 0; i < n; i++) pthread_join(hilos[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double elapsed = (t1.tv_sec  - t0.tv_sec) +
                     (t1.tv_nsec - t0.tv_nsec) / 1e9;

    printf("[ESTRESAR] %d peticiones en %.3f s (%.1f req/s)\n",
           n, elapsed, n / elapsed);
    free(hilos);
}

/* ── Menu de ayuda ── */
void mostrar_ayuda(void) {
    printf("\nCOMANDOS:\n");
    printf("  CREAR_CLIENTE|Nombre|Apellidos|DPI|Domicilio|TelMovil|TelRes|Correo\n");
    printf("  ENVIAR_MENSAJE|ID_Emisor|ID_Receptor|Mensaje\n");
    printf("  OBTENER_MENSAJES|ID_Cliente\n");
    printf("  LISTA|C          (clientes)\n");
    printf("  LISTA|M          (mensajes)\n");
    printf("  ESTRESAR|N|ID_Emisor|ID_Receptor|Mensaje\n");
    printf("  ayuda | salir\n");
}