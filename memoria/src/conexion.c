#include "../include/conexion.h"

// Funcion que inicia los servidores y sockets
void iniciar_servidores(char *ip_memoria)
{

    iniciar_conexiones(ip_memoria);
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
