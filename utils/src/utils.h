#ifndef UTILS_H_
#define UTILS_H_

#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<commons/config.h>
#include<string.h>
#include<assert.h>
#include<signal.h>
#include <errno.h>
#include<pthread.h>

typedef  enum 
{
//----------------BASICOS--------------------------------
    HANDSHAKE = 1,
    HANDSHAKE_OK,
    HANDSHAKE_CPU,
    HANDSHAKE_KERNEL,
    OK,
    PAQUETE,

//---------------INSTRUCCIONES CPU-------------------
    NOOP,
    WRITE,
    READ,
    GOTO,
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT,

//---------------CPU-KERNEL-------------------

    MUTEX_CREAR,
    MUTEX_BLOQUEAR,
    MUTEX_DESBLOQUEAR,
    HILO_CANCELAR,
    HILO_SALIR,
    HILO_JUNTAR,
    HILO_CREAR,
    PROCESO_CREAR,
    PROCESO_SALIR,
    PROCESO_EJECUTAR,
    IO_EJECUTAR,
    SOLICITUD_DE_MUTEX_BLOQUEADA,    
    RESPUESTA_SYSCALL,
    CONTINUA_EJECUTANDO_HILO,
    REPLANIFICACION,
    INTERRUPCION,
    PROCESO_DEVUELTO,

//---------------CPU-MEMORIA-------------------
    SOLICITUD_INSTRUCCION,
    SOLICITUD_INSTRUCCION_RTA,
    SOLICITUD_CONTENIDO_PAGINA,
    SOLICITUD_CONTENIDO_PAGINA_RTA_OK,
    SOLICITUD_CONTENIDO_PAGINA_RTA_ERROR,
    SOLICITUD_ENTRADA_TP,
    SOLICITUD_ENTRADA_TP_RTA_OK,
    SOLICITUD_ENTRADA_TP_RTA_ERROR,
    VOLCAR_PAGINA_A_MEMORIA,
    VOLCAR_PAGINA_A_MEMORIA_RTA_OK,
    VOLCAR_PAGINA_A_MEMORIA_RTA_ERROR,
    ESCRIBIR_EN_MEMORIA,
    ESCRIBIR_EN_MEMORIA_RTA_OK,
    ESCRIBIR_EN_MEMORIA_RTA_ERROR,
    LEER_EN_MEMORIA,
    LEER_EN_MEMORIA_RTA_OK,
    LEER_EN_MEMORIA_RTA_ERROR,


//---------------IO-KERNEL-------------------

    IO_FINALIZADA,
    SOLICITUD_IO,

//----------------KERNEL-MEMORIA
    INICIAR_PROCESO,
    INICIAR_PROCESO_RTA_OK,
    INICIAR_PROCESO_RTA_ERROR,
    INICIAR_PROCESO_RTA_ERROR_YA_EXISTE,
    INICIAR_PROCESO_RTA_ERROR_SIN_ESPACIO,
    FINALIZAR_PROCESO,
    FINALIZAR_PROCESO_RTA_OK,
    FINALIZAR_PROCESO_RTA_ERROR_NO_EXISTE,
    SUSPENDER_PROCESO,
    DESUSPENDER_PROCESO,
    SUSPENSION_OK,
    INICIAR_HILO,
    INICIAR_HILO_RTA_OK,
    INICIAR_HILO_RTA_ERROR_YA_EXISTE,
    FINALIZAR_CONEXION,
    FINALIZAR_HILO,
    FINALIZAR_HILO_RTA_OK,
    FINALIZAR_HILO_RTA_ERROR_NO_EXISTE,
    PEDIDO_MEMORY_DUMP,
    PEDIDO_MEMORY_DUMP_RTA_OK,
    PEDIDO_MEMORY_DUMP_RTA_ERROR,
    SOLICITUD_ESPACIO_LIBRE,
    PASAR_A_SWAP,
    PASAR_A_SWAP_RTA_OK,

//---------------FILESYSTEM-MEMORIA-------------------
    CREACION_DUMP,
} op_code;  

typedef struct {
    uint32_t size; // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

typedef struct instruccion {
    uint32_t pid;
    uint32_t nro_instruccion;
    uint32_t codigo_instruccion;
    uint32_t tam_par_uno;
    uint32_t tam_par_dos;
    char* parametro[2];
}t_instruccion;

typedef struct {
    uint32_t pid;
    uint32_t nro_pagina;
    uint32_t frame_swap;
} t_pagina_swap;

void* recibir_buffer(int*, int);
int iniciar_servidor(t_log *logger, const char *name, char *ip, char *puerto);
int esperar_cliente(t_log* logger, const char* name, int socket_servidor);
int crear_conexion(t_log *logger, const char *server_name, char *ip, char *puerto);
t_list* recibir_paquete(int);
int recibir_datos(int,void*, uint32_t);
int recibir_operacion(int);
void agregar_a_buffer(t_buffer* un_buffer, void* valor, int tamanio);
void eliminar_buffer(t_buffer* un_buffer);
t_paquete* crear_paquete(op_code codigo_operacion);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void liberar_conexion(int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
bool config_has_all_properties(t_config *cfg, char **properties);
void iterator(char* value);
void terminar_programa(int conexion, t_log* logger, t_config* config);
t_config* iniciar_config(char* path_config, t_log*);
void crear_servidor(t_log* logger);
void handshake_cliente(t_config* config, t_log* logger, int conexion);
#endif /* UTILS_H_ */