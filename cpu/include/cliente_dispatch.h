#ifndef CLIENTE_DISPATCH_H
#define CLIENTE_DISPATCH_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"
#include "../include/cpu_utils.h"
#include <semaphore.h>

// bool generar_conexiones();
void* atender_cliente_dispatch(void* ip_cpu);
int procesar_conexion_dispatch(t_log *logger, char *server_name);

#endif //CLIENTE_DISPATCH_H