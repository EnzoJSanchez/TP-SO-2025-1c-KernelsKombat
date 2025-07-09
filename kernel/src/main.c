#include "../include/main.h"
int main(int argc, char* argv[]) {
    char* path_config = "config/kernel.config";
    char* path_instrucciones = "MEMORIA_BASE";
    int tamanio_proceso = 256;

    if (argc >= 2) {
        path_instrucciones = argv[1];
    }

    if (argc >= 3) {
        tamanio_proceso = atoi(argv[2]);
    } 
    
    iniciar_modulo(path_config);
    iniciar_conexiones();
    
    process_create(path_instrucciones,tamanio_proceso);
    //log_trace(logger_kernel,"main envio a crear procesos y espera a que se termine el planificador largo plazo(while 1)");
    pthread_join(hilos->hilo_planif_largo_plazo, NULL);
    return 0;
}

void iterator(char* value) {
	log_info(logger_kernel,"%s", value);
}