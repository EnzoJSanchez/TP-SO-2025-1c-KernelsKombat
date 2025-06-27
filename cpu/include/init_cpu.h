#ifndef INIT_CPU_H
#define INIT_CPU_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/string.h>
#include "../../utils/src/utils.h"
#include "../include/cpu_utils.h"
#include <semaphore.h>
#include <pthread.h>


void iniciar_semaforos(void);

/*extern t_proceso* proceso_actual;*/

int checkProperties(char *path_config);

int cargar_configuracion(char *path);

int init(char *path_config);

char * conseguir_nombre_log();

void cerrar_programa();

extern int respuesta_syscall;
extern t_log *logger_cpu;
extern t_config *file_cfg_cpu;

typedef struct
{
    char *IP_MEMORIA;
    char* PUERTO_MEMORIA;
    char* IP_KERNEL;
    char* PUERTO_KERNEL_DISPATCH;
    char* PUERTO_KERNEL_INTERRUPT;
    int ENTRADAS_TLB;
    char *REEMPLAZO_TLB;
    int ENTRADAS_CACHE;
    char *REEMPLAZO_CACHE;
    int RETARDO_CACHE;
    char *LOG_LEVEL;
} t_config_cpu;

extern t_config_cpu *cfg_cpu;


static t_config_cpu *cfg_cpu_start()
{
    t_config_cpu *cfg = malloc(sizeof(t_config_cpu));
    return cfg;
}

void inicializar_estructuras();

#endif /* INIT_CPU_H */