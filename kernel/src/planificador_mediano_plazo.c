#include "../include/init_kernel.h"
void* evaluar_suspension(void* arg) {
    t_pcb* pcb = (t_pcb*)arg;
    usleep(config_kernel->tiempo_suspension * 1000);
    pthread_mutex_lock(&pcb->mutex_pcb);
    bool estado = pcb-estado == BLOCKED;
    pthread_mutex_unlock(&pcb->mutex_pcb);

    if (estado) {
        log_info(logger_kernel, "## (%d) Excedió tiempo en BLOCKED, pasa a SUSP. BLOCKED", pcb->pid);
        sem_wait(&semaforos->mutex_suspension);

        pasar_blocked_a_suspblocked(pcb->pid);
        notificar_suspension_memoria(pcb);
        
        sem_post(&semaforos->mutex_suspension);
    }

    return NULL;
}


void notificar_suspension_memoria(t_pcb* un_pcb){
    int socket_memoria=conectar_a_memoria();
    //enviar_solicitud_espacio_a_memoria(un_pcb,socket_memoria);
    enviar_notificacion_cambio_swap_a_memoria(un_pcb,socket_memoria);
    int respuesta=recibir_resp_de_memoria_a_solicitud(socket_memoria);
    finalizar_conexion(socket_memoria);
    close(socket_memoria);
    if(respuesta==SUSPENSION_OK){
        // sem_post(&(semaforos->sem_procesos_new));
        sem_post(&(semaforos->hay_espacio_en_memoria));
        pthread_mutex_lock(&(semaforos->mutex_hay_espacio));
        hay_espacio = true;
        pthread_mutex_unlock(&(semaforos->mutex_hay_espacio));
    }
}
