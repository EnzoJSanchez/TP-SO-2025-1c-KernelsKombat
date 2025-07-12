#include "../include/main.h"
int main(int argc, char* argv[]) {
    char* path_config = "config/kernel.config";
    char* path_instrucciones = "MEMORIA_BASE";
    int tamanio_proceso = 256;

    /*if (argc < 4) {
        printf("Faltan parametros. Finaliza Kernel.");
        return 1;
    }*/
    
    if (argc >= 2) {
        path_instrucciones = argv[1];
    }

    if (argc >= 3) {
        tamanio_proceso = atoi(argv[2]);
    }

    if (argc >= 4) {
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
    
    iniciar_modulo(path_config);
    iniciar_conexiones();
    
    process_create(path_instrucciones,tamanio_proceso);
    //log_trace(logger_kernel,"main envio a crear procesos y espera a que se termine el planificador largo plazo(while 1)");
    pthread_join(hilos->hilo_planif_largo_plazo, NULL);
    free(path_config);
    log_destroy(logger_kernel);

    return 0;
}

void iterator(char* value) {
	log_info(logger_kernel,"%s", value);
}