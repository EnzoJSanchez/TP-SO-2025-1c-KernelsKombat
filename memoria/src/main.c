#include "../include/main.h"

int main(int argc, char *argv[])
{

    char *path_config = "config/memoria.config";

    char *ip_memoria = "127.0.0.1";
    
    /*if (argc < 2) {
        printf("Faltan parametros. Finaliza Memoria.");
        return 1;
    }*/

    if(argc >= 2) {
        char* nombre_archivo = argv[3];
        char* prefijo = "config/";
        int longitud_total = strlen(prefijo) + strlen(nombre_archivo) + 1;

        char* path_config = malloc(longitud_total);
        if (path_config == NULL) {
            perror("malloc");
            return 1;
        }

        strcpy(path_config, prefijo);
        strcat(path_config, nombre_archivo);
    }
        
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

    iniciar_conexiones(ip_memoria);
    
    log_trace(logger_memoria, "Se iniciaron correctamente los servers");

    return 0;
}