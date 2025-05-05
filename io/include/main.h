#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../../utils/src/utils.h"

void enviar_mensaje(char* mensaje, int socket_cliente);
void* atender_kernel();


t_log* io_logger;