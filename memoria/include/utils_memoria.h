#ifndef UTILS_MEMORIA_H
#define UTILS_MEMORIA_H

#include "../include/init_memoria.h"


t_m_crear_proceso *deserializar_iniciar_proceso(t_list *lista_paquete);

void enviar_respuesta_iniciar_proceso(t_m_crear_proceso*,int,op_code);
void enviar_respuesta_finalizar_proceso(uint32_t,int,op_code);
t_proceso_memoria* deserializar_solicitud_instruccion(t_list*  lista_paquete );
void enviar_instruccion(t_instruccion* proxima_instruccion ,int socket_cpu);
uint32_t deserializar_finalizar_proceso(t_list*  lista_paquete);

#endif 