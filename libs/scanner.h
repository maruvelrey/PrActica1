//Utilitario para parsear tokens delimitados por '|'
//en los mensajes del protocolo cliente-servidor.


#ifndef SCANNER_H
#define SCANNER_H

/* Inicializa el scanner con un buffer de entrada */
void scanner_init(const char *entrada);

/* Devuelve el siguiente token (separado por '|').
   Retorna NULL si no hay mas tokens. */
char *scanner_next_token(void);

/* Devuelve el resto del buffer sin tokenizar (util para el mensaje) */
char *scanner_rest(void);

/* Utilidades de cadena */
void  str_trim(char *s);
void  str_trim_newline(char *s);
int   str_es_numero(const char *s);

#endif 