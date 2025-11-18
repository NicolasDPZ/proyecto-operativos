/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: agente.c
#       Descripción: Funcion principal del agente
######################################################################################*/

// se incluyen las interfaces y llamados a agente.h
#define _GNU_SOURCE
#include <unistd.h>
#include "agente.h"

// funcion main para el agente
int main(int argc, char *argv[])
{
    int opt;
    // seleccion de los argumentos
    while ((opt = getopt(argc, argv, "s:a:p:")) != -1)
    {
        switch (opt)
        {
        // indica el nombre del agente
        case 's':
            strncpy(nombreAgente, optarg, MAX_AG_NAME - 1);
            nombreAgente[MAX_AG_NAME - 1] = 0;
            break;
        // indica el formato de la solicitud
        case 'a':
            strncpy(formato, optarg, sizeof(formato) - 1);
            formato[sizeof(formato) - 1] = 0;
            break;
        // indica el nombre del pipe por el que navegan los agentes
        case 'p':
            strncpy(pipeRecibe, optarg, sizeof(pipeRecibe) - 1);
            pipeRecibe[sizeof(pipeRecibe) - 1] = 0;
            break;
        default:
            return 1;
        }
    }

    // validacion de los parametros 
    if (nombreAgente[0] == 0 || formato[0] == 0 || pipeRecibe[0] == 0)
    {
        fprintf(stderr, "Error: Faltan parámetros requeridos.\n");
        return 1;
    }

    // 1. Registro del agente
    registrarAgente();

    // 2. Procesamiento de solicitudes 
    procesarRequerimiento();

    // 3. Limpieza de recursos 
    cleanupAgente();

    return 0;
}