CC = gcc
CFLAGS = -Wall -O2
LIBS = -lpthread
SHARED = bin/lista.c bin/scanner.c bin/zstring.c 

all: servidor cliente
    gcc $(CFLAGS) -o servidor servidor.c $(SHARED) $(LIBS)
    gcc $(CFLAGS) -o cliente cliente.c bin/scanner.c bin/zstring.c $(LIBS)
    @echo "Listo. Ejecuta ./servidor y ./cliente"

clean:
    rm -f servidor cliente archivos/clientes.dat archivos/mensajes.dat

.PHONY: all clean