#include "../include/conexion.h"
int socket_memoria;
int socket_cpu;

t_instruccion* obtener_instruccion(uint32_t pid,uint32_t pc) {
    t_list_iterator* i_instrucciones = list_iterator_create(instrucciones);
    t_instruccion* instruccion;

    while(list_iterator_has_next(i_instrucciones)) {
        instruccion = list_iterator_next(i_instrucciones);

        if(instruccion->pid == pid && instruccion->nro_instruccion == pc) {
            loggear_instruccion(instruccion);
            list_iterator_remove(i_instrucciones);
            break;
        }
    }

    list_iterator_destroy(i_instrucciones);

    return instruccion;
}

// Funcion que inicia los socket de memoria y los demas modulos
void iniciar_conexiones(char *ip_memoria)
{

    socket_memoria = iniciar_servidor(logger_memoria, "Server Memoria", ip_memoria, cfg_memoria->PUERTO_ESCUCHA);

    socket_cpu = esperar_cliente(logger_memoria, "Cpu", socket_memoria);

    // Atiendo a 1 CPU
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void *)memoria_atender_cpu, NULL);
    log_trace(logger_memoria, "Conexion con Cpu exitosa");
    pthread_detach(hilo_cpu);

    // Atiendo a multiples conexiones al Kernel
    while (1)
    {

        int socket_aux;
        int *nuevo_socket = malloc(sizeof(int));

        socket_aux = esperar_cliente(logger_memoria, "Kernel", socket_memoria);
        pthread_t hilo_kernel;
        *nuevo_socket = socket_aux;
        pthread_create(&hilo_kernel, NULL, (void *)memoria_atender_kernel, nuevo_socket);
        pthread_detach(hilo_kernel);
        log_info(logger_memoria, "## Kernel conectado - FD del socket:  %d", socket_aux);
    }
}