//Funciones seguras para manejo de cadenas de caracteres

#ifndef ZSTRING_H
#define ZSTRING_H

#include <stddef.h>

//Copia segura
void zstr_cpy( char *dst, const char *src, size_t tam );

//Concatenación segura
void zstr_cat( char *dst, const char *src, size_t tam_dst );

//Formato seguro
int  zstr_fmt( char *dst, size_t tam, const char *fmt, ... );

//Comparación
int  zstr_icmp( const char *a, const char *b );

//Retorna 1
int  zstr_vacia( const char *s );

//Genera
void zstr_timestamp( char *buf, size_t tam );

#endif