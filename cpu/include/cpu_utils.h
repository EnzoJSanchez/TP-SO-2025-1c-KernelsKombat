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
    op_code id; // el id seria el nombre de la instruccion
    uint32_t param1Length;
    char* param1;
    uint32_t param2Length;
    char* param2;
} instr_t;
extern instr_t *instr_a_ejecutar;

typedef struct {
    uint32_t pagina;
    char* contenido;
    uint8_t modificado;
    uint8_t validez;
    uint8_t uso;
} t_cache;

typedef struct {
    uint32_t pagina;
    uint32_t marco;
    uint8_t validez;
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
instr_t* instruccion_deserializar(t_list* lista_paquete_inst, int* code_num);
void armar_instr(instr_t *instr, int *code_num, t_list* lista_paquete_inst);

void read_inst(char* dir_logica, char* tamaño, t_proceso* proceso, int conexion);
void read_en_cache(uint32_t* nro_pag, uint32_t* desplazamiento, char* tamanio, int* pos_pag_en_cache);
void write_inst(char* dir_logica, char* datos, t_proceso* proceso, int conexion);
void write_en_cache(uint32_t* nro_pag, uint32_t* desplazamiento, char* datos);
void goto_inst(char *valor, t_proceso* proceso, int conexion);

void free_instr(instr_t *instr);

// Syscalls
void dump_memory_syscall(int socket_dispatch);
void io_syscall(char* dispositivo, char* tiempo ,int socket_dispatch);
void init_proc_syscall(char* nombre_pseudocodigo, char* tamanio_proceso, int socket_dispatch);
void exit_syscall(int conexion_kernel);

bool es_syscall_bloqueante(op_code tipo_instr);

// Comunicación Memoria
void pedir_entrada_a_memoria(uint32_t* entrada_nivel_x, uint32_t* nivel);
void escribir_en_memoria(uint32_t* dir_fi, void* datos);
void leer_en_memoria(uint32_t* dir_fi, void* tamanio);
void operar_en_memoria(uint32_t* dir_fisica_result, uint32_t* nro_pag, uint32_t* desplazamiento,  void* variable, void (*operacion)(uint32_t*, void*));
// MMU
void mmu_calcular_marco(uint32_t* nro_pag);
uint32_t mmu_calcular_dir_fisica(uint32_t* desplazamiento, uint32_t* marco_a_usar);
void realizar_traduccion(uint32_t* nro_pag, uint32_t* marco_hit_tlb);
// TLB
void iniciar_tlb(void);
bool is_tlb_hit(uint32_t* nro_pag, uint32_t* marco_tlb);
void agregar_a_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar, int* entrada);
bool is_tlb_full(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar);
void reemplazar_en_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar);
void ejecutar_algoritmo_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar);
void vaciar_tlb(void);
t_tlb busqueda_lineal_tlb(int* pos_pag);

// Cache
void iniciar_cache(void);
void agregar_a_cache(uint32_t* pag_a_cachear, char* contenido, int entrada, uint32_t* desplazamiento);
bool is_cache_hit(uint32_t* nro_pag, int* pos);
bool is_cache_full(uint32_t* nro_pag, char* contenido, int* pos_pag_en_cache, uint32_t* desplazamiento);
void reemplazar_en_cache(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento);
void ejecutar_algoritmo_clock(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento);
void ejecutar_algoritmo_clock_m(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento);
void escribir_pag_en_cache(uint32_t* desplazamiento, char* valor_a_escribir, char* contenido);
char* leer_pag_en_cache(uint32_t* desplazamiento, char* tamanio, char* contenido);
void vaciar_cache(void);
void reemplazar_contenido(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache);
void volcar_contenido_cache();
void guardar_contenido_en_cache(uint32_t* nro_pag, int* pos_pag_en_cache, char* contenido, uint32_t* desplazamiento);

// Handshakes
bool realizar_handshake_con_memoria(int socket_cliente);
bool realizar_handshake_con_kernel(int socket_cliente, char* servidor_nombre);

// Memoria
void liberar_memoria();

// Semáforos
extern sem_t sem_valor_instruccion;
extern sem_t sem_interrupcion_kernel;
extern sem_t sem_check_interrupcion_kernel;
extern sem_t sem_nuevo_proceso;
extern sem_t sem_inicio_ejecucion;
extern sem_t sem_conexion_dispatch_iniciada;
extern sem_t sem_conexion_interrupt_iniciada;
extern sem_t sem_conexion_memoria;
extern sem_t sem_esperando_write_mem;
extern sem_t sem_esperando_read_mem;
extern sem_t sem_contenido_pag;
extern sem_t sem_entrada_tp;
extern sem_t sem_escribir_en_memoria;
extern sem_t sem_leer_en_memoria;
extern sem_t sem_esperar_conexion_dispatch;
extern sem_t sem_valor_tam_pag;
extern pthread_mutex_t mutex_proceso_actual;
extern pthread_mutex_t mutex_proceso_interrumpido_actual;
extern pthread_mutex_t mutex_interrupcion_kernel;
extern pthread_mutex_t mutex_instruccion;
extern pthread_mutex_t mutex_valor_leido;
extern pthread_mutex_t mutex_marco_pedido;
extern pthread_mutex_t mutex_contenido_recibido;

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
extern bool error_contenido_pag_memoria;
extern bool error_entrada_tp_memoria;
extern bool error_volcar_pag_a_memoria;
extern bool error_escribir_en_memoria;
extern bool error_leer_en_memoria;
extern uint32_t tam_pag;
extern uint32_t entradas_por_tabla;
extern uint32_t cantidad_niveles_tp;
extern t_tlb* tlb;
extern t_cache* cache;
extern bool cache_hit;
extern char* contenido_recibido;
extern int puntero_cache;
extern uint32_t marco_pedido_a_mem;
extern char* valor_leido_en_memoria;
extern bool apagar_cpu;
extern bool es_contenido_leido;
// Utils
op_code str_to_op_code(int* code_num);
void devolver_proceso_a_kernel();
void* recibir_buffer_instruccion(int* size, int socket_cliente, int* code_num);
t_list* recibir_paquete_instruccion(int socket_cliente, int* code_num);
void liberar_variable(char* var);
void resetear_cpu(void);
void liberar_cpu(void);
void liberar_sem_mutex(void);
void liberar_configuracion(void);
void actualizar_puntero_cache();
void aplicar_retardo(int valor);
void actualizar_program_counter(void);
#endif //CPU_UTILS_H