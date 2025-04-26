#include"../include/cliente_interrupt.h"
char * puerto_interrupt;
int fd_mod3 = -1;

void* crear_cliente_interrupt(void* arg){
    char *ip_cpu = (char *)arg;
    log_trace(logger_cpu, "empieza crear_servidor_interrupt");

    log_trace(logger_cpu, "valor de PUERTO_KERNEL_INTERRUPT: %s", cfg_cpu->PUERTO_KERNEL_INTERRUPT);
    

    puerto_interrupt = malloc((strlen(cfg_cpu->PUERTO_KERNEL_INTERRUPT) + 1) * sizeof(char));
if (puerto_interrupt != NULL) {
    strcpy(puerto_interrupt, cfg_cpu->PUERTO_KERNEL_INTERRUPT);
}
else{
    log_trace(logger_cpu,"error al asignar memoria a variable del puerto");
}
    //strcpy(puerto_interrupt, cfg_cpu->PUERTO_KERNEL_INTERRUPT);
    log_trace(logger_cpu, "crea puerto_interrupt");
    printf("El puerto_interrupt es: %s", puerto_interrupt);
    fd_mod3 = iniciar_servidor(logger_cpu, "SERVER CPU INTERRUPT", ip_cpu,  puerto_interrupt);
    log_trace(logger_cpu, "inicio servidor");
    if (fd_mod3 == 0) {
        log_error(logger_cpu, "Fallo al crear el servidor, cerrando cpu");
        return EXIT_FAILURE;
    }
log_trace(logger_cpu, "va a escuchar");
    while (cliente_kernel_interrupt(logger_cpu, "INTERRUPT", (uint32_t)fd_mod3,&conexion_kernel_interrupt));
}

int cliente_kernel_interrupt(t_log *logger, char *server_name, int server_socket, int *global_socket) {
    log_trace(logger_cpu, "entra a server escuchar");
    int cliente_socket = esperar_cliente(logger, server_name, server_socket);
    log_trace(logger_cpu, "sale de esperar_cliente");
    *global_socket = cliente_socket;
    sem_post(&sem_conexion_interrupt_iniciado);
    if (cliente_socket != -1) {
        pthread_t atenderProcesoNuevo;
         t_procesar_conexion_args *args = malloc(sizeof(t_procesar_conexion_args));
 
        args->fd = cliente_socket;
        args->server_name = server_name;
        //pthread_create(&atenderProcesoNuevo, NULL,procesar_conexion,cliente_socket);//TODO:Redefinir procesar_conexion para que reciba un PCB
        pthread_create(&atenderProcesoNuevo, NULL,(void*)procesar_conexion_interrupt,(void*)args);
        pthread_detach(atenderProcesoNuevo);
        return 1;
    }
    return 0;
}


void procesar_conexion_interrupt(void *v_args){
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
            case FIN_DE_QUANTUM:
            {
                pthread_mutex_lock(&mutex_interrupcion_kernel);  
                t_list *params_fin_q = recibir_paquete(cliente_socket);
                int pid=*((int *)list_get(params_fin_q, 0));
                int tid=*((int *)list_get(params_fin_q, 1));    
                log_info(logger_cpu, "## Llega interrupción al puerto Interrupt para pid:%d tid:%d",pid, tid); // LOG OBLIGATORIO

                //log_trace(logger_cpu, "##EJECUTANDO PID:%d ,TID: %d",proceso_actual->pid, proceso_actual->tid); 
                //pthread_mutex_lock(&mutex_proceso_actual);
                //proceso_actual = NULL;//TODO: no deberia hacer: interrupcion_kernel=true en lugar del proceso?? 
               // pthread_mutex_unlock(&mutex_proceso_actual);
                interrupcion_kernel=true;           
                list_destroy_and_destroy_elements(params_fin_q,free);
                pthread_mutex_unlock(&mutex_interrupcion_kernel);  
                break;

            }
            case RESPUESTA_SYSCALL:
                {
                log_trace(logger_cpu, "Recibiendo respuesta syscall");
                t_list* params_syscall= (char*)recibir_paquete(cliente_socket);

                respuesta_syscall=*((int*)list_get(params_syscall,0));

                sem_post(&semaforo_respuesta_syscall);

                list_destroy_and_destroy_elements(params_syscall,free);
                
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