/*#######################################################################################
#       Fecha: 17-nov-2025
#       Autor: nicolas David Perdigon
#       Docente: J. Corredor
#       Programa: controladorFunc.c
#       Descripción: Implementación completa de las funcionalidades del controlador de reservas
######################################################################################*/

#define _GNU_SOURCE
#include "controlador.h"

// Configuración inicial y variables globales
int horaIni = 7;
int horaFin = 19;
int segHoras = 2;
int aforo = 20;
volatile int horaActual = 7;
char pipeRecibe[128] = "/tmp/pipeRecibe";
volatile int simulacion_activa = 1; // Bandera para controlar la ejecución de los hilos 

// inicializa el buffer para la lectura de lineas
int ocupacion[HOURS] = {0};
Reserva *reservas = NULL;

// mutexes para proteger las estructuras compartidas de ocupacion y reservas
pthread_mutex_t occ_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t res_lock = PTHREAD_MUTEX_INITIALIZER;

// estadisticas para el reporte final
static int statsNegadas = 0;
static int statsAceptadas = 0;
static int statsReprogramadas = 0;
pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;

// funcion para agregar reserva a la lista enlazada
void agregarReserva(const char *familia, const char *agente, int inicio, int personas)
{
    // ... (código existente)
    Reserva *r = malloc(sizeof(Reserva));
    if (!r)
        return;
    strncpy(r->familia, familia, MAX_NAME - 1);
    r->familia[MAX_NAME - 1] = 0;
    strncpy(r->agente, agente, MAX_NAME - 1);
    r->agente[MAX_NAME - 1] = 0;
    r->inicio = inicio;
    r->personas = personas;
    r->end = inicio + 2;
    pthread_mutex_lock(&res_lock);
    r->next = reservas;
    reservas = r;
    pthread_mutex_unlock(&res_lock);
}

// elimina las reservas que han finalizado hasta la hora actual
void eliminarFinalizadas(int hora_actual)
{
    // ... (código existente)
    pthread_mutex_lock(&res_lock);
    Reserva **cur = &reservas;
    while (*cur)
    {
        Reserva *r = *cur;
        if (r->end <= hora_actual) //  saca personas porque se les acaba su tiempo
        {
            pthread_mutex_lock(&occ_lock);
            // Resta las personas de la ocupación en las 2 horas reservadas
            if (r->inicio >= 0 && r->inicio < HOURS)
                ocupacion[r->inicio] -= r->personas;
            if (r->inicio + 1 >= 0 && r->inicio + 1 < HOURS)
                ocupacion[r->inicio + 1] -= r->personas;
            pthread_mutex_unlock(&occ_lock);
            printf("Controlador Sale %s (agente %s) personas=%d periodo=%d-%d\n", r->familia, r->agente, r->personas, r->inicio, r->end);
            *cur = r->next;
            free(r);
        }
        else
        {
            cur = &((*cur)->next);
        }
    }
    pthread_mutex_unlock(&res_lock);
}

// verifica la capacidad para una reserva en la hora dada
int hayCupo(int hora, int personas)
{
    // ... (código existente)
    if (hora < horaIni || hora + 1 > horaFin)
        return 0;
    pthread_mutex_lock(&occ_lock);
    int ok = (ocupacion[hora] + personas <= aforo) && (ocupacion[hora + 1] + personas <= aforo);
    pthread_mutex_unlock(&occ_lock);
    return ok;
}

// establece la reserva en la hora dada
int establecerReserva(int hora, int personas)
{
    // ... (código existente)
    if (!hayCupo(hora, personas))
        return 0;
    pthread_mutex_lock(&occ_lock);
    ocupacion[hora] += personas;
    ocupacion[hora + 1] += personas;
    pthread_mutex_unlock(&occ_lock);
    return 1;
}

// envia mensaje al agente correspondiente mediante su pipe
void enviarAagente(const char *pipeAgente, const char *msg)
{
    // ... (código existente)
    if (!pipeAgente || pipeAgente[0] == 0)
        return;
    int fd = open(pipeAgente, O_WRONLY | O_NONBLOCK);
    if (fd < 0)
    {
        fd = open(pipeAgente, O_WRONLY);
        if (fd < 0)
            return;
    }
    write(fd, msg, strlen(msg));
    write(fd, "\n", 1);
    close(fd);
}

// Refinamiento de la función manejarMensaje
void manejarMensaje(const char *linea)
{
    if (!linea)
        return;
    char tmp[MAX_LINE];
    strncpy(tmp, linea, MAX_LINE - 1);
    tmp[MAX_LINE - 1] = 0;
    char *save = NULL;
    char *cmd = strtok_r(tmp, ";", &save);

    if (!cmd)
        return;

    if (strcmp(cmd, "REGISTER") == 0)
    {
        char *an = strtok_r(NULL, ";", &save); // nombre del agente 
        char *ap = strtok_r(NULL, ";", &save); // pipe del agente 
        if (!an || !ap)
            return;

        char resp[MAX_LINE];
        // Responde con la hora actual del sistema
        snprintf(resp, sizeof(resp) - 1, "RESPONSE;REGISTERED;%d;%s", horaActual, "OK");
        resp[sizeof(resp) - 1] = 0;
        printf("Controlador Registra Agente: %s con pipe: %s\n", an, ap);
        enviarAagente(ap, resp);
        return;
    }

    if (strcmp(cmd, "REQUEST") == 0)
    {
        // Formato esperado: REQUEST;familia;horaInicio;personas;nombreAgente;pipeAgente
        char *familia = strtok_r(NULL, ";", &save);
        char *h_str = strtok_r(NULL, ";", &save);
        char *p_str = strtok_r(NULL, ";", &save);
        char *agente = strtok_r(NULL, ";", &save);
        char *pipeAgente = strtok_r(NULL, ";", &save);

        if (!familia || !h_str || !p_str || !agente || !pipeAgente)
            return;

        int hora = atoi(h_str);
        int personas = atoi(p_str);
        printf("Controlador Recibe Peticion: agente=%s familia=%s hora=%d personas=%d\n", agente, familia, hora, personas);

        // 1. Grupo mayor al aforo (Negación inmediata)
        if (personas > aforo)
        {
            char resp[MAX_LINE];
            snprintf(resp, sizeof(resp) - 1, "RESPONSE;DENIED;0;Grupo mayor al aforo");
            resp[sizeof(resp) - 1] = 0;
            enviarAagente(pipeAgente, resp);
            pthread_mutex_lock(&stats_lock);
            statsNegadas++;
            pthread_mutex_unlock(&stats_lock);
            return;
        }

        char resp[MAX_LINE];
        int hora_reprogramada = 0;
        int es_extemporanea = (hora < horaActual);
        int hay_cupo_solicitado = hayCupo(hora, personas);
        int reservado = 0;

        // 2. Reserva OK: No es extemporánea y hay cupo
        if (!es_extemporanea && hay_cupo_solicitado)
        {
            if (establecerReserva(hora, personas))
            {
                agregarReserva(familia, agente, hora, personas);
                snprintf(resp, sizeof(resp) - 1, "RESPONSE;OK;%d;Reserva aceptada para la hora solicitada", hora);
                pthread_mutex_lock(&stats_lock);
                statsAceptadas++;
                pthread_mutex_unlock(&stats_lock);
                reservado = 1;
            }
        }
        else
        {
            // Intentar reprogramar (para caso FULL y caso EXTEMPORÁNEO)
            int h;
            // Buscar una hora posterior, empezando por la hora actual.
            for (h = horaActual; h <= horaFin - 1; h++)
            {
                if (hayCupo(h, personas))
                {
                    if (establecerReserva(h, personas))
                    {
                        hora_reprogramada = h;
                        break;
                    }
                }
            }

            if (hora_reprogramada > 0)
            {
                // Reprogramada exitosa
                agregarReserva(familia, agente, hora_reprogramada, personas);
                snprintf(resp, sizeof(resp) - 1, "RESPONSE;REPROGRAMMED;%d;Reserva reprogramada para %d:00", hora_reprogramada, hora_reprogramada);
                pthread_mutex_lock(&stats_lock);
                statsReprogramadas++;
                pthread_mutex_unlock(&stats_lock);
                reservado = 1;
            }
        }

        // 4. Negación final: Si no se reservó en la hora solicitada ni se reprogramó
        if (reservado == 0)
        {
            if (es_extemporanea)
            {
                // Reserva negada por extemporánea [cite: 776]
                snprintf(resp, sizeof(resp) - 1, "RESPONSE;DENIED;%d;Negada por extemporánea y no se pudo reprogramar", hora);
            }
            else
            {
                // Reserva negada, debe volver otro día
                snprintf(resp, sizeof(resp) - 1, "RESPONSE;DENIED;%d;Negada, no hay cupo en ninguna hora", hora);
            }
            pthread_mutex_lock(&stats_lock);
            statsNegadas++;
            pthread_mutex_unlock(&stats_lock);
        }

        resp[sizeof(resp) - 1] = 0;
        enviarAagente(pipeAgente, resp);
    }
}

// Implementación de hiloLector 
void *hiloLector(void *arg)
{
    (void)arg;
    struct stat st;
    // Crea el pipe si no existe [cite: 741]
    if (stat(pipeRecibe, &st) != 0)
    {
        if (mkfifo(pipeRecibe, 0666) != 0 && errno != EEXIST)
        {
            perror("mkfifo");
            return NULL;
        }
    }
    printf("Controlador: Pipe de recepción (%s) creado y escuchando...\n", pipeRecibe);

    while (simulacion_activa)
    {
        // Abre el pipe para lectura (bloquea hasta que un agente escriba)
        int fd = open(pipeRecibe, O_RDONLY);
        if (fd < 0)
        {
            if (simulacion_activa)
                sleep(1);
            continue;
        }

        FILE *f = fdopen(fd, "r");
        if (!f)
        {
            close(fd);
            if (simulacion_activa)
                sleep(1);
            continue;
        }

        char line[MAX_LINE];
        // Lee línea por línea
        while (fgets(line, sizeof(line), f))
        {
            line[strcspn(line, "\r\n")] = 0; // Elimina nueva línea
            manejarMensaje(line);
        }

        fclose(f); // Cierra el FILE* y el fd
    }

    // Al salir, asegura que el pipe es cerrado y se limpia
    unlink(pipeRecibe);
    return NULL;
}

// Implementación de hiloReloj 
void *hiloReloj(void *arg)
{
    (void)arg;
    printf("Controlador: Reloj de simulación iniciado. 1 hora sim. = %d segundos reales.\n", segHoras);

    // Bucle principal de simulación
    while (horaActual <= horaFin)
    {
        printf("\n========= HORA ACTUAL: %02d:00 =========\n", horaActual);

        // 1. Eliminar finalizadas (sacar personas del parque)
        eliminarFinalizadas(horaActual);

        // 2. Esperar el tiempo de simulación
        sleep(segHoras);

        // 3. Avanzar el reloj
        pthread_mutex_lock(&occ_lock);
        horaActual++;
        pthread_mutex_unlock(&occ_lock);
    }

    printf("\n========= FIN DE LA SIMULACIÓN (%d:00) =========\n", horaFin);

    // Señalizar a los otros hilos y procesos para terminar
    simulacion_activa = 0;

    // Forzar la salida del lector para que termine
    int fd_temp = open(pipeRecibe, O_WRONLY | O_NONBLOCK);
    if (fd_temp >= 0)
    {
        close(fd_temp);
    }

    return NULL;
}

// Implementación de reporteFinal
void reporteFinal()
{
    printf("\n#####################################################\n");
    printf("            REPORTE FINAL DEL CONTROLADOR\n");
    printf("#####################################################\n");

    // 1. Horas pico (mayor número de personas) [cite: 621]
    int maxPersonas = -1;
    pthread_mutex_lock(&occ_lock);
    for (int h = horaIni; h <= horaFin; h++)
    {
        if (ocupacion[h] > maxPersonas)
            maxPersonas = ocupacion[h];
    }

    printf("\n 1. HORAS PICO (Máx. %d personas):", maxPersonas);
    int first = 1;
    for (int h = horaIni; h <= horaFin; h++)
    {
        if (ocupacion[h] == maxPersonas)
        {
            printf("%s%d:00", first ? " " : ", ", h);
            first = 0;
        }
    }
    printf("\n");

    // 2. Horas valle (menor número de personas)
    int minPersonas = aforo + 1;
    for (int h = horaIni; h <= horaFin; h++)
    {
        if (ocupacion[h] < minPersonas)
            minPersonas = ocupacion[h];
    }

    printf("\n 2. HORAS VALLE (Mín. %d personas):", minPersonas);
    first = 1;
    for (int h = horaIni; h <= horaFin; h++)
    {
        if (ocupacion[h] == minPersonas)
        {
            printf("%s%d:00", first ? " " : ", ", h);
            first = 0;
        }
    }
    printf("\n");

    // 3. Estadísticas de Solicitudes
    printf("\n 3. ESTADÍSTICAS DE SOLICITUDES:\n");
    pthread_mutex_lock(&stats_lock);
    printf("    Solicitudes Aceptadas en su hora: %d\n", statsAceptadas);
    printf("    Solicitudes Re-programadas: %d\n", statsReprogramadas);
    printf("    Solicitudes Negadas: %d\n", statsNegadas);
    int total = statsAceptadas + statsReprogramadas + statsNegadas;
    printf("    Total de solicitudes procesadas: %d\n", total);
    pthread_mutex_unlock(&stats_lock);

    // 4. Ocupación por hora (Visualización de barras)
    printf("\n 4. OCUPACIÓN POR HORA:\n");
    for (int h = horaIni; h <= horaFin; h++)
    {
        int porcentaje = (ocupacion[h] * 100) / aforo;
        printf("    Hora %2d:00 - %2d personas (%3d%%) ", h, ocupacion[h], porcentaje);
        // Barra visual (20 caracteres max)
        for (int i = 0; i < (porcentaje * 20) / 100; i++)
            printf("#");
        printf("\n");
    }
    pthread_mutex_unlock(&occ_lock);

    printf("#####################################################\n");
}

// Implementación de cleanup 
void cleanup()
{
    // Liberar memoria de la lista de reservas restantes si las hubiera
    Reserva *current = reservas;
    Reserva *next;
    while (current != NULL)
    {
        next = current->next;
        free(current);
        current = next;
    }
    reservas = NULL;

    // Destruir mutexes
    pthread_mutex_destroy(&occ_lock);
    pthread_mutex_destroy(&res_lock);
    pthread_mutex_destroy(&stats_lock);
}