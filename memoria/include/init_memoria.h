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
extern t_list* procesos_con_tablas;
extern t_list* metricas_procesos;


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
    uint32_t pid;
    uint32_t tamanio_proceso;
    char *archivo_pseudocodigo;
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
} t_pagina;

typedef struct{
    uint32_t pid;
    uint32_t program_counter;
}t_proceso_memoria;

typedef struct {
	int nivel;
    void** entrada;
} t_tabla_paginas;

// este struct define la tabla por cada proceso que va a estar siempre en memoria
typedef struct {
    uint32_t pid;
    t_tabla_paginas* tabla_raiz;
} t_proceso_memoria_tabla;

typedef struct {
    uint32_t pid;
    uint32_t accesos_tablas;
    uint32_t instrucciones_solicitadas;
    uint32_t bajadas_a_swap;
    uint32_t subidas_a_memoria;
    uint32_t lecturas;
    uint32_t escrituras;
} t_metricas;

typedef struct {
    t_tabla_paginas *tabla_actual;
    uint32_t nivel_actual;
} t_contexto_tp;

// Diccionario global: clave = PID (string),valor t_contexto_tp. Esto es para vez que recorro la tabla, el PID sepa el contxto de la tabla anterior.
static t_dictionary *contexto_tp;

// convierto el pid a string
static char *pid_key(uint32_t pid)
{
    static __thread char buf[12];
    sprintf(buf, "%u", pid);
    return buf;
}


//----------------------------------Variables Externs-------------------------

extern int socket_memoria;
extern int socket_cpu;

extern t_log *logger_memoria;
extern t_config *file_cfg_memoria;
extern t_config_memoria *cfg_memoria;

extern void* memoria_usuario;    
extern pthread_mutex_t mutex_memoria;
extern pthread_mutex_t mutex_contexto_tp;
extern pthread_mutex_t mutex_marcos;
extern pthread_mutex_t mutex_swap;
extern pthread_mutex_t mutex_instrucciones;
extern pthread_mutex_t mutex_metricas;
extern pthread_mutex_t mutex_procesos_con_tablas;

int init(char *path_config);
int checkProperties(char *path_config);
int cargar_configuracion(char *path_config);
void crear_memoria_usuario(int tam_memoria);
void crear_marcos_memoria(uint32_t tamanio_memoria, uint32_t tamanio_marco);
int inicializar_memoria();
void cerrar_programa();

#endif /* MEMORIA_H */