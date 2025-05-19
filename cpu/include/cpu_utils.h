#ifndef CPU_UTILS_H
#define CPU_UTILS_H

#include <stdlib.h>
#include <stdio.h>
#include "../include/init_cpu.h"
#include "../../utils/src/utils.h"
#include <signal.h>
#include <commons/config.h>
#include <pthread.h>
#include <math.h>
#include <semaphore.h>

//Externs y estructuras
typedef struct {
    int fd;
    char *server_name;
} t_procesar_conexion_args;

typedef struct {
    uint32_t pid;
    uint32_t pc;
} t_proceso;
extern t_proceso* proceso_actual;

typedef enum
{
    /*NOOP,
    WRITE,
    READ,
	GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT  */
    YA_DEFINIDO
    
}tipo_instruccion;


typedef struct {
    uint8_t idLength;
    tipo_instruccion id; // el id seria el nombre de la instruccion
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
extern instr_t *instr_a_ejecutar;

extern char* cpu_nombre;

// Ciclo de instrccciones 
instr_t* fetch(int conexion, t_proceso* proceso);
void pedir_instruccion(t_proceso* proceso,int conexion);
tipo_instruccion decode(instr_t* instr);
void execute(instr_t* inst,tipo_instruccion tipo_inst, t_proceso* proceso, int conexion,  int socket_dispatch, int socket_interrupt);
void check_interrupt( int conexion_kernel);


// Instrucciones
t_proceso *proceso_deserializar(t_list*  lista_paquete_proceso ) ;
instr_t* instruccion_deserializar(t_list* lista_paquete_inst);
void armar_instr(instr_t *instr, const char *input);


// Syscalls
void enviar_process_exit_a_kernel(int conexion_kernel);
void enviar_thread_exit_a_kernel(int conexion_kernel);

uint32_t mmu(uint32_t direccion_logica, t_proceso*  proceso, int conexion, int socket_kernel_dispatch);
bool es_syscall(tipo_instruccion tipo_instr);

char* uint32_to_string(uint32_t number);
//char* concatenar_cadenas(const char* str1, const char* str2);
uint32_t string_a_uint32(const char* str);

void pedir_valor_a_memoria(uint32_t dir_fisica, uint32_t pid, uint32_t tid, int conexion);

tipo_instruccion str_to_tipo_instruccion(const char *str);

void generar_interrupcion_a_kernel(int conexion);

// Handshakes
bool realizar_handshake_con_memoria(int socket_cliente);
bool realizar_handshake_con_kernel(int socket_cliente, char* servidor_nombre);

// Memoria
void liberar_memoria();

// Semáforos
extern bool interrupcion_kernel;
extern sem_t sem_valor_instruccion;
extern sem_t sem_valor_resize_recibido;
extern sem_t sem_valor_base_particion;
extern sem_t sem_servidor_creado;
extern sem_t sem_interrupcion_kernel;
extern sem_t sem_check_interrupcion_kernel;
extern sem_t sem_conexion_interrupt_iniciado;
extern sem_t sem_conexion_dispatch_iniciado;
extern sem_t sem_esperando_read_write_mem;
extern sem_t sem_cpu_termino_ciclo;
extern sem_t semaforo_sincro_contexto_syscall;
extern pthread_mutex_t mutex_proceso_actual;
extern pthread_mutex_t mutex_proceso_interrumpido_actual;
extern pthread_mutex_t mutex_interrupcion_kernel;
extern int base_particion;
extern sem_t sem_respuesta_syscall;
extern sem_t semaforo_binario_iniciar_ciclo;
extern sem_t sem_nuevo_proceso;


// Variables globales
extern int rta_resize;
extern t_list* lista_sockets_global;
extern int socket_memoria;
extern int socket_kernel_dispatch;
extern int socket_kernel_interrupt;
extern bool fin_ciclo;
extern char * path_config;
extern bool flag_sementation_fault;


// Utils
void resetear_cpu(void);

#endif //CPU_UTILS_H