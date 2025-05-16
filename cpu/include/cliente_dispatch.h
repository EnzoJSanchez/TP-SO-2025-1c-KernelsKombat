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

// bool generar_conexiones();
void* atender_cliente_dispatch(void* ip_cpu);
int cliente_kernel_dispatch(t_log *logger, char *server_name, int server_socket, int *global_socket);
void *procesar_conexion_dispatch(void *v_args);

#endif //CLIENTE_DISPATCH_H