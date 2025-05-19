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

// Semáforos
extern sem_t sem_inicio_ejecucion;


void iniciar_semaforos(void);
typedef struct 
{
    uint32_t PC;
    uint32_t AX;
    uint32_t BX;
    uint32_t CX;
    uint32_t DX;
    uint32_t EX;
    uint32_t FX;
    uint32_t GX;
    uint32_t HX;
    uint32_t base;
    uint32_t limite;
}t_registros_CPU;

/*
typedef struct {
    uint32_t pid; 
    uint32_t tid;
    t_registros_CPU registros_cpu;
} t_proceso;*/

/*extern t_proceso* proceso_actual;*/

typedef enum
{
    SET,
    READ_MEM,
    WRITE_MEM,
	SUM,
    SUB,
    JNZ,
    LOG,
    //DUMP_MEMORY,
    //IO,
    PROCESS_CREATE,
    THREAD_CREATE ,
    THREAD_JOIN,
    THREAD_CANCEL,
    MUTEX_CREATE,
    MUTEX_LOCK,
    MUTEX_UNLOCK,
    THREAD_EXIT,
    PROCESS_EXIT  
} Tipo_instruccion;

/*
typedef struct {
    uint8_t idLength;
    Tipo_instruccion id; // el id seria el nombre de la instruccion
    uint8_t param1Length;
    char* param1;
    uint8_t param2Length;
    char* param2;
    uint8_t param3Length;
    char* param3;
    uint8_t param4Length;
    char* param4;
    uint8_t param5Length;
    char* param5;
} instr_t;
extern instr_t *prox_inst;*/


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

#endif /* INIT_CPU_H */