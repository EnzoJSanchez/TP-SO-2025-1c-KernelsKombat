#ifndef UTILS_MEMORIA_H
#define UTILS_MEMORIA_H

#include "../include/init_memoria.h"


t_m_crear_proceso *deserializar_iniciar_proceso(t_list *lista_paquete);

void enviar_respuesta_iniciar_proceso(t_m_crear_proceso *crear_proceso, int socket_kernel, op_code cod_ope);

void enviar_respuesta_contexto(t_m_contexto *pcbproceso, int socket_cpu);

t_proceso_memoria *deserializar_solicitud_instruccion(t_list *lista_paquete);

void enviar_instruccion(t_instruccion* proxima_instruccion ,int socket_cpu);
uint32_t deserializar_finalizar_proceso(t_list*  lista_paquete);

#endif 