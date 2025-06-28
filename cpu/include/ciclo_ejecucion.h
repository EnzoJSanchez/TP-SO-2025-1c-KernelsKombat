#ifndef CICLO_EJECUCION_H
#define CICLO_EJECUCION_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"
#include <semaphore.h>

void* ejecutar_ciclo_de_instrucciones();
void cortar_ciclo(void);


#endif //CICLO_EJECUCION_H