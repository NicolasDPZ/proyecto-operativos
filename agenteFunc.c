/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: agenteFunc.c
#       Descripción: Este archivo implementa la logica de las funcionalidades del
#       servidor como cliente que solicita reservas al controlador
######################################################################################*/

#define _GNU_SOURCE
#include "agente.h"

// inicializa las variables globales
char nombreAgente[MAX_AG_NAME] = {0};
char formato[256] = {0};
char pipeRecibe[128] = "/tmp/pipeRecibe";
char agentPipe[MAX_AG_LINE] = {0}; // Declaración para el pipe privado del agente

// Variable para almacenar la hora actual del sistema
static int horaActualSistema = -1;

// enviar el mensaje al controlador
static int enviarControlador(const char *line)
{
    int fd = open(pipeRecibe, O_WRONLY);
    if (fd < 0)
        return -1;
    write(fd, line, strlen(line));
    write(fd, "\n", 1);
    close(fd);
    return 0;
}

// funcion para registrar el agente en el controlador
void registrarAgente()
{
    snprintf(agentPipe, sizeof(agentPipe) - 1, "%s%s", AGENT_PIPE_PREFIX, nombreAgente);
    agentPipe[sizeof(agentPipe) - 1] = 0;
    unlink(agentPipe);
    if (mkfifo(agentPipe, 0666) != 0 && errno != EEXIST)
    {
        perror("mkfifo agente");
        exit(1);
    }
    char reg[512];
    // Envía nombre del agente y el nombre del pipe de respuesta
    snprintf(reg, sizeof(reg) - 1, "REGISTER;%s;%s", nombreAgente, agentPipe);
    reg[sizeof(reg) - 1] = 0;
    if (enviarControlador(reg) != 0)
    {
        fprintf(stderr, "No se pudo contactar controlador, revise que esté corriendo y pipe %s exista\n", pipeRecibe);
        unlink(agentPipe);
        exit(1);
    }

    // Esperar respuesta en agentPipe
    int fd = open(agentPipe, O_RDONLY);
    if (fd < 0)
    {
        perror("open agentPipe");
        unlink(agentPipe);
        exit(1);
    }// Lee la respuesta
    FILE *f = fdopen(fd, "r");
    if (!f)
    {
        close(fd);
        perror("fdopen");
        unlink(agentPipe);
        exit(1);
    }
    // Procesar respuesta de registro
    char line[MAX_AG_LINE];
    if (fgets(line, sizeof(line), f))
    {
        line[strcspn(line, "\r\n")] = 0;
        printf("Agente %s: Respuesta de registro: %s\n", nombreAgente, line);
        // Procesar la hora actual del sistema
        char copy[MAX_AG_LINE];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = 0;
        char *saveptr;
        strtok_r(copy, ";", &saveptr);               // RESPONSE
        strtok_r(NULL, ";", &saveptr);               // REGISTERED
        char *h_str = strtok_r(NULL, ";", &saveptr); // Hora actual

        if (h_str)
        {
            horaActualSistema = atoi(h_str);
            printf("Agente %s: Hora inicial de la simulación recibida: %d:00\n", nombreAgente, horaActualSistema);
        }
    }
    else
    {
        fprintf(stderr, "Agente %s: No se recibió respuesta de registro del controlador.\n", nombreAgente);
    }
    fclose(f);
}

// Limpieza de recursos del agente
void cleanupAgente()
{
    printf("Agente %s: Finalizando y limpiando pipe privado %s.\n", nombreAgente, agentPipe);
    unlink(agentPipe);
}

// Implementación de procesarRequerimiento
void procesarRequerimiento()
{// Abrir el archivo CSV de solicitudes
    FILE *file = fopen(formato, "r");
    if (!file)
    {
        perror("Error al abrir archivo de solicitudes");
        return;
    }

    char line[MAX_AG_LINE];
    // Leer línea por línea el archivo CSV (familia,hora,personas)
    while (fgets(line, sizeof(line), file))
    {
        line[strcspn(line, "\r\n")] = 0; // Limpiar nueva línea
        if (strlen(line) == 0)
            continue;
        char copy[MAX_AG_LINE];// Copia para tokenizar
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = 0;
        char *fam = strtok(copy, ",");
        char *hs = strtok(NULL, ",");
        char *ps = strtok(NULL, ",");

        if (!fam || !hs || !ps)
        {// Formato incorrecto
            fprintf(stderr, "Agente %s ADVERTENCIA: Línea con formato incorrecto en el archivo CSV: %s\n", nombreAgente, line);
            continue;
        }
        // Convertir hora y personas a enteros
        int hour = atoi(hs);
        int people = atoi(ps);

        printf("Agente %s: Solicitando reserva para familia %s a las %d:00 con %d personas.\n",
               nombreAgente, fam, hour, people);

        // Notificación de hora extemporánea
        if (horaActualSistema != -1 && hour < horaActualSistema)
        {
            printf("Agente %s ADVERTENCIA: Solicitud para familia %s a la hora %d es extemporánea (hora actual: %d)\n",
                   nombreAgente, fam, hour, horaActualSistema);
        }

        char req[512];
        // Formato: REQUEST;familia;horaInicio;personas;nombreAgente;pipeAgente 
        snprintf(req, sizeof(req) - 1, "REQUEST;%s;%d;%d;%s;%s", fam, hour, people, nombreAgente, agentPipe);
        req[sizeof(req) - 1] = 0;

        if (enviarControlador(req) != 0)
        {
            fprintf(stderr, "Agente %s Error enviando request al controlador.\n", nombreAgente);
            continue;
        }

        /* Esperar respuesta en agentPipe */
        int fd = open(agentPipe, O_RDONLY); // Bloquea hasta que el controlador envíe una respuesta
        if (fd < 0)
        {
            perror("open agentPipe resp");
            sleep(1);
            continue;
        }
        // Lee la respuesta
        FILE *fr = fdopen(fd, "r");
        if (!fr)
        {
            close(fd);
            perror("fdopen agentPipe resp");
            sleep(1);
            continue;
        }

        char resp[MAX_AG_LINE];
        if (fgets(resp, sizeof(resp), fr))
        {
            resp[strcspn(resp, "\r\n")] = 0;
            printf("Agente %s Respuesta: %s\n", nombreAgente, resp);
        }
        else
        {
            fprintf(stderr, "Agente %s: No se recibió respuesta para la solicitud de %s.\n", nombreAgente, fam);
        }

        fclose(fr);

        sleep(2); // esperar 2 segundos entre peticiones
    }

    fclose(file);
    printf("Agente %s: Archivo de solicitudes procesado.\n", nombreAgente);
}