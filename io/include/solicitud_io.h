#ifndef SOLICITUD_IO_H
#define SOLICITUD_IO_H
#include "../../utils/src/utils.h"

void* atender_kernel(void* arg);
void enviar_rta_solicitud(uint32_t pid, int socket);

#endif
