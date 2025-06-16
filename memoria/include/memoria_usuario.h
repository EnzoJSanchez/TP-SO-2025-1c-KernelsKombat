#ifndef MEMORIA_USUARIO_H
#define MEMORIA_USUARIO_H

#include <stdlib.h>
#include <stdio.h>
#include "../../utils/src/utils.h"
#include <commons/collections/list.h>
#include "../include/init_memoria.h"
#include "memoria_sistema.h"

bool hay_espacio_disponible(t_m_crear_proceso* valores_proceso);
void inicializar_proceso(t_m_crear_proceso* valores_proceso);

extern t_config_memoria* cfg_memoria;

#endif /* MEMORIA_USUARIO_H */