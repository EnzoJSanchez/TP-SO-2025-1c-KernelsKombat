#include "../include/main.h"

int main(int argc, char *argv[])
{

    char *path_config = "config/memoria.config";

    char *ip_memoria = "127.0.0.1";

    if (!init(path_config) || !cargar_configuracion(path_config))
    {

        cerrar_programa();
        return EXIT_FAILURE;
    }

    if (!inicializar_memoria())
    {
        cerrar_programa();
        return EXIT_FAILURE;
    }
    log_trace(logger_memoria, "Se inicio correctamente la Memoria");

    iniciar_servidores(ip_memoria);
    log_trace(logger_memoria, "Se iniciaron correctamente los servers");

    return 0;
}
