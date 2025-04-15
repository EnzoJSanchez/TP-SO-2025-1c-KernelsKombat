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

//#include "../include/memoria_usuario.h"


//#include "../include/instrucciones.h"


//----------------------------------Estructuras---------------------------------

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

typedef struct {
    uint32_t PC;
    uint32_t AX, BX, CX, DX, EX, FX, GX, HX;
} t_registro_hilos;

typedef struct{
    uint32_t pid;
    t_list* hilos;
    uint32_t base;
    uint32_t limite;
} t_miniPCB;



typedef struct{
    uint32_t tid;
    t_registro_hilos registros;
    t_list *lista_de_instrucciones;
}t_hilo;







// Estructura para las particiones dinamicas
typedef struct{
    uint32_t pid;                   // Id del proceso al que pertenece la particion
    uint32_t tid;                   // Id del hilo al que pertenece la particion
    uint32_t inicio;                // Posición de inicio en el espacio de memoria
    uint32_t tamanio;               // Tamaño de la partición
    bool ocupado;                   // Estado de la partición: libre u ocupada
    //t_particion_dinamica* siguiente;  // Puntero a la siguiente partición (lista enlazada)
} t_particion_dinamica;

//struct para controlar los pids asociados a cada bloque en particiones fijas
typedef struct{
    uint32_t pid;                     //pcb del proceso
    uint32_t bloque;     //bloque de memoria en donde se encuentra el proceso
} t_pid_por_bloque;







//----------------Serializar/Deserializar------------------
typedef struct{
    uint32_t pid;
    uint32_t tid;
    t_registro_hilos registros;
    uint32_t base;
    uint32_t limite;
} t_m_contexto;


//struct para deserializar/serializar al crear proceso
typedef struct{
    uint32_t pid;                     //pcb del proceso
    uint32_t tamanio_proceso;         //tamanio del proceso
    char *archivo_pseudocodigo;     //nombre del archivo de pseudocodigo
} t_m_crear_proceso;

//struct para deserializar/serializar al crear hilo
typedef struct{
    uint32_t pid;                     //pcb del proceso
    uint32_t tid;                    //tid del hilo
    char *archivo_pseudocodigo;     //nombre del archivo de pseudocodigo
} t_m_crear_hilo;



//struct para deserializar/serializar al leer instruccion
typedef struct{
    uint32_t pid;
    uint32_t tid;
    uint32_t program_counter;
}t_proceso_memoria;


//struct para deserializar/serializar al leer o escribir
typedef struct{
    uint32_t pid;
    uint32_t tid;
    uint32_t direccion_fisica;
    uint32_t tamanio; //siempre son 4 bytes?
    uint32_t valor;
} t_escribir_leer;


//struct para deserializar/serializar para dump
typedef struct{

    /* data */

} t_dump;

//struct para deserializar/serializar al leer o escribir
typedef struct{
    uint32_t tamanio_nombre_archivo;
    char* nombre_archivo;
    uint32_t tamanio_contenido;
    char* contenido;
    uint32_t fd_kernel;
} t_peticion_dump_fs;


//----------------------------------Variables Externs-------------------------


extern int socket_memoria;
extern int socket_cpu;
//extern int socket_kernel;
//extern int socket_filesystem;

extern t_log *logger_memoria;
extern t_config *file_cfg_memoria;
extern t_config_memoria *cfg_memoria;

extern void* memoria_usuario;    
extern pthread_mutex_t mutex_memoria;


//----------------------------------Prototipos---------------------------------


//int inicializar_configuraion(char* path_config);
t_config_memoria *cfg_memoria_start();
int init(char *path_config);
int checkProperties(char *path_config);
int cargar_configuracion(char *path_config);

int inicializar_memoria();

void cerrar_programa();

void mostrar_instrucciones(t_list* lista_de_instrucciones);

char* generar_nombre_archivo(uint32_t pid, uint32_t tid);


#endif /* MEMORIA_H */