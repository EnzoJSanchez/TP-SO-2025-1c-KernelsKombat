#ifndef CLIENTE_MEMORIA_H
#define CLIENTE_MEMORIA_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"
#include "../include/cpu_utils.h"
#include "../include/instructions_cpu.h"
void* atender_memoria (void *socket);

#endif //CLIENTE_MEMORIA_H