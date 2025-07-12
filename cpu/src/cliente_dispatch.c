#include"../include/cliente_dispatch.h"

void* atender_cliente_dispatch(void* arg){
    char *ip_kernel = (char *)arg;
    log_trace(logger_cpu, "Empieza atender_cliente_dispatch");
    log_trace(logger_cpu, "Valor de PUERTO_KERNEL_DISPATCH: %s", cfg_cpu->PUERTO_KERNEL_DISPATCH);
    
    socket_kernel_dispatch = crear_conexion(logger_cpu, "KERNEL DISPATCH", ip_kernel, cfg_cpu->PUERTO_KERNEL_DISPATCH);

    if (socket_kernel_dispatch == 0) {
        log_error(logger_cpu, "Fallo al crear conexión con kernel dispatch");
        return NULL;
    }
    log_trace(logger_cpu, "Inicio de cliente dispatch exitoso");

    // HANDSHAKE
    if (!realizar_handshake_con_kernel(socket_kernel_dispatch, "Kernel dispatch")) return NULL;
    
    log_trace(logger_cpu, "Handshake con kernel dispatch exitoso");

    // Aviso de conexión hecha
    sem_post(&sem_conexion_dispatch_iniciada);
    procesar_conexion_dispatch(logger_cpu, "DISPATCH");
    close(socket_kernel_dispatch);
    return NULL;
}

int procesar_conexion_dispatch(t_log *logger, char *server_name){
    log_trace(logger_cpu, "Esperando proceso para ejecutar");

    // Iniciar la conexión interrupt
    sem_post(&sem_esperar_conexion_dispatch);
    op_code cop;
 
    while (1) {

        if (recv(socket_kernel_dispatch, &cop, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
            log_trace(logger_cpu, "DISCONNECT! KERNEL");
            apagar_cpu = true;
            sem_post(&sem_inicio_ejecucion);
            return 0;
        }
        // printf("COP:%d\n",cop);

        switch (cop){
            case PROCESO_EJECUTAR:
            {
                log_trace(logger_cpu, "Llega nuevo proceso a ejecutar");
                sem_wait(&sem_nuevo_proceso);
                // Recibo el pid y pc, y los agrego a una lista
                t_list* lista_paquete_proceso_ejecutar = recibir_paquete(socket_kernel_dispatch);
                // Reseteo cpu
                pthread_mutex_lock(&mutex_interrupcion_kernel);
                pthread_mutex_lock(&mutex_proceso_actual);
                resetear_cpu();
                pthread_mutex_unlock(&mutex_proceso_actual);
                pthread_mutex_unlock(&mutex_interrupcion_kernel);
                
                // Cargo el pid y pc en una estructura tipo t_proceso
                t_proceso *proceso_nuevo = proceso_deserializar(lista_paquete_proceso_ejecutar);
                // Asigno proceso a variable compartida
                pthread_mutex_lock(&mutex_proceso_actual);
                proceso_actual = proceso_nuevo;
                pthread_mutex_unlock(&mutex_proceso_actual);

                // Inicio la ejecucion
                sem_post(&sem_inicio_ejecucion);
                
                // Libero memoria
                pthread_mutex_unlock(&mutex_proceso_actual);
                list_destroy_and_destroy_elements(lista_paquete_proceso_ejecutar,free);

                break;
            }
            default:
            {
                printf("Codigo de operacion no identifcado en sockect dispatch\n");
                break;
            }
           
        }   
 
    }
    return 0;
}
