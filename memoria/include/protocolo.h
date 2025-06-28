#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include "../../utils/src/utils.h"
#include <pthread.h>
#include <commons/string.h>

#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"

void memoria_atender_cpu();
void memoria_atender_kernel(void* arg);
bool inicializar_proceso(t_m_crear_proceso*,int);
bool hay_espacio_disponible(t_m_crear_proceso*);

#endif 