#ifndef CLIENTE_INTERRUPT_H
#define CLIENTE_INTERRUPT_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"
#include "../include/cpu_utils.h"

int cliente_kernel_interrupt(t_log *logger, char *server_name, int server_socket, int *global_socket);
void procesar_conexion_interrupt(void *v_args);
void* atender_cliente_interrupt(void* ip_cpu);

#endif //CLIENTE_INTERRUPT_H