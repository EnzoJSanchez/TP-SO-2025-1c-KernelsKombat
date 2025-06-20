#include "../include/conexion.h"
int socket_memoria;
int socket_cpu;

t_instruccion *obtener_instruccion(uint32_t pid, uint32_t pc)
{
    t_list_iterator *i_instrucciones = list_iterator_create(instrucciones);
    t_instruccion *instruccion;

    while (list_iterator_has_next(i_instrucciones))
    {
        instruccion = list_iterator_next(i_instrucciones);

        if (instruccion->pid == pid && instruccion->nro_instruccion == pc)
        {
            loggear_instruccion(instruccion);
            list_iterator_remove(i_instrucciones);
            break;
        }
    }

    list_iterator_destroy(i_instrucciones);

    return instruccion;
}

void levantar_multihilo_kernel() {
    while(1) {
        int socket_kernel_aux = esperar_cliente(logger_memoria, "Kernel", socket_memoria);
        int *nuevo_socket_kernel = malloc(sizeof(int));
        *nuevo_socket_kernel = socket_kernel_aux;

        pthread_t hilo_kernel;
        pthread_create(&hilo_kernel, NULL, (void *)memoria_atender_kernel, nuevo_socket_kernel);
        pthread_detach(hilo_kernel);
        //log_info(logger_memoria, "Kernel conectado - FD del socket:  %d", socket_kernel_aux);
    }
}

void levantar_multihilo_cpu() {
    while (1) {
        int socket_cpu_aux;
        socket_cpu_aux = esperar_cliente(logger_memoria, "CPU", socket_memoria);
        int *nuevo_socket_cpu = malloc(sizeof(int));
        *nuevo_socket_cpu = socket_cpu_aux;

        pthread_t hilo_cpu;
        pthread_create(&hilo_cpu, NULL, (void *)memoria_atender_cpu, nuevo_socket_cpu);
        pthread_detach(hilo_cpu);
        //log_info(logger_memoria, "CPU Conectada - FD del socket:  %d", socket_cpu_aux);
    }
}

// Funcion que inicia los socket de memoria y los demas modulos
void iniciar_conexiones(char *ip_memoria) {
    socket_memoria = iniciar_servidor(logger_memoria, "Server Memoria", ip_memoria, cfg_memoria->PUERTO_ESCUCHA);

    pthread_t hilo_conexiones_kernel;
    pthread_t hilo_conexiones_cpu;

    pthread_create(&hilo_conexiones_kernel, NULL, (void *)levantar_multihilo_kernel,NULL);
    pthread_create(&hilo_conexiones_cpu, NULL, (void *)levantar_multihilo_cpu,NULL);

    pthread_join(hilo_conexiones_kernel,NULL);
    pthread_join(hilo_conexiones_cpu,NULL);
}