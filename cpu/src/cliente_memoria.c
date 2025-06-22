#include "../include/cliente_memoria.h"

void* atender_memoria(void *socket_mr) {
    int *socket_memoria_server = *(int *)socket_mr;

    if (!realizar_handshake_con_memoria(socket_memoria_server)) return NULL;

    log_trace(logger_cpu,"Conexion con memoria, socket: %d",socket_memoria_server);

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
                void* raw_ptr = list_get(lista_paquete_instruccion_rec, 0);
                if (raw_ptr == NULL) {
                log_trace(logger_cpu, "ERROR: Instrucción recibida es NULL");
                    return;
                }
                char* valor_inst = (char*)raw_ptr;
                log_trace(logger_cpu, "SIZE PAQUETE INSTRUCCIONES %d, char: %s", list_size(lista_paquete_instruccion_rec), valor_inst);
                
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

            case SOLICITUD_CONTENDIO_PAGINA_RTA_OK:
            {
                t_list* lista_paquete_contenido_pagina = recibir_paquete(socket_memoria_server);
                contenido_recibido = *(char*)list_get(lista_paquete_contenido_pagina, 0);
                sem_post(&sem_contenido_pag);
                list_destroy_and_destroy_elements(lista_paquete_contenido_pagina,free);
                break;
            }
            case SOLICITUD_CONTENDIO_PAGINA_RTA_ERROR:
            {
                t_list* lista_paquete_contenido_pagina_error = recibir_paquete(socket_memoria_server);
                error_contenido_pag_memoria = true;
                log_trace(logger_cpu, "Hubo un error al momento de solicitar el contenido de la página");
                sem_post(&sem_contenido_pag);
                list_destroy_and_destroy_elements(lista_paquete_contenido_pagina_error, free);
                break;
            }
            case SOLICITUD_ENTRADA_TP_RTA_OK:
            {
                t_list* lista_paquete_entrada_tp = recibir_paquete(socket_memoria_server);
                marco_pedido_a_mem = *(uint32_t*) list_get(lista_paquete_entrada_tp, 0);
                sem_post(&sem_entrada_tp);
                list_destroy_and_destroy_elements(lista_paquete_entrada_tp,free);
                break;
            }
            case SOLICITUD_ENTRADA_TP_RTA_ERROR:
            {
                t_list* lista_paquete_entrada_tp_error = recibir_paquete(socket_memoria_server);
                error_entrada_tp_memoria = true;
                log_trace(logger_cpu, "Hubo un error al momento de solicitar la entrada de la tabla de páginas");
                sem_post(&sem_entrada_tp);
                list_destroy_and_destroy_elements(lista_paquete_entrada_tp_error, free);
                break;
            }
            case VOLCAR_PAGINA_A_MEMORIA_RTA_OK:
            {
                t_list* lista_paquete_volcar_pagina = recibir_paquete(socket_memoria_server);
                sem_post(&sem_volcar_pagina);
                list_destroy_and_destroy_elements(lista_paquete_volcar_pagina,free);
                break;
            }
            case VOLCAR_PAGINA_A_MEMORIA_RTA_ERROR:
            {
                t_list* lista_paquete_volcar_pagina_error = recibir_paquete(socket_memoria_server);
                log_trace(logger_cpu, "Hubo un error al momento de volcar página a memoria");
                error_volcar_pag_a_memoria = true;
                sem_post(&sem_volcar_pagina);
                list_destroy_and_destroy_elements(lista_paquete_volcar_pagina_error, free);
                break;
            }
            case ESCRIBIR_EN_MEMORIA_RTA_OK:{
                t_list* lista_paquete_escribir_en_memoria = recibir_paquete(socket_memoria_server);
                sem_post(&sem_escribir_en_memoria);
                list_destroy_and_destroy_elements(lista_paquete_escribir_en_memoria,free);
                break;
            }
            case ESCRIBIR_EN_MEMORIA_RTA_ERROR:{
                t_list* lista_paquete_escribir_en_memoria_error = recibir_paquete(socket_memoria_server);
                error_escribir_en_memoria = true;
                sem_post(&sem_escribir_en_memoria);
                log_trace(logger_cpu, "Hubo un error al momento de escribir en memoria");
                list_destroy_and_destroy_elements(lista_paquete_escribir_en_memoria_error, free);
                break;
            }
            case LEER_EN_MEMORIA_RTA_OK:{
                t_list* lista_paquete_leer_en_memoria = recibir_paquete(socket_memoria_server);
                valor_leido_en_memoria = (char*) list_get(lista_paquete_leer_en_memoria,0);
                sem_post(&sem_leer_en_memoria);
                list_destroy_and_destroy_elements(lista_paquete_leer_en_memoria,free);
                break;
            }
            case LEER_EN_MEMORIA_RTA_ERROR:{
                t_list* lista_paquete_leer_en_memoria_error = recibir_paquete(socket_memoria_server);
                error_leer_en_memoria = true;
                sem_post(&sem_leer_en_memoria);
                log_trace(logger_cpu, "Hubo un error al momento de leer en memoria");
                list_destroy_and_destroy_elements(lista_paquete_leer_en_memoria_error, free);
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