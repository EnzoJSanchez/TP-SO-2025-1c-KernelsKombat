#include "../include/solicitud_io.h"
#include "../include/init_io.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

void *atender_kernel(void *arg)
{
    int socket_kernel = *(int *)arg;

    while (1)
    {
        int cod_op = recibir_operacion(socket_kernel);
        if (cod_op <= 0)
        {
            log_error(logger_io, "Error al recibir operación del Kernel o desconexión.");
            break;
        }

        switch (cod_op)
        {
        case SOLICITUD_IO:
        {
            uint32_t pid;
            uint32_t tiempo;

            recv(socket_kernel, &pid, sizeof(uint32_t), MSG_WAITALL);
            recv(socket_kernel, &tiempo, sizeof(uint32_t), MSG_WAITALL);

            log_info(logger_io, "Recibida solicitud IO para PID %d por %d ms", pid, tiempo);
            usleep(tiempo * 1000); // usleep recibe microsegundos, entonces multiplico para pasar a milisegundos

            int respuesta = IO_FINALIZADA;
            send(socket_kernel, &respuesta, sizeof(int), 0);
            send(socket_kernel, &pid, sizeof(uint32_t), 0);
            log_info(logger_io, "Enviada confirmación de IO_FINALIZADA para PID %d", pid);
            break;
        }

        default:
            log_info(logger_io, "Código de operación desconocido: %d", cod_op);
            break;
        }
    }

    return NULL;
}