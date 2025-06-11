#ifndef INIT_MEMORIA_H
#define INIT_MEMORIA_H


#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include "../../utils/src/utils.h"
#include "semaphore.h"

#include <commons/bitarray.h>
#include <commons/collections/list.h>

extern t_list* instrucciones;
extern t_list* bitmap_marcos;

typedef struct{
    char* PUERTO_ESCUCHA;
    uint32_t TAM_MEMORIA;
    uint32_t TAM_PAGINA;
    uint32_t ENTRADAS_POR_TABLA;
    uint32_t CANTIDAD_NIVELES;
    uint32_t RETARDO_MEMORIA;
    char* PATH_SWAPFILE;
    uint32_t RETARDO_SWAP;
    char* LOG_LEVEL;
    char* DUMP_PATH;
} t_config_memoria;

//struct para deserializar/serializar al crear proceso
typedef struct{
    uint32_t pid;                     //pcb del proceso
    uint32_t tamanio_proceso;         //tamanio del proceso
    char *archivo_pseudocodigo;     //nombre del archivo de pseudocodigo
} t_m_crear_proceso;

typedef struct {
	uint32_t pid;
	uint8_t libre;
	uint32_t numero;
} t_marco;

typedef struct {
	uint32_t pid;
	uint32_t marco;
	uint8_t presencia;
	uint8_t uso;
	uint8_t modificado;
	uint8_t numero_pagina;
	uint8_t instante_carga_frame;
} t_pagina;

typedef struct{
    uint32_t pid;
    uint32_t program_counter;
}t_proceso_memoria;

typedef struct {
	t_list* paginas;
} t_tabla_paginas;

//----------------------------------Variables Externs-------------------------

extern int socket_memoria;
extern int socket_cpu;

extern t_log *logger_memoria;
extern t_config *file_cfg_memoria;
extern t_config_memoria *cfg_memoria;

extern void* memoria_usuario;    
extern pthread_mutex_t mutex_memoria;


t_config_memoria *cfg_memoria_start();
int init(char *path_config);
int checkProperties(char *path_config);
int cargar_configuracion(char *path_config);

int inicializar_memoria();

void cerrar_programa();


#endif /* MEMORIA_H */