#include"../include/cliente_dispatch.h"
int fd_dispatch = -1;
int respuesta_syscall;
//pcb *pcb_actual;

void* atender_cliente_dispatch(void* arg){
    char *ip_cpu = (char *)arg;
    log_trace(logger_cpu, "Empieza atender_cliente_dispatch");
    log_trace(logger_cpu, "Valor de PUERTO_KERNEL_DISPATCH: %s", cfg_cpu->PUERTO_KERNEL_DISPATCH);
    
    fd_dispatch = crear_conexion(logger_cpu, "KERNEL DISPATCH", ip_cpu, cfg_cpu->PUERTO_KERNEL_DISPATCH);

    if (fd_dispatch == 0) {
        log_error(logger_cpu, "Fallo al crear conexión con kernel dispatch, cerrando cpu %s", cpu_nombre);
        return NULL;
    }
    log_trace(logger_cpu, "Inicio de cliente dispatch exitoso");

    // HANDSHAKE
    if (!realizar_handshake_con_kernel(fd_dispatch, "Kernel dispatch")) return NULL;

    log_trace(logger_cpu, "Handshake con kernel dispatch exitoso");
    
    while (cliente_kernel_dispatch(logger_cpu, "DISPATCH", (uint32_t)fd_dispatch,&conexion_kernel_dispatch));
}

int cliente_kernel_dispatch(t_log *logger, char *server_name, int server_socket, int *global_socket) {
    log_trace(logger_cpu, "Esperando proceso para ejecutar");
    int cliente_socket = esperar_cliente(logger, server_name, server_socket);
    log_trace(logger_cpu, "cliente conectado socket %d", cliente_socket);
    *global_socket = cliente_socket; 
    
    return 0;
}


void* procesar_conexion_dispatch(void *v_args){
     t_procesar_conexion_args *args = (t_procesar_conexion_args *) v_args;

    int cliente_socket = args->fd;
    char *server_name = args->server_name;
    free(args);

     op_code cop;
 
    while (cliente_socket != -1) {
   
        if (recv(cliente_socket, &cop, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
            log_trace(logger_cpu, "DISCONNECT! KERNEL");

            break;
        }
           printf("COP:%d\n",cop);

        switch (cop){
    
            case PROCESO_EJECUTAR:
            {
                
                break;
            }
            default:
            {
                printf("Codigo de operacion no identifcado\n");
                break;
            }
           
        }   
 
    }
}
