#include "../include/main.h"

int main(int argc, char *argv[])
{
    /*if (argc < 2) {
        fprintf(stderr, "Uso: %s <nombre_cpu>\n", argv[0]);
        return EXIT_FAILURE;
    }*/
    
    path_config = "config/cpu.config";//argv[0];
    cpu_nombre = "CPU";//argv[1];

    if(argc >= 2)
        cpu_nombre = argv[1];
    
    if(argc >= 3) {
        char* nombre_archivo = argv[2];
        char* prefijo = "config/";
        int longitud_total = strlen(prefijo) + strlen(nombre_archivo) + 1;

        path_config = malloc(longitud_total);
        if (path_config == NULL) {
            perror("malloc");
            return 1;
        }

        strcpy(path_config, prefijo);
        strcat(path_config, nombre_archivo);
    }
    
    if (!init(path_config) || !cargar_configuracion(path_config))
    {
        log_error(logger_cpu, "No se pudo inicializar configuración módulo cpu");
        liberar_memoria();
        return EXIT_FAILURE;
    }

    if(argc >= 3) free(path_config);
    

    log_trace(logger_cpu, "Iniciando %s", cpu_nombre);

    //////////////////////////// CONEXIÓN CON MEMORIA ////////////////////////////
    log_trace(logger_cpu, "Crea la conexion con memoria");
    socket_memoria = crear_conexion(logger_cpu, "MEMORIA", cfg_cpu->IP_MEMORIA, cfg_cpu->PUERTO_MEMORIA);

    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, atender_memoria, &socket_memoria);
    // log_trace(logger_cpu,"Conexión memoria: %d",socket_memoria);

    inicializar_estructuras();

    //////////////////////////// CONEXIONES CON KERNEL ////////////////////////////
    pthread_t hilo_cliente_dispatch;
    pthread_create(&hilo_cliente_dispatch, NULL, atender_cliente_dispatch, cfg_cpu->IP_KERNEL);
    // pthread_detach(cliente_dispatch);

    pthread_t hilo_cliente_interrupt;
    pthread_create(&hilo_cliente_interrupt, NULL, atender_cliente_interrupt, cfg_cpu->IP_KERNEL);
    // pthread_detach(cliente_interrupt);
    

    //////////////////////////// CICLO DE INSTRUCCIÓN ////////////////////////////
    sem_wait(&sem_conexion_dispatch_iniciada);
    sem_wait(&sem_conexion_interrupt_iniciada);
    sem_wait(&sem_conexion_memoria);
    pthread_t hilo_ciclo_de_instruccion;
    pthread_create(&hilo_ciclo_de_instruccion, NULL, ejecutar_ciclo_de_instrucciones, NULL);


    pthread_join(hilo_memoria, NULL);
    pthread_join(hilo_cliente_dispatch, NULL);
    pthread_join(hilo_cliente_interrupt, NULL);
    pthread_join(hilo_ciclo_de_instruccion, NULL);
    liberar_memoria();
}


