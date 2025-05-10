#include "../include/conexion.h"
int socket_memoria;
int socket_cpu;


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

void agregar_instrucciones_prueba() {
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->pid = 15;
    instruccion->codigo_instruccion = 3;
    instruccion->nro_instruccion = 3;
    instruccion->tam_par_uno = 0;
    instruccion->tam_par_dos = 0;
    instruccion->parametro[0] = NULL;
    instruccion->parametro[1] = NULL;

    list_add(instrucciones,instruccion);

    t_instruccion* instruccion2 = malloc(sizeof(t_instruccion));
    instruccion2->pid = 4;
    instruccion2->codigo_instruccion = 7;
    instruccion2->nro_instruccion = 2;
    instruccion2->tam_par_uno = 0;
    instruccion2->tam_par_dos = 0;
    instruccion2->parametro[0] = NULL;
    instruccion2->parametro[1] = NULL;

    list_add(instrucciones,instruccion2);
    
    return;
}