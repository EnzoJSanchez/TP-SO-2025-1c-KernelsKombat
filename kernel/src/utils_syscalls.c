#include "../include/init_kernel.h"


t_pcb* crear_pcb(int tam_proceso, char* archivo_instrucciones) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->tamanio_proceso = tam_proceso;
    pcb->metricasDeEstado = list_create();
    pcb->metricasDeTiempo = list_create();
    pcb->estimacion_rafaga = config_kernel->estimacion_rafaga;
    pcb->tiempo_restante = 0.0;
    pcb->pid = contador_pid++;
    pcb->pc = 0;
    pcb->tiempo_cpu = 0;
    pcb->cronometro_estado = temporal_create();
    pcb->ruta_pseudocodigo = strdup(archivo_instrucciones);
    pcb->fue_suspendido = false;                               
    pthread_mutex_init(&pcb->mutex_pcb, NULL);                 

    return pcb;
}


void enviar_solicitud_espacio_a_memoria(t_pcb* pcb,int socket){
    //memoria solo necesita tamanio de proceso y el pid 
    t_paquete* paquete_a_enviar=crear_paquete(INICIAR_PROCESO);
    agregar_a_paquete(paquete_a_enviar,&(pcb->pid),sizeof(uint32_t));

    agregar_a_paquete(paquete_a_enviar,&(pcb->tamanio_proceso),sizeof(uint32_t));
    agregar_a_paquete(paquete_a_enviar, pcb->ruta_pseudocodigo, strlen(pcb->ruta_pseudocodigo) + 1);

    enviar_paquete(paquete_a_enviar,socket);
    log_warning(logger_kernel,"envio a memoria crear proceso:%d, tamanio:%d",pcb->pid,pcb->tamanio_proceso);
    eliminar_paquete(paquete_a_enviar);
}

void enviar_notificacion_cambio_swap_a_memoria(t_pcb* pcb, int socket){
    t_paquete* paquete_a_enviar=crear_paquete(SUSPENDER_PROCESO);
    agregar_a_paquete(paquete_a_enviar,&(pcb->pid),sizeof(uint32_t));

    agregar_a_paquete(paquete_a_enviar,&(pcb->tamanio_proceso),sizeof(uint32_t));
    enviar_paquete(paquete_a_enviar,socket);
    log_warning(logger_kernel,"Notifico a memoria cambio a swap:%d, tamanio:%d",pcb->pid,pcb->tamanio_proceso);
    eliminar_paquete(paquete_a_enviar);
}

int recibir_resp_de_memoria_a_solicitud(int socket_memoria){
    int cod=-1;
    cod=recibir_operacion(socket_memoria);
    t_list* paquete_respuesta_memoria = recibir_paquete(socket_memoria);
    list_destroy_and_destroy_elements(paquete_respuesta_memoria,free);
    return cod;
}

void enviar_thread_a_cpu(t_pcb* pcb_a_ejecutar){
    t_cpu* cpu_a_usar = conseguir_cpu_libre();
    if (cpu_a_usar == NULL) return;
    asignar_proceso_a_cpu(cpu_a_usar, &pcb_a_ejecutar->pid);
    pcb_a_ejecutar->tiempo_cpu = get_tiempo_actual();
    t_paquete * paquete=crear_paquete(PROCESO_EJECUTAR);
    uint32_t valor_pid=(uint32_t)(pcb_a_ejecutar->pid);
    uint32_t pc=(uint32_t)(pcb_a_ejecutar->pc);
    agregar_a_paquete(paquete,&valor_pid,sizeof(uint32_t));
    agregar_a_paquete(paquete,&pc,sizeof(uint32_t));
    sem_wait(&(semaforos->mutex_conexion_dispatch));
    enviar_paquete(paquete,cpu_a_usar->socket_dispatch);
    sem_post(&(semaforos->mutex_conexion_dispatch));
    eliminar_paquete(paquete);
}

t_pcb* buscar_en_lista_y_cancelar(t_list* lista,int pid,sem_t* sem){
    sem_wait(sem);
    for(int i=0;i<list_size(lista);i++){
        t_pcb* pcb=(t_pcb*)list_get(lista,i);
        if(pcb->pid==pid){
            list_remove(lista,i);
            sem_post(sem);
            return pcb;
        }
    }
    sem_post(sem);
    return NULL;
}

t_pcb* buscar_en_lista(t_list* lista,int pid,sem_t* sem){
    sem_wait(sem);
    for(int i=0;i<list_size(lista);i++){
        t_pcb* pcb=(t_pcb*)list_get(lista,i);
        if(pcb->pid==pid){
            sem_post(sem);
            return pcb;
        }
    }
    sem_post(sem);
    return NULL;
}

void* enviar_a_memoria_proceso_saliente(void* t) {
    t_pcb* pcb = (t_pcb*)t;
    t_paquete *paquete = crear_paquete(FINALIZAR_PROCESO);
    agregar_a_paquete(paquete, &(pcb->pid), sizeof(uint32_t));
    int fd_memoria = conectar_a_memoria();
    enviar_paquete(paquete, fd_memoria);

    int rta = recibir_resp_de_memoria_a_solicitud(fd_memoria);
    if (rta == FINALIZAR_PROCESO_RTA_OK) {
        loguear_metricas(pcb);
        // sem_post(&(semaforos->sem_espacio_liberado_por_proceso));
        sem_post(&(semaforos->hay_espacio_en_memoria));
        pthread_mutex_lock(&(semaforos->mutex_hay_espacio));
        hay_espacio = true;
        pthread_mutex_unlock(&(semaforos->mutex_hay_espacio));
    } else {
        log_trace(logger_kernel, "## MEMORIA no logró finalizar el proceso %d", pcb->pid);
    }

    close(fd_memoria);
    eliminar_paquete(paquete);

    usleep(config_kernel->tiempo_suspension * 2 * 1000);
    pthread_mutex_destroy(&pcb->mutex_pcb); 

    return NULL;
}
