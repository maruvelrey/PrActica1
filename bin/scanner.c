/*
 * bin/scanner.c
 * Implementacion del scanner de tokens para el protocolo.
 * Parsea mensajes con formato: COMANDO|param1|param2|...
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../libs/scanner.h"

/* Buffer interno del scanner */
static char  _buffer[4096];
static char *_pos = NULL;

/* ── Inicializar con cadena de entrada ── */
void scanner_init(const char *entrada) {
    strncpy(_buffer, entrada, sizeof(_buffer) - 1);
    _buffer[sizeof(_buffer) - 1] = '\0';
    _pos = _buffer;
}

/* ── Siguiente token separado por '|' ── */
char *scanner_next_token(void) {
    if (!_pos || *_pos == '\0') return NULL;

    char *inicio = _pos;
    char *sep    = strchr(_pos, '|');

    if (sep) {
        *sep = '\0';
        _pos = sep + 1;
    } else {
        /* Ultimo token: avanzar al final */
        _pos = _pos + strlen(_pos);
    }

    /* Trim de salto de linea al final del token */
    int len = strlen(inicio);
    while (len > 0 && (inicio[len-1] == '\n' || inicio[len-1] == '\r'))
        inicio[--len] = '\0';

    return inicio;
}

/* ── Resto del buffer (para el campo "mensaje" que puede tener '|') ── */
char *scanner_rest(void) {
    if (!_pos || *_pos == '\0') return NULL;
    /* Trim de salto de linea al final */
    int len = strlen(_pos);
    while (len > 0 && (_pos[len-1] == '\n' || _pos[len-1] == '\r'))
        _pos[--len] = '\0';
    return _pos;
}

/* ── Eliminar espacios y saltos al inicio y final ── */
void str_trim(char *s) {
    if (!s) return;
    /* Derecha */
    int len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len-1]))
        s[--len] = '\0';
    /* Izquierda */
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

/* ── Solo eliminar saltos de linea ── */
void str_trim_newline(char *s) {
    if (!s) return;
    int len = strlen(s);
    while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r'))
        s[--len] = '\0';
}

/* ── Verificar si string es numero entero ── */
int str_es_numero(const char *s) {
    if (!s || *s == '\0') return 0;
    const char *p = s;
    if (*p == '-') p++;
    while (*p) {
        if (!isdigit((unsigned char)*p)) return 0;
        p++;
    }
    return 1;
}