/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: controlador.c
#       Descripción: Función principal del Controlador de Reserva.
######################################################################################*/

#define _GNU_SOURCE
#include <unistd.h>
#include "controlador.h"

// Función principal del controlador
int main(int argc, char *argv[])
{

    horaIni = 0;
    horaFin = 0;
    segHoras = 0;
    aforo = 0;
    int opt;
    // Procesamiento de argumentos de línea de comandos
    while ((opt = getopt(argc, argv, "i:f:s:t:p:")) != -1)
    {
        switch (opt)
        {
        case 'i':
            horaIni = atoi(optarg); // Hora inicial
            break;
        case 'f':
            horaFin = atoi(optarg); // Hora final
            break;
        case 's':
            segHoras = atoi(optarg); // Duración de la hora en segundos
            break;
        case 't':
            aforo = atoi(optarg); // Aforo máximo
            break;
        case 'p':
            strncpy(pipeRecibe, optarg, sizeof(pipeRecibe) - 1);
            pipeRecibe[sizeof(pipeRecibe) - 1] = 0; // Pipe de recepción
            break;
        default:
            break;
        }
    }

    // Validación de parámetros (Verificando que se hayan pasado todos los requeridos)
    if (horaIni == 0 || horaFin == 0 || segHoras == 0 || aforo == 0 || pipeRecibe[0] == 0)
    {
        fprintf(stderr, "Error: Faltan argumentos requeridos.\n");
        return 1;
    }

    // Validación de rango de horas 
    if (horaIni < 7 || horaIni > 19)
    {
        fprintf(stderr, "Error: Hora inicial fuera de rango (7-19).\n");
        return 1;
    }
    if (horaFin < 7 || horaFin > 19)
    {
        fprintf(stderr, "Error: Hora final fuera de rango (7-19).\n");
        return 1;
    }
    if (horaIni >= horaFin)
    {
        fprintf(stderr, "Error: Horas inicial (%d) debe ser menor a hora final (%d).\n", horaIni, horaFin);
        return 1;
    }
    if (segHoras <= 0)
    {
        fprintf(stderr, "Error: segHoras debe ser positivo.\n");
        return 1;
    }
    if (aforo <= 0)
    {
        fprintf(stderr, "Error: Aforo debe ser positivo.\n");
        return 1;
    }

    // Inicializa el estado del controlador
    horaActual = horaIni;
    for (int i = 0; i < HOURS; ++i)
        ocupacion[i] = 0;
    simulacion_activa = 1; // Bandera de control para los hilos

    // Inicialización de hilos
    pthread_t rtid, ctid;

    // Hilo Lector (maneja mensajes de agentes)
    if (pthread_create(&rtid, NULL, hiloLector, NULL) != 0)
    {
        perror("pthread_create hilo_lector");
        cleanup();
        return 1;
    }

    // Hilo Reloj (maneja el avance de la simulación)
    if (pthread_create(&ctid, NULL, hiloReloj, NULL) != 0)
    {
        perror("pthread_create hilo_reloj");
        // En caso de error, intentar detener el hilo lector
        pthread_cancel(rtid);
        cleanup();
        return 1;
    }

    // Esperar a que el hilo reloj termine (fin de la simulación)
    pthread_join(ctid, NULL);

    // Esperar a que el hilo lector termine
    pthread_join(rtid, NULL);

    // Finalización: Reporte y limpieza
    reporteFinal();
    cleanup();

    return 0;
}