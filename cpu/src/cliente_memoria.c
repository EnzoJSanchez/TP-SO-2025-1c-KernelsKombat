#include "../include/cliente_memoria.h"

void* atender_memoria(void *socket_mr) {
    int *socket_memoria_server = *(int *)socket_mr;

    if (!realizar_handshake_con_memoria(socket_memoria_server)) return NULL;

    log_trace(logger_cpu,"conexion memoria %d",socket_memoria);
  // free(socket);
    op_code cop;
  
    while (socket_memoria_server != -1) {

        if (recv(socket_memoria_server, &cop, sizeof(int32_t), MSG_WAITALL) != sizeof(int32_t)) {
            log_trace(logger_cpu, "DISCONNECT! Atender memoria");

            break;
        }
        switch (cop) {
            case SOLICITUD_INSTRUCCION_RTA:
                log_trace(logger_cpu, "SE RECIBE INSTRUCCION DE MEMORIA");

                t_list* lista_paquete_instruccion_rec = recibir_paquete(socket_memoria_server);
                log_trace(logger_cpu, "Paquete recibido");

                instr_t* instruccion_recibida = instruccion_deserializar(lista_paquete_instruccion_rec);

                if (instruccion_recibida != NULL) {
                    // Liberar prox_inst anterior antes de asignar uno nuevo
                    if (prox_inst != NULL) {
                        free_instr(prox_inst);
                        prox_inst = NULL;
                    }
                    prox_inst = instruccion_recibida;
                    log_trace(logger_cpu, "EL codigo de instrucción es %d ",prox_inst->id);

                    // Liberar lista después de su uso
                    list_destroy_and_destroy_elements(lista_paquete_instruccion_rec, free);

                    // Semáforo para el flujo del FETCH
                    // sem_post(&sem_valor_instruccion);
                } else {
                    log_error(logger_cpu, "Error al deserializar la instrucción");
                    list_destroy_and_destroy_elements(lista_paquete_instruccion_rec, free);
                }
                break;
                default:
                {
                    log_error(logger_cpu, "Operacion invalida enviada desde Memoria:%d",cop);
                    break;
                }
            break;
        }
    }
}