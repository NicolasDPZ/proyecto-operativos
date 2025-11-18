/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: controlador.h
#       Descripción: Definiciones y declaraciones para el controlador de reservas
######################################################################################*/

#ifndef CONTROLADOR_H
#define CONTROLADOR_H

// se incluyen las interfaces para que el programa funcione adecuadamente
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

// definiciones de constantes necesarias para el funcionamiento del controlador
#define MAX_LINE 256
#define MAX_NAME 64
#define HOURS 24
#define AGENT_PIPE_PREFIX "/tmp/agent_"
// estructuras para almacenar las reservas
typedef struct Reserva
{
    char familia[MAX_NAME];
    char agente[MAX_NAME];
    int inicio;
    int personas;
    int end;
    struct Reserva *next;
} Reserva;

// variables globales necesarias para el funcionamiento del controlador
extern int horaIni;
extern int horaFin;
extern int segHoras;
extern int aforo;
extern volatile int horaActual;
extern char pipeRecibe[128];
extern volatile int simulacion_activa;

// estructura para almacenar la ocupacion por hora y las reservas
extern int ocupacion[HOURS];
extern Reserva *reservas;

// mutexes para proteger las estructuras compartidas ocupacion y reservas
extern pthread_mutex_t occ_lock;
extern pthread_mutex_t res_lock;
extern pthread_mutex_t stats_lock; // mutex para proteger las estadisticas

// Firmas para las funciones correspondientes a usar
void agregarReserva(const char *familia, const char *agente, int inicio, int personas);
void eliminarFinalizadas(int hora_actual);
int hayCupo(int hora, int personas);
int establecerReserva(int hora, int personas);
void enviarAagente(const char *pipeAgente, const char *msg);
void manejarMensaje(const char *linea);
void *hiloLector(void *arg);
void *hiloReloj(void *arg);
void reporteFinal();
void cleanup();

#endif
