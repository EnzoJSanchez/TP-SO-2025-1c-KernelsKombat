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
            t_list* params = recibir_paquete(socket_kernel);

            if (!params || list_size(params) < 2) {
                log_error(logger_io, "Error: paquete incompleto o nulo al recibir SOLICITUD_IO");
                break;
            }

            uint32_t pid = *(uint32_t*) list_get(params, 0);
            uint32_t tiempo = *(uint32_t*) list_get(params, 1);

            log_info(logger_io, "Recibida solicitud IO para PID %d por %d ms", pid, tiempo);

            usleep(tiempo * 1000); // usleep recibe microsegundos

            enviar_rta_solicitud(pid, socket_kernel);
            list_destroy(params); 
            enviar_rta_solicitud(pid,socket_kernel);
            
            break;
        }

        default:
            log_info(logger_io, "Código de operación desconocido: %d", cod_op);
            break;
        }
    }

    return NULL;
}

void enviar_rta_solicitud(uint32_t pid, int socket){
    log_info(logger_io, "Enviada confirmación de IO_FINALIZADA para PID %d", pid);
    t_paquete *paquete=crear_paquete(IO_FINALIZADA);
    agregar_a_paquete(paquete, &pid,sizeof(uint32_t) );
    enviar_paquete(paquete,socket);
    eliminar_paquete(paquete);
}