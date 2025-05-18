#ifndef INSTRUCTIONS_CPU_H
#define INSTRUCTIONS_CPU_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"

void ejecutar_ciclo_de_instrucciones(int *conexion_mer, t_proceso *proceso, int *socket_dispatch, int *socket_interrupt);


#endif //INSTRUCTIONS_CPU_H