#include "../include/conexion.h"
int socket_memoria;
int socket_cpu;

t_instruccion *obtener_instruccion(uint32_t pid, uint32_t pc)
{
    pthread_mutex_lock(&mutex_instrucciones);
    t_list_iterator *i_instrucciones = list_iterator_create(instrucciones);
    t_instruccion *instruccion;

    while (list_iterator_has_next(i_instrucciones))
    {
        instruccion = list_iterator_next(i_instrucciones);

        if (instruccion->pid == pid && instruccion->nro_instruccion == pc)
        {
            loggear_instruccion(instruccion);
            break;
        }
    }

    list_iterator_destroy(i_instrucciones);
    pthread_mutex_unlock(&mutex_instrucciones);

    return instruccion;
}


// Funcion que inicia los socket de memoria y los demas modulos
void iniciar_conexiones(char *ip_memoria) {
    socket_memoria = iniciar_servidor(logger_memoria, "Server Memoria", ip_memoria, cfg_memoria->PUERTO_ESCUCHA);

     while (1) {
        int socket_cliente = esperar_cliente(logger_memoria, "Memoria", socket_memoria);
        int* socket_nuevo = malloc(sizeof(int));
        *socket_nuevo = socket_cliente;

        // Recibir código de operación de handshake
        op_code handshake;
        recv(socket_cliente, &handshake, sizeof(op_code), MSG_WAITALL);

        pthread_t hilo_cliente;

        switch(handshake) {
            case HANDSHAKE_CPU:
                log_info(logger_memoria, "Se conectó CPU");
                pthread_create(&hilo_cliente, NULL, (void*)memoria_atender_cpu, socket_nuevo);
                pthread_detach(hilo_cliente);
                break;
            case HANDSHAKE_KERNEL:
                log_info(logger_memoria, "## Kernel Conectado - FD del socket: <%d>",socket_cliente);
                pthread_create(&hilo_cliente, NULL, (void*)memoria_atender_kernel, socket_nuevo);
                pthread_detach(hilo_cliente);
                break;
            default:
                log_error(logger_memoria, "Cliente desconocido con handshake: %d", handshake);
                close(socket_cliente);
                free(socket_nuevo);
                break;
        }
    }
}