#include "../include/init_kernel.h"

void* evaluar_suspension(void* arg) {
    t_pcb* pcb = (t_pcb*)arg;

    usleep(config_kernel->tiempo_suspension * 1000);

    // Si después de ese tiempo sigue bloqueado → lo paso a SUSP. BLOCKED
    if (pcb->estado == BLOCKED) {
        log_info(logger_kernel, "## (%d) Excedió tiempo en BLOCKED, pasa a SUSP. BLOCKED", pcb->pid);

        sem_wait(&(semaforos->mutex_lista_blocked));
        list_remove_element(lista_blocked, pcb);
        list_add_in_index(lista_blocked, 0, pcb);
        sem_post(&(semaforos->mutex_lista_blocked));

        pasar_blocked_a_suspblocked();

        

        notificar_suspension_memoria(pcb);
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
            if(respuesta==PASAR_A_SWAP_RTA_OK){
                //TODO: REVISAR
            }

}
