#ifndef MEMORIA_USUARIO_H
#define MEMORIA_USUARIO_H

#include <stdlib.h>
#include <stdio.h>
#include "../../utils/src/utils.h"
#include <commons/collections/list.h>
#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "memoria_sistema.h"

op_code obtener_codigo_instruccion(char* codigo);
bool levantar_instrucciones(t_m_crear_proceso* valores_proceso);
int paginas_proceso(int tamanio_proceso);
int paginas_tabla_paginas(int paginas_para_proceso);
unsigned int cant_paginas_necesarias(int tamanio_proceso);
int marcos_disponibles();
bool hay_espacio_disponible(t_m_crear_proceso* valores_proceso);
uint32_t asignar_marco(t_pagina* pagina);
t_tabla_paginas *crear_tabla_de_paginas(uint32_t pid, int tamanio_proceso);
t_tabla_paginas *crear_tabla_paginas_recursiva(uint32_t pid,int nivel,int *contador_paginas,int tam_proceso);
uint64_t responder_entrada_tp(uint32_t pid,uint32_t entrada_nivel,uint32_t nivel_actual);                                              
bool inicializar_proceso(t_m_crear_proceso *val);
void suspender_proceso(uint32_t pid);
void desuspender_proceso(uint32_t pid);
void finalizar_proceso(uint32_t);
t_tabla_paginas *obtener_tabla_raiz(uint32_t pid);
void crear_metricas_al_proceso(uint32_t);
void actualizar_metricas(int,t_metricas*);
void actualizar_metricas_proceso(uint32_t,int);
void informar_metricas_proceso(uint32_t);
char* leer_contenido_memoria(uint32_t,uint32_t);
bool escribir_contenido_memoria(t_mem_escritura*);
uint32_t obtener_tamanio_proceso(uint32_t pid);
void close_memoria(void);

extern t_config_memoria* cfg_memoria;
extern pthread_mutex_t mutex_memoria;

#endif /* MEMORIA_USUARIO_H */