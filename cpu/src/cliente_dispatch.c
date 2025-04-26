#include"../include/cliente_dispatch.h"
char* puerto_dispatch;
int fd_mod2 = -1;
int respuesta_syscall;
//pcb *pcb_actual;

void* crear_cliente_dispatch(void* arg){
    char *ip_cpu = (char *)arg;
    log_trace(logger_cpu, "Empieza crear_cliente_dispatch");

    log_trace(logger_cpu, "Valor de PUERTO_KERNEL_DISPATCH: %s", cfg_cpu->PUERTO_KERNEL_DISPATCH);
    

    puerto_dispatch = malloc((strlen(cfg_cpu->PUERTO_KERNEL_DISPATCH) + 1) * sizeof(char));
    if (puerto_dispatch != NULL) {
        strcpy(puerto_dispatch, cfg_cpu->PUERTO_KERNEL_DISPATCH);
    }
    else{
        log_trace(logger_cpu,"Error al asignar memoria a variable del puerto");
    }
    //strcpy(puerto_dispatch, cfg_cpu->PUERTO_KERNEL_DISPATCH);
    log_trace(logger_cpu, "Crea puerto_dispatch");
    printf("El puerto_dispatch es: %s", puerto_dispatch);
    fd_mod2 = iniciar_cliente(logger_cpu, "CLIENTE CPU DISPATCH", ip_cpu, puerto_dispatch);
    log_trace(logger_cpu, "Inicio cliente");
    if (fd_mod2 == 0) {
        log_error(logger_cpu, "Fallo al crear el cliente cpu dispatch, cerrando cpu");
        return EXIT_FAILURE;
    }
    

//log_trace(logger_cpu, "POST SEMAFORO");
  //     sem_post(&sem_valor_instruccion);
    while (cliente_kernel_dispatch(logger_cpu, "DISPATCH", (uint32_t)fd_mod2,&conexion_kernel_dispatch));
}

int cliente_kernel_dispatch(t_log *logger, char *server_name, int server_socket, int *global_socket) {
    log_trace(logger_cpu, "entra a server escuchar");
    int cliente_socket = esperar_cliente(logger, server_name, server_socket);
    log_trace(logger_cpu, "cliente conectado socket %d", cliente_socket);
    *global_socket = cliente_socket; 
    
    sem_post(&sem_conexion_dispatch_iniciado);
    if (cliente_socket != -1) {
        pthread_t atenderProcesoNuevo;
        t_procesar_conexion_args *args = malloc(sizeof(t_procesar_conexion_args));
     
        args->fd = cliente_socket;
        args->server_name = server_name;
        // Agregar el socket a la lista global
       // int* socket_ptr = malloc(sizeof(int));
      //  *socket_ptr = cliente_socket;
      //  list_add(lista_sockets_global, socket_ptr);
    
        pthread_create(&atenderProcesoNuevo, NULL,(void*)procesar_conexion_dispatch,(void*)args);
        pthread_detach(atenderProcesoNuevo);
        return 1;
    }
    return 0;
}


void procesar_conexion_dispatch(void *v_args){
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
