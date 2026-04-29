/*
 * bin/zstring.c
 * Implementacion de operaciones seguras sobre cadenas.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>
#include "../libs/zstring.h"

/* ── Copia segura con garantia de nulo terminal ── */
void zstr_cpy(char *dst, const char *src, size_t tam) {
    if (!dst || tam == 0) return;
    strncpy(dst, src ? src : "", tam - 1);
    dst[tam - 1] = '\0';
}

/* ── Concatenacion segura ── */
void zstr_cat(char *dst, const char *src, size_t tam_dst) {
    if (!dst || !src || tam_dst == 0) return;
    size_t len = strlen(dst);
    if (len >= tam_dst - 1) return;
    strncat(dst, src, tam_dst - len - 1);
}

/* ── Formato seguro ── */
int zstr_fmt(char *dst, size_t tam, const char *fmt, ...) {
    if (!dst || tam == 0) return -1;
    va_list args;
    va_start(args, fmt);
    int r = vsnprintf(dst, tam, fmt, args);
    va_end(args);
    dst[tam - 1] = '\0';
    return r;
}

/* ── Comparacion insensible a mayusculas ── */
int zstr_icmp(const char *a, const char *b) {
    if (!a || !b) return -1;
    return strcasecmp(a, b);
}

/* ── Verificar si es vacia o solo espacios ── */
int zstr_vacia(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

/* ── Generar timestamp actual ── */
void zstr_timestamp(char *buf, size_t tam) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, tam, "%Y-%m-%d %H:%M:%S", tm_info);
}
