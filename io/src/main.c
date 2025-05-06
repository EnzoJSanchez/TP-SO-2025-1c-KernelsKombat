#include "../include/main.h"

int main(int argc, char *argv[]) {
    if (!inicializar_io("config/io.config")) {
        return EXIT_FAILURE;
    }

    int socket_kernel = conectar_con_kernel();
    if (socket_kernel == -1) {
        log_error(logger_io, "No se pudo establecer conexión con el Kernel");
        cerrar_programa();
        return EXIT_FAILURE;
    }

    handshake_con_kernel(socket_kernel, config_nombre_dispositivo());

    //esperar_solicitud_io(socket_kernel); 

    cerrar_programa();
    return 0;

}