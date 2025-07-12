#ifndef UTILS_MEMORIA_H
#define UTILS_MEMORIA_H

#include "../include/init_memoria.h"

typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
    uint32_t tamanio;
    char* contenido;
} t_mem_escritura;

typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
    uint32_t tamanio;
} t_mem_lectura;

t_m_crear_proceso *deserializar_iniciar_proceso(t_list *);
void enviar_respuesta_iniciar_proceso(t_m_crear_proceso*,int,op_code);
void enviar_respuesta_finalizar_proceso(uint32_t,int,op_code);
t_proceso_memoria* deserializar_solicitud_instruccion(t_list*);
void enviar_instruccion(t_instruccion*,int);
uint32_t deserializar_finalizar_proceso(t_list*);
t_mem_lectura* deserializar_lectura_memoria(t_paquete*);
t_mem_escritura* deserializar_escritura_memoria(t_paquete*);
void enviar_respuesta_memoria(int,char*,op_code);
void destruir_lista_instrucciones(void);
void liberar_instrucciones_proceso(uint32_t pid);
static void destruir_instruccion(void *elem);

#endif 