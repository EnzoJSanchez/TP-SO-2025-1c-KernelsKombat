#include "../include/protocolo.h"
#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_sistema.h"
#include "../include/memoria_usuario.h"
#include "../include/swap.h"
#include "../include/memory_dump.h"

void memoria_atender_cpu(void *socket)
{
	int fd_cpu = *((int *)socket);

	free(socket);
	op_code response;
	log_trace(logger_memoria, "Handshake realizado con cliente cpu(%d)", fd_cpu);
	response = HANDSHAKE_OK;

	if (send(fd_cpu, &response, sizeof(uint32_t), 0) != sizeof(uint32_t))
	{
		log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");
		return;
	}

	t_paquete *paquete_handshake_cpu = crear_paquete(HANDSHAKE);
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->TAM_PAGINA, sizeof(uint32_t));
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->ENTRADAS_POR_TABLA, sizeof(uint32_t));
	agregar_a_paquete(paquete_handshake_cpu, &cfg_memoria->CANTIDAD_NIVELES, sizeof(uint32_t));
	enviar_paquete(paquete_handshake_cpu, fd_cpu);
	eliminar_paquete(paquete_handshake_cpu);

	while (1)
	{
		// Se queda esperando a que Cpu le envie algo y extrae el cod de operacion
		int cod_op = recibir_operacion(fd_cpu);

		t_list *paquete = recibir_paquete(fd_cpu);

		if (!paquete)
		{
			log_error(logger_memoria, "Error al recibir paquete de CPU");
			break;
		}

		switch (cod_op)
		{
		case SOLICITUD_INSTRUCCION:
			t_proceso_memoria *solicitud = deserializar_solicitud_instruccion(paquete);

			if (!solicitud)
			{
				log_error(logger_memoria, "Error al deserializar solicitud de instruccion");
				list_destroy_and_destroy_elements(paquete, free);
				break;
			}

			// Aplico retardo en cada instrucción
			delay_mem();

			//log_trace(logger_memoria, "Solicitud de instruccion con PID %d y PC %d", solicitud->pid, solicitud->program_counter);

			t_instruccion *instruccion = obtener_instruccion(solicitud->pid, solicitud->program_counter);

			if (!instruccion)
			{
				log_error(logger_memoria, "Error al obtener instruccion de la lista");
				free(solicitud);
				list_destroy_and_destroy_elements(paquete, free);
				break;
			}

			enviar_instruccion(instruccion, fd_cpu);
			actualizar_metricas_proceso(solicitud->pid, 1);
			free(solicitud);
			break;
		case SOLICITUD_ENTRADA_TP:
		{
			uint32_t pid, entrada_nivel, nivel_actual;
			pid = *((uint32_t *)list_get(paquete, 0));
			entrada_nivel = *((uint32_t *)list_get(paquete, 1));
			nivel_actual = *((uint32_t *)list_get(paquete, 2));

			//list_destroy_and_destroy_elements(paquete, free);

			uint32_t resultado = responder_entrada_tp(pid, entrada_nivel, nivel_actual);
			if (resultado == UINT32_MAX)
			{
				t_paquete *err = crear_paquete(SOLICITUD_ENTRADA_TP_RTA_ERROR);
				enviar_paquete(err, fd_cpu);
				eliminar_paquete(err);

				log_error(logger_memoria, "TABLA PAGINAS INVÁLIDA/VACÍA: PID=%u nivel=%u entrada=%u", pid, entrada_nivel, nivel_actual);
			}
			else
			{
				t_paquete *ok = crear_paquete(SOLICITUD_ENTRADA_TP_RTA_OK);
				agregar_a_paquete(ok, &resultado, sizeof(uint32_t));
				enviar_paquete(ok, fd_cpu);
				eliminar_paquete(ok);

				if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES)
				{
					//log_info(logger_memoria, "TP OK: PID=%u • pág=%u → marco=%u", pid, entrada_nivel, resultado);
					actualizar_metricas_proceso(pid, 0);
				}
			}
			break;
		}
		case LEER_EN_MEMORIA:
			char *contenido_leido;

			t_mem_lectura *t_mem_lectura = deserializar_lectura_memoria(paquete);

			contenido_leido = leer_contenido_memoria(t_mem_lectura->dir_fisica, t_mem_lectura->tamanio);
			if (!contenido_leido)
				enviar_respuesta_memoria(fd_cpu, contenido_leido, LEER_EN_MEMORIA_RTA_ERROR);
			else
			{
				log_info(logger_memoria,"## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u",t_mem_lectura->pid,t_mem_lectura->dir_fisica,t_mem_lectura->tamanio);
				actualizar_metricas_proceso(t_mem_lectura->pid, 4);
				enviar_respuesta_memoria(fd_cpu, contenido_leido, LEER_EN_MEMORIA_RTA_OK);
			}
			free(t_mem_lectura);
			//free(contenido_leido);
			break;
		case ESCRIBIR_EN_MEMORIA:
			t_mem_escritura *contenido = deserializar_escritura_memoria(paquete);
			contenido->contenido[contenido->tamanio] = '\0';

			bool respuesta = escribir_contenido_memoria(contenido);

			log_info(logger_memoria,"## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u - Contenido leido: %s",contenido->pid,contenido->dir_fisica,contenido->tamanio,contenido);

			if (!respuesta)
				enviar_respuesta_escribir_memoria(fd_cpu, ESCRIBIR_EN_MEMORIA_RTA_ERROR);
			else
			{
				actualizar_metricas_proceso(contenido->pid, 5);
				enviar_respuesta_escribir_memoria(fd_cpu, ESCRIBIR_EN_MEMORIA_RTA_OK);
			}

			log_info(logger_memoria,"## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u",contenido->pid,contenido->dir_fisica,contenido->tamanio);

			free(contenido);
			break;
		case -1:
			log_error(logger_memoria, "CPU se desconecto. Terminando servidor.\n");
			list_destroy_and_destroy_elements(paquete, free);
			return;
			break;

		default:
			// log_trace(logger_memoria, "Operacion desconocida: %d", cod_op); //TODO: Arreglar
			break;
		}
		list_destroy_and_destroy_elements(paquete, free);
	}
}

void memoria_atender_kernel(void *socket)
{
	int fd_kernel = *((int *)socket);
	free(socket);

	op_code response;
	//log_trace(logger_memoria, "Handshake realizado con cliente(%d)", fd_kernel);
	response = HANDSHAKE_OK;

	if (send(fd_kernel, &response, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
	{
		log_error(logger_memoria, "Error al enviar respuesta de handshake a cliente");
		return;
	}

	// while (1) {
	//  Se queda esperando a que Kernel le envie algo y extrae el cod de operacion
	int cod_op = recibir_operacion(fd_kernel);

	switch (cod_op)
	{
	case INICIAR_PROCESO:
		log_info(logger_memoria, "Llego un proceso nuevo");
		t_list *valores_pcb = recibir_paquete(fd_kernel);

		if (valores_pcb == NULL)
		{
			log_error(logger_memoria, "Error al recibir paquete");
			break;
		}

		t_m_crear_proceso *iniciar_proceso = deserializar_iniciar_proceso(valores_pcb);

		if (!hay_espacio_disponible(iniciar_proceso))
		{
			log_error(logger_memoria, "No hay espacio suficiente");
			enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel, INICIAR_PROCESO_RTA_ERROR);
		}
		else
		{
			log_info(logger_memoria, "Hay espacio disponible. Inicializando proceso...");
			bool inicio_exitoso = inicializar_proceso(iniciar_proceso);

			if (!inicio_exitoso)
				enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel, INICIAR_PROCESO_RTA_ERROR);
			else
			{
				log_trace(logger_memoria, "PID: %d - Proceso creado - Tamanio: %d", iniciar_proceso->pid, iniciar_proceso->tamanio_proceso);
				enviar_respuesta_iniciar_proceso(iniciar_proceso, fd_kernel, INICIAR_PROCESO_RTA_OK);
			}
		}
		free(iniciar_proceso->archivo_pseudocodigo);
		free(iniciar_proceso);
		list_destroy_and_destroy_elements(valores_pcb, free); //TODO: Rompe esto
		break;
	case FINALIZAR_PROCESO:
		log_trace(logger_memoria, "Se recibió solicitud para finalizar proceso \n");
		t_list *valores_fin_proceso = recibir_paquete(fd_kernel);

		if (valores_fin_proceso == NULL)
		{
			log_error(logger_memoria, "Error al recibir paquete");
			break;
		}
		uint32_t pid_finalizar = deserializar_finalizar_proceso(valores_fin_proceso);

		finalizar_proceso(pid_finalizar);

		informar_metricas_proceso(pid_finalizar);

		enviar_respuesta_finalizar_proceso(pid_finalizar, fd_kernel, FINALIZAR_PROCESO_RTA_OK);

		list_destroy_and_destroy_elements(valores_fin_proceso, free);
		break;

	case SOLICITUD_ESPACIO_LIBRE:
		log_trace(logger_memoria, "Solicitud de espacio libre recibida de Kernel");
		uint32_t espacio_libre = marcos_disponibles() * cfg_memoria->TAM_PAGINA;
		if (send(fd_kernel, &espacio_libre, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
		{
			log_error(logger_memoria, "Error al enviar espacio libre a Kernel");
		}
		break;
	case SUSPENDER_PROCESO:
	{
		t_list *paquete_suspender_proceso = recibir_paquete(fd_kernel);

		uint32_t pid_suspender_proceso = *(uint32_t *)list_get(paquete_suspender_proceso, 0);

		log_info(logger_memoria, "Solicitud de suspensión para PID %d", pid_suspender_proceso);

		suspender_proceso(pid_suspender_proceso);
		actualizar_metricas_proceso(pid_suspender_proceso, 2);

		t_paquete *paquete_confirmacion_suspender_proceso = crear_paquete(SUSPENSION_OK);
		agregar_a_paquete(paquete_confirmacion_suspender_proceso, &pid_suspender_proceso, sizeof(uint32_t));
		enviar_paquete(paquete_confirmacion_suspender_proceso, fd_kernel);
		eliminar_paquete(paquete_confirmacion_suspender_proceso);
		list_destroy_and_destroy_elements(paquete_suspender_proceso, free);

		break;
	}

	case DESUSPENDER_PROCESO:
	{

		t_list *valores_susp = recibir_paquete(fd_kernel);
		if (valores_susp == NULL)
		{
			log_error(logger_memoria, "Error al recibir paquete");
			break;
		}

		uint32_t pid = *(uint32_t *)list_get(valores_susp, 0);
		log_info(logger_memoria, "Solicitud de desuspensión para PID %d", pid);

		desuspender_proceso(pid);

		t_paquete *paquete_confirmacion_desuspender_proceso = crear_paquete(SUSPENSION_OK);
		agregar_a_paquete(paquete_confirmacion_desuspender_proceso, &pid, sizeof(uint32_t));
		enviar_paquete(paquete_confirmacion_desuspender_proceso, fd_kernel);
		eliminar_paquete(paquete_confirmacion_desuspender_proceso);
		
		list_destroy_and_destroy_elements(valores_susp, free);
		actualizar_metricas_proceso(pid, 3);
		break;
	}
	case FINALIZAR_CONEXION:
		log_trace(logger_memoria, "Se desconecto el cliente <Kernel> correctamente. \n");
		pthread_exit(NULL);
		break;
	case PEDIDO_MEMORY_DUMP:
	{
		log_trace(logger_memoria, "Recibido: PEDIDO_MEMORY_DUMP \n");

		t_list *valores_ped_dump = recibir_paquete(fd_kernel);
		if (valores_ped_dump == NULL)
		{
			log_error(logger_memoria, "Error al recibir paquete");
			break;
		}

		uint32_t pid = *(uint32_t *)list_get(valores_ped_dump, 0);
		list_destroy_and_destroy_elements(valores_ped_dump, free);

		bool exito_dump = realizar_memory_dump(pid);

		t_paquete *paquete_confirmacion_memory_dump;
		int respuesta;
		if (exito_dump)
		{
			respuesta = PEDIDO_MEMORY_DUMP_RTA_OK;
		}
		else
		{
			respuesta = PEDIDO_MEMORY_DUMP_RTA_ERROR;
		}

		paquete_confirmacion_memory_dump = crear_paquete(respuesta);
		agregar_a_paquete(paquete_confirmacion_memory_dump, &respuesta, sizeof(int));
		enviar_paquete(paquete_confirmacion_memory_dump, fd_kernel);
		eliminar_paquete(paquete_confirmacion_memory_dump);

		if (exito_dump)
			log_trace(logger_memoria, "Memory dump realizado con éxito para PID %d", pid);
		else
			log_error(logger_memoria, "Falló el memory dump para PID %d", pid);
		break;
	}

	case -1:
		log_error(logger_memoria, "Kernel se desconecto. Terminando servidor.\n");
		pthread_exit(NULL);
		break;

	default:
		// log_trace(logger_memoria, "Operacion desconocida: %d", cod_op); //TODO: Arreglar
		break;
	}
	log_trace(logger_memoria, "Se desconecto el cliente <Kernel> correctamente. \n");
	//}
}