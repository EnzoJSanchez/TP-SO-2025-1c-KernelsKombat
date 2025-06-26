#include "../include/protocolo.h"
#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_sistema.h"

void memoria_atender_cpu(void *socket)
{
	int fd_cpu = *((int *)socket);

	free(socket);
	log_trace(logger_memoria, "Memoria esta entrando a %s", __func__);
	op_code response;
	log_trace(logger_memoria, "Handshake realizado con cliente cpu(%d)", fd_cpu);
	response = HANDSHAKE_OK;
	if (send(fd_cpu, &response, sizeof(uint32_t), 0) != sizeof(uint32_t))
	{
		log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");

		return;
	}

	t_paquete* paquete_handshake_cpu = crear_paquete(HANDSHAKE);
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->TAM_PAGINA, sizeof(uint32_t));
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->ENTRADAS_POR_TABLA, sizeof(uint32_t));
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->CANTIDAD_NIVELES, sizeof(uint32_t));
	enviar_paquete(paquete_handshake_cpu, fd_cpu);
	eliminar_paquete(paquete_handshake_cpu);
	while (1)
	{

		// Se queda esperando a que Cpu le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(fd_cpu);
		

		switch (cod_op)
		{

		case SOLICITUD_CONTEXTO:
			log_trace(logger_memoria, "Recibí SOLICITUD_CONTEXTO \n");
			t_list *valores_sol_contexto = recibir_paquete(fd_cpu);
			uint32_t pid = *(uint32_t *)list_get(valores_sol_contexto, 0);
			/* t_m_contexto* contexto_encontrado = buscar_contexto_en_lista(pid,tid); //TODO:borrar tid
			if(contexto_encontrado == NULL){
				log_error(logger_memoria, "NO SE ENCONTRO EL CONTEXTO\n");
			}
			contexto_encontrado->pid = pid;
			log_trace(logger_memoria,"contexto encontrado: registros");
			log_trace(logger_memoria,"PC=%d",contexto_encontrado->registros.PC);
			//log_trace(logger_memoria,"Base=%d",contexto_encontrado->base);
			//log_trace(logger_memoria,"Limite=%d",contexto_encontrado->limite);
			enviar_respuesta_contexto(contexto_encontrado,fd_cpu);
			free(contexto_encontrado);
			list_destroy_and_destroy_elements(valores_sol_contexto, free);
			//TODO: revisar
			*/
			break;
		case SOLICITUD_INSTRUCCION:
			t_list *paquete = recibir_paquete(fd_cpu);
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

			t_instruccion *instruccion = obtener_instruccion(solicitud->pid, solicitud->program_counter);
			if (!instruccion)
			{
				log_error(logger_memoria, "Error al obtener instruccion de la lista");
				free(solicitud);
				list_destroy(paquete);
				break;
			}
			enviar_instruccion(instruccion, fd_cpu);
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
	//free(socket);

	op_code response;
	log_trace(logger_memoria, "Handshake realizado con cliente(%d)", fd_kernel);
	response = HANDSHAKE_OK;
	if (send(fd_kernel, &response, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
	{
		log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");

		return;
	}
	//while (1) {
		// Se queda esperando a que Kernel le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(fd_kernel);

		switch (cod_op) {
			case INICIAR_PROCESO:
				log_info(logger_memoria, "Llego un proceso nuevo");
				t_list* valores_pcb = recibir_paquete(fd_kernel);

				if (valores_pcb == NULL) {
					log_error(logger_memoria, "Error al recibir paquete");
					break;
				}

				t_m_crear_proceso* iniciar_proceso = deserializar_iniciar_proceso(valores_pcb);
				
				if(!hay_espacio_disponible(iniciar_proceso)) {
					log_error(logger_memoria, "No hay espacio suficiente");
					enviar_respuesta_iniciar_proceso(iniciar_proceso,fd_kernel,INICIAR_PROCESO_RTA_ERROR);

				} else {
					log_info(logger_memoria, "Hay espacio disponible. Inicializando proceso...");
					bool inicio_exitoso = inicializar_proceso(iniciar_proceso,fd_kernel);
					
					if(!inicio_exitoso)
						enviar_respuesta_iniciar_proceso(iniciar_proceso,fd_kernel,INICIAR_PROCESO_RTA_ERROR);
					else {
						log_trace(logger_memoria, "PID: %d - Proceso creado - Tamanio: %d",iniciar_proceso->pid,iniciar_proceso->tamanio_proceso);
						enviar_respuesta_iniciar_proceso(iniciar_proceso,fd_kernel,INICIAR_PROCESO_RTA_OK);
					}
				}
				
				free(iniciar_proceso);
				//list_destroy_and_destroy_elements(valores_pcb, free); //TODO: Rompe esto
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
				log_trace(logger_memoria, "Se desconecto el cliente <Kernel> correctamente. \n");
				pthread_exit(NULL);
				break;
			case -1:
				log_error(logger_memoria, "Kernel se desconecto. Terminando servidor.\n");
				pthread_exit(NULL);
				break;

			default:
				//log_trace(logger_memoria, "Operacion desconocida: %d", cod_op); //TODO: Arreglar
				break;
		}

		log_trace(logger_memoria, "Se desconecto el cliente <Kernel> correctamente. \n");
	//}
}