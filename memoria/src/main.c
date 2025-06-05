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
    
    inicializar_swapfile(cfg_memoria->PATH_SWAPFILE,cfg_memoria->TAM_MEMORIA / cfg_memoria->TAM_PAGINA,cfg_memoria->TAM_PAGINA);

    log_trace(logger_memoria, "Se inicializo correctamente el swapfile");

    log_trace(logger_memoria, "Se inicio correctamente la Memoria");

    iniciar_conexiones(ip_memoria);
    log_trace(logger_memoria, "Se iniciaron correctamente los servers");

    return 0;
}