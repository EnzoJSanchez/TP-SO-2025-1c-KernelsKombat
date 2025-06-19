#include "../include/protocolo.h"
#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_sistema.h"

void memoria_atender_cpu(void* socket)
{
	int socket_cpu = *((int *)socket);
	log_trace(logger_memoria, "EMPIEZO A ATENDER CPU(%d)", socket_cpu);

	while (1)
	{

		// Se queda esperando a que Cpu le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(socket_cpu);
		op_code response;

		switch (cod_op)
		{
		
		case SOLICITUD_CONTEXTO:
			log_trace(logger_memoria, "Recibí SOLICITUD_CONTEXTO \n");
			t_list* valores_sol_contexto = recibir_paquete(socket_cpu);
			uint32_t pid = *(uint32_t*)list_get(valores_sol_contexto, 0);
			/* t_m_contexto* contexto_encontrado = buscar_contexto_en_lista(pid,tid); //TODO:borrar tid
			if(contexto_encontrado == NULL){
				log_error(logger_memoria, "NO SE ENCONTRO EL CONTEXTO\n");
			}
			contexto_encontrado->pid = pid;
			log_trace(logger_memoria,"contexto encontrado: registros");
			log_trace(logger_memoria,"PC=%d",contexto_encontrado->registros.PC);
			//log_trace(logger_memoria,"Base=%d",contexto_encontrado->base);
			//log_trace(logger_memoria,"Limite=%d",contexto_encontrado->limite);
			enviar_respuesta_contexto(contexto_encontrado,socket_cpu);
			free(contexto_encontrado);
			list_destroy_and_destroy_elements(valores_sol_contexto, free);
			//TODO: revisar 
			*/ 
			break;
		case HANDSHAKE:
			log_trace(logger_memoria, "Handshake realizado con cliente cpu(%d)", socket_cpu);
			response = HANDSHAKE_OK;
			if (send(socket_cpu, &response, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
			{
				log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");

				break;
			}
			break;
		case SOLICITUD_INSTRUCCION:
			t_list* paquete  = recibir_paquete(socket_cpu);
			if (!paquete)
			{
				log_error(logger_memoria, "Error al recibir paquete de CPU");
				break;
			}

			t_proceso_memoria *solicitud = deserializar_solicitud_instruccion(paquete);
			if (!solicitud)
			{
				log_error(logger_memoria, "Error al deserializar solicitud de instruccion");
				list_destroy(paquete);
				break;
			}

			log_trace(logger_memoria, "Solicitud de instruccion recibida de la CPU", solicitud->pid, solicitud->program_counter);

			t_instruccion* instruccion = obtener_instruccion(solicitud->pid, solicitud->program_counter);
			if (!instruccion)
			{
				log_error(logger_memoria, "Error al obtener instruccion de la lista");
				free(solicitud);
				list_destroy(paquete);
				break;
			}
			enviar_instruccion(instruccion, socket_cpu);
			free(instruccion);
			break;

		case -1:
			log_error(logger_memoria, "CPU se desconecto. Terminando servidor.\n");
			return NULL;
			break;

		default:
			//log_trace(logger_memoria, "Operacion desconocida: %d", cod_op); //TODO: Arreglar
			break;
		}
	}
}

void memoria_atender_kernel(void *socket) {

	int fd_kernel = *((int *)socket);
	free(socket);

	//while (1) {
		// Se queda esperando a que Kernel le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(fd_kernel);
		op_code response;

		switch (cod_op) {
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

				if(false) { //TODO: existe_proceso_en_memoria(iniciar_proceso->pid)
					log_trace(logger_memoria,"ENTRA EXISTE\n"); 
					//Enviar rta ERROR:Ya existe
					enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,INICIAR_PROCESO_RTA_ERROR_YA_EXISTE);
				} else {
					log_trace(logger_memoria,"ENTRA EXISTE FALSE\n"); 
					
					int rta_crear_proceso = INICIAR_PROCESO_RTA_OK; //TODO: Validar respuesta
					log_trace(logger_memoria,"SALE CREAR PROCESO\n"); 
					
					if(rta_crear_proceso == INICIAR_PROCESO_RTA_OK){
					
						enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,INICIAR_PROCESO_RTA_OK);
						log_info(logger_memoria, "## Proceso Creado- PID: %d Tamaño: %d\n",iniciar_proceso->pid,iniciar_proceso->tamanio_proceso);
						log_trace(logger_memoria, "enviada respuesta OK hay espacio \n");
					}

					else {
						
						enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel,rta_crear_proceso);
						log_trace(logger_memoria, "enviada respuesta no hay espacio \n");
					}
				}
				
				log_trace(logger_memoria, "enviada respuesta de INICIAR_PROCESO_RTA \n");
				free(iniciar_proceso);
				list_destroy_and_destroy_elements(valores_ini_proceso, free);
				break;
			case FINALIZAR_PROCESO:
				log_trace(logger_memoria, "Recibí FINALIZAR_PROCESO \n");
				t_list* valores_fin_proceso = recibir_paquete(fd_kernel);

				if (valores_fin_proceso == NULL) {
					log_error(logger_memoria, "Error al recibir paquete");
					break;
					}
				uint32_t pid_proceso_a_finalizar = deserializar_finalizar_proceso(valores_fin_proceso);
						
				enviar_respuesta_finalizar_proceso(pid_proceso_a_finalizar, fd_kernel,FINALIZAR_PROCESO_RTA_OK);

				log_trace(logger_memoria, "enviada respuesta de FINALIZAR_PROCESO_RTA \n");
				list_destroy_and_destroy_elements(valores_fin_proceso, free);
			    break;

			case SOLICITUD_ESPACIO_LIBRE:
				log_trace(logger_memoria, "Solicitud de espacio libre recibida de Kernel");
				uint32_t espacio_libre = 2048; //lo pongo de ejemplo, el checkpoint pide que sea un mock nomás.
				if (send(fd_kernel, &espacio_libre, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
					log_error(logger_memoria, "Error al enviar espacio libre a Kernel");
					
				}

				break;
			case FINALIZAR_CONEXION:
				//log_trace(logger_memoria, "Kernel se desconecto. Terminando servidor.\n");
				//return NULL;
				break;

			case -1:
				log_error(logger_memoria, "Kernel se desconecto. Terminando servidor.\n");
				return NULL;
				break;

			default:
				//log_trace(logger_memoria, "Operacion desconocida: %d", cod_op); //TODO: Arreglar
				break;
		}
	//}
}