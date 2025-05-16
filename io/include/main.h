#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../utils/src/utils.h"
#include "../include/protocolo.h"

void enviar_mensaje(char* mensaje, int socket_cliente);
void* atender_kernel();
void enviar_io_kernel(char*);

t_log* io_logger;
