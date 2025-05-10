#include "../include/protocolo.h"

int conectar_con_kernel()
{
    char *ip = config_get_string_value(config_io, "IP_KERNEL");
    char *puerto = config_get_string_value(config_io, "PUERTO_KERNEL");
    return crear_conexion(logger_io, "KERNEL", ip, puerto);
}

void handshake_con_kernel(int socket_kernel, const char *nombre_dispositivo)
{
    t_paquete *paquete = crear_paquete(HANDSHAKE);
    agregar_a_paquete(paquete, nombre_dispositivo, strlen(nombre_dispositivo) + 1);
    enviar_paquete(paquete, socket_kernel);
    eliminar_paquete(paquete);

    log_info(logger_io, "Handshake enviado al Kernel: %s", nombre_dispositivo);
}
