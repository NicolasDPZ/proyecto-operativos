/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: agente.h
#       Descripción: contiene las declaraciones y interfaces para los procesos del cliente
#       como agente de reserva que solicitan al controlador.
######################################################################################*/

#ifndef AGENTE_H
#define AGENTE_H

// declaracion de las interfaces necesarias para el correcto funcionamiento del codigo
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

// crea los nombres de los pipes para los agentes
#define AGENT_PIPE_PREFIX "/tmp/agent_"
// tamaño maximo para una linea leida o envidada
#define MAX_AG_LINE 256
// define el tamaño maximo para el nombre de un agente
#define MAX_AG_NAME 64

// identificador del nombre del agente para evitart conflictos entre ellos se usa para -s
extern char nombreAgente[MAX_AG_NAME];
// se establece para el archivo csv con las solicitudes correspondientes se usa para -a
extern char formato[256];
// se establece para buscar el pipe del controlador donde de envian los mensajes se usa para -p
extern char pipeRecibe[128];
// pipe privado del agente para recibir respuestas del controlador 
extern char agentPipe[MAX_AG_LINE];

// firmas de las funciones utilizadas para el funcionamiento del agente
void registrarAgente();
void procesarRequerimiento();
void cleanupAgente(); // Agregada función de limpieza para el pipe privado 

#endif // AGENTE_H