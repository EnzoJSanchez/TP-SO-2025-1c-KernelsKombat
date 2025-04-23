#include "../include/protocolo.h"

void memoria_atender_cpu()
{

	log_trace(logger_memoria, "EMPIEZO A ATENDER CPU(%d)", socket_cpu);

	while (1)
	{

		// Se queda esperando a que Cpu le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(socket_cpu);
		op_code response;

		switch (cod_op)
		{
		case HANDSHAKE:
			log_trace(logger_memoria, "Handshake realizado con cliente cpu(%d)", socket_cpu);
			response = HANDSHAKE_OK;
			if (send(socket_cpu, &response, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
			{
				log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");

				break;
			}
			break;

		case -1:
			log_error(logger_memoria, "CPU se desconecto. Terminando servidor.\n");
			return NULL;
			break;

		default:
			log_trace(logger_memoria, "Operacion desconocida: %d", cod_op);
			break;
		}
	}
}

void memoria_atender_kernel(void *socket)
{

	int fd_kernel = *((int *)socket);
	free(socket);
	while (1)
	{
		// Se queda esperando a que KErnel le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(fd_kernel);
		op_code response;

		switch (cod_op)
		{
			case HANDSHAKE:
				log_trace(logger_memoria, "Handshake realizado con cliente(%d)", fd_kernel);
				response = HANDSHAKE_OK;
				if (send(fd_kernel, &response, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
				{
					log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");

					break;
				}
				break;
			case INICIAR_PROCESO:
				log_trace(logger_memoria, "Recibí INICIAR_PROCESO \n");
				t_list* valores_ini_proceso = recibir_paquete(fd_kernel);

				if (valores_ini_proceso == NULL) {
					log_error(logger_memoria, "Error al recibir paquete");
					break;
				}

				t_m_crear_proceso* iniciar_proceso = deserializar_iniciar_proceso(valores_ini_proceso);
				if (!iniciar_proceso) {
					log_error(logger_memoria, "Error al deserializar iniciar_proceso");
					break;
				}
				log_trace(logger_memoria,"SALIO DE DESEREALIZACION:%d\n",iniciar_proceso->pid);
				if(false){ //TODO: existe_proceso_en_memoria(iniciar_proceso->pid)
					log_trace(logger_memoria,"ENTRA EXISTE\n"); 
					//Enviar rta ERROR:Ya existe
					enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,INICIAR_PROCESO_RTA_ERROR_YA_EXISTE);
				}
				else{
					log_trace(logger_memoria,"ENTRA EXISTE FALSE\n"); 
					
					int rta_crear_proceso = crear_proceso(iniciar_proceso->pid,iniciar_proceso->tamanio_proceso);
					log_trace(logger_memoria,"SALE CREAR PROCESO\n"); 
					
					if(rta_crear_proceso == INICIAR_PROCESO_RTA_OK){
					
						enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,INICIAR_PROCESO_RTA_OK);
						log_info(logger_memoria, "## Proceso Creado- PID: %d Tamaño: %d\n",iniciar_proceso->pid,iniciar_proceso->tamanio_proceso);
						log_trace(logger_memoria, "enviada respuesta OK hay espacio \n");
					}

					else{
						
						enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,rta_crear_proceso);
							log_trace(logger_memoria, "enviada respuesta no hay espacio \n");
					}
				}
				
				
				log_trace(logger_memoria, "enviada respuesta de INICIAR_PROCESO_RTA \n");
				free(iniciar_proceso);
				list_destroy_and_destroy_elements(valores_ini_proceso, free);
				break;
			case -1:

				log_error(logger_memoria, "Kernel se desconecto. Terminando servidor.\n");
				return NULL;
				break;

			default:
				log_trace(logger_memoria, "Operacion desconocida: %d", cod_op);

				break;
		}
	}
}