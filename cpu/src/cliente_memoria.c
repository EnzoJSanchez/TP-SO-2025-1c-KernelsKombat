#include "../include/cliente_memoria.h"

void* atender_memoria(void *socket_mr) {
    int *socket_memoria_server = *(int *)socket_mr;

    if (!realizar_handshake_con_memoria(socket_memoria_server)) return NULL;

    log_trace(logger_cpu,"Conexion con memoria, socket: %d",socket_memoria);

    // Aviso de conexion hecha
    sem_post(&sem_conexion_memoria);
    op_code cop;
  
    while (socket_memoria_server != -1) {

        if (recv(socket_memoria_server, &cop, sizeof(int32_t), MSG_WAITALL) != sizeof(int32_t)) {
            log_trace(logger_cpu, "DISCONNECT! Socket memoria");
            break;
        }
        switch (cop) {
            case SOLICITUD_INSTRUCCION_RTA:
            {
                log_trace(logger_cpu, "Se recibe instrucción de memoria");

                t_list* lista_paquete_instruccion_rec = recibir_paquete(socket_memoria_server);

                instr_t* instruccion_recibida = instruccion_deserializar(lista_paquete_instruccion_rec);

                if (instruccion_recibida != NULL) {
                    // Liberar instr_a_ejecutar anterior antes de asignar uno nuevo
                    if (instr_a_ejecutar != NULL) {
                        free_instr(instr_a_ejecutar);
                        instr_a_ejecutar = NULL;
                    }
                    instr_a_ejecutar = instruccion_recibida;
                    log_trace(logger_cpu, "EL código de instrucción es %d ",instr_a_ejecutar->id);

                    // Liberar lista después de su uso
                    list_destroy_and_destroy_elements(lista_paquete_instruccion_rec, free);

                    // Semáforo para el flujo del FETCH
                    sem_post(&sem_valor_instruccion);
                } else {
                    log_error(logger_cpu, "Error al deserializar la instrucción");
                    list_destroy_and_destroy_elements(lista_paquete_instruccion_rec, free);
                }
                break;
            }
            case WRITE_MEMORIA_RTA_OK:
            {
                t_list* lista_paquete_memoria_ok = recibir_paquete(socket_memoria_server);
                sem_post(&sem_esperando_write_mem);
                list_destroy_and_destroy_elements(lista_paquete_memoria_ok,free);
                break;
            } 
            case WRITE_MEMORIA_RTA_ERROR:
            {
                t_list* lista_paquete_memoria_error = recibir_paquete(socket_memoria_server);
                error_write_memoria = true;
                log_error(logger_cpu, "Error al escribir en memoria");
                sem_post(&sem_esperando_write_mem);
                break;
            }
            case READ_MEMORIA_RTA_OK: 
            {
                t_list* lista_paquete_memoria_leer_ok = recibir_paquete(socket_memoria_server);
                valor_read_mem = *(uint32_t*)list_get(lista_paquete_memoria_leer_ok,2);
                sem_post(&sem_esperando_read_mem);
                list_destroy_and_destroy_elements(lista_paquete_memoria_leer_ok,free);
                break;
            }
            case READ_MEMORIA_RTA_ERROR: 
            {
                t_list* lista_paquete_memoria_leer_error = recibir_paquete(socket_memoria_server);
                error_read_memoria = true;
                log_error(logger_cpu, "Error al leer en memoria");
                sem_post(&sem_esperando_read_mem);                
                break;
            }
            default:
            {
                log_error(logger_cpu, "Operacion invalida enviada desde Memoria:%d",cop);
                break;
            }
            break;
        }
    }
}