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
#include <time.h>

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
typedef struct {
    uint8_t idLength;
    op_code id; // el id seria el nombre de la instruccion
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

typedef struct {
    uint32_t pagina;
    void* contenido;
    int modificado;
    int valido;
} t_cache;

typedef struct {
    uint32_t pagina;
    uint32_t marco;
    int valido;
    time_t instante;
} t_tlb;

// Ciclo de instrccciones 
instr_t* fetch(int conexion, t_proceso* proceso);
void pedir_instruccion(t_proceso* proceso,int conexion);
op_code decode(instr_t* instr);
void execute(instr_t* inst,op_code tipo_inst, t_proceso* proceso, int conexion,  int socket_dispatch, int socket_interrupt);
void check_interrupt( int conexion_kernel);


// Instrucciones
t_proceso *proceso_deserializar(t_list*  lista_paquete_proceso ) ;
instr_t* instruccion_deserializar(t_list* lista_paquete_inst);
void armar_instr(instr_t *instr, const char *input);

void read_inst(char* dir_logica, char* tamaño, t_proceso* proceso, int conexion);
void write_inst(char* dir_logica, char* datos, t_proceso* proceso, int conexion);
void goto_inst(char *valor, t_proceso* proceso, int conexion);

// Syscalls
void dump_memory_syscall(int socket_dispatch);
void io_syscall(char* dispositivo, char* tiempo ,int socket_dispatch);
void init_proc_syscall(char* nombre_pseudocodigo, char* tamanio_proceso, int socket_dispatch);
void exit_syscall(int conexion_kernel);

bool es_syscall(op_code tipo_instr);

// Memoria
uint32_t mmu(uint32_t* nro_pag, uint32_t* desplazamiento);
void pedir_valor_a_memoria(uint32_t dir_fisica, char* valor_leido, uint32_t pid, int conexion);
void enviar_valor_a_memoria(uint32_t dir_fisica, uint32_t pid, uint32_t valor, int conexion);
op_code str_to_op_code(const char *str);
bool is_tlb_hit(char* nro_pag, uint32_t* dir_fisica_result);
void agregar_a_tlb(uint32_t* dir_logica, uint32_t* dir_fisica);
bool is_pag_in_cache(uint32_t* nro_pag);
void agregar_a_tlb();

// Handshakes
bool realizar_handshake_con_memoria(int socket_cliente);
bool realizar_handshake_con_kernel(int socket_cliente, char* servidor_nombre);

// Memoria
void liberar_memoria();

// Semáforos
extern sem_t sem_valor_instruccion;
extern sem_t sem_interrupcion_kernel;
extern sem_t sem_check_interrupcion_kernel;
extern pthread_mutex_t mutex_proceso_actual;
extern pthread_mutex_t mutex_proceso_interrumpido_actual;
extern pthread_mutex_t mutex_interrupcion_kernel;
extern sem_t sem_respuesta_syscall;
extern sem_t sem_nuevo_proceso;
extern sem_t sem_inicio_ejecucion;
extern sem_t sem_conexion_dispatch_iniciada;
extern sem_t sem_conexion_interrupt_iniciada;
extern sem_t sem_conexion_memoria;
extern sem_t sem_esperando_write_mem;
extern sem_t sem_esperando_read_mem;


// Variables globales
extern char* cpu_nombre;
extern bool interrupcion_kernel;
extern int rta_resize;
extern t_list* lista_sockets_global;
extern int socket_memoria;
extern int socket_kernel_dispatch;
extern int socket_kernel_interrupt;
extern bool fin_ciclo;
extern char* path_config;
extern char* valor_read_mem;
extern bool error_read_memoria;
extern bool error_write_memoria;
extern uint32_t tam_pag;
extern int entradas_por_tabla;
extern uint32_t cantidad_niveles;
extern t_tlb* tlb;
extern t_cache* cache;
extern bool cache_hit;

// Utils
void resetear_cpu(void);
void realizar_traduccion(const uint32_t* direc_logica, uint32_t* dir_fisica_result);

#endif //CPU_UTILS_H