#include "../include/init_io.h"
#include "../include/protocolo.h"
#include "../include/solicitud_io.h"
#include <pthread.h>

pthread_t hilo_kernel;

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("faltó el nombre del dispositivo I/O como argumento.\n");
        return EXIT_FAILURE;
    }

    char *nombre_dispositivo = argv[1];
    char path_config[128];
     snprintf(path_config, sizeof(path_config), "../config/io_%s.config", nombre_dispositivo);
    
    if (!inicializar_io(path_config))
    {

        log_error(logger_io, "Error al inicializar el archivo config de I/O.");
        return EXIT_FAILURE;
    }

    int socket_kernel = conectar_con_kernel();
    if (socket_kernel == -1)
    {
        log_error(logger_io, "No se pudo conectar al Kernel.");
        cerrar_programa();
        return EXIT_FAILURE;
    }

    handshake_con_kernel(socket_kernel, nombre_dispositivo);

    // inicio hilo que atiende al kernel
    pthread_create(&hilo_kernel, NULL, atender_kernel, &socket_kernel);
    pthread_join(hilo_kernel, NULL);

    cerrar_programa();
    return EXIT_SUCCESS;
}
