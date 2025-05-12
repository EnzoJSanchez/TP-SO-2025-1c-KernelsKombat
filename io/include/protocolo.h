#ifndef CONEXION_KERNEL_H
#define CONEXION_KERNEL_H
#include "../../utils/src/utils.h"
#include "../include/init_io.h"

int conectar_con_kernel();
void handshake_con_kernel(int socket_kernel, const char* nombre_dispositivo);

#endif
