#include"../include/cliente_interrupt.h"

void* atender_cliente_interrupt(void* arg){
    char *ip_kernel = (char *)arg;
    log_trace(logger_cpu, "Empieza atender_client_interrupt");
    log_trace(logger_cpu, "Valor de PUERTO_KERNEL_INTERRUPT: %s", cfg_cpu->PUERTO_KERNEL_INTERRUPT);
    
    socket_kernel_interrupt = crear_conexion(logger_cpu, "KERNEL INTERRUPT", ip_kernel,  cfg_cpu->PUERTO_KERNEL_INTERRUPT);

    if (socket_kernel_interrupt == -1) {
        log_error(logger_cpu, "Fallo al crear conexión con kernel interrupt");
        return NULL;
    }
    log_trace(logger_cpu, "Inicio de cliente interrupt exitoso");

    // HANDSHAKE
    if (!realizar_handshake_con_kernel(socket_kernel_interrupt, "Kernel interrupt")) return NULL;

    log_trace(logger_cpu, "Handshake con kernel interrupt exitoso");
    
    // Aviso de conexión hecha
    sem_post(&sem_conexion_interrupt_iniciada);
    
    procesar_conexion_interrupt(logger_cpu, "INTERRUPT");
}

int procesar_conexion_interrupt(t_log *logger, char *server_name) {
    log_trace(logger_cpu, "Esperando interrupcion del kernel");

    // sem_post(&sem_conexion_interrupt_iniciado);
    op_code cop;

    while (socket_kernel_interrupt != 0) {

        if (recv(socket_kernel_interrupt, &cop, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
            log_trace(logger_cpu, "DISCONNECT! KERNEL");

            break;
        }
        
        printf("COP:%d\n",cop);

        switch (cop){   
            
            case RESPUESTA_SYSCALL:
                {
                log_trace(logger_cpu, "Recibiendo respuesta syscall");
                t_list* params_syscall= (char*)recibir_paquete(socket_kernel_interrupt);

                respuesta_syscall=*((int*)list_get(params_syscall,0));
                log_trace(logger_cpu,"“## Llega interrupción al puerto Interrupt”");
                sem_post(&sem_respuesta_syscall);

                list_destroy_and_destroy_elements(params_syscall,free);
                
                break;
            }
            case INTERRUPCION:
            {
                log_trace(logger_cpu, "Interrupción de proceso");
                log_trace(logger_cpu,"“## Llega interrupción al puerto Interrupt”");
                // Recibo PID
                uint32_t pid_interrupcion;
                recv(socket_kernel_interrupt, &pid_interrupcion, sizeof(uint32_t), MSG_WAITALL);

                // Checkeo si el pid de la interrupción es el mismo al pid que esta ejecutando
                pthread_mutex_lock(&mutex_proceso_actual);
                if (pid_interrupcion != proceso_actual->pid){
                    log_trace(logger_cpu, "EL pid pasado por conexión interrupt es distinto al pid que esta ejecutando en la cpu");
                    break;
                }
                pthread_mutex_unlock(&mutex_proceso_actual);

                // Cambio variable global de interrupción
                pthread_mutex_lock(&mutex_interrupcion_kernel);
                interrupcion_kernel = true;
                pthread_mutex_unlock(&mutex_interrupcion_kernel);

                break;
            }
            default:
            {
                printf("Codigo de operacion no identifcado\n");
                break;
            }
        }   
    }
    return 0;
}


     
   
    

    

 
