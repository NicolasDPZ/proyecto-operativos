#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa:Makefile 
#       Descripcion: Makefile completo para que realice la ejecucion automatica del codigo.
######################################################################################


CC = gcc
CFLAGS = -Wall -Wextra -pthread -g

#crea todos los archivos ejecutables
all: controlador agente

#crea solamente para comtrolador
controlador:
	$(CC) $(CFLAGS) controlador.c controladorFunc.c -o controlador
#crea solamente para agente
agente:
	$(CC) $(CFLAGS) agente.c agenteFunc.c -o agente
#limpiar los ejecutables
clean:
	rm -f controlador agente *.o
