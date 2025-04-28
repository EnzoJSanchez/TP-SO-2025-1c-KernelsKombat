#include "../include/protocolo.h"
#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_sistema.h"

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

			log_trace(logger_memoria, "Solicitud de instruccion recibida de la CPU", solicitud->pid, solicitud->tid, solicitud->program_counter);

			t_instruccion* instruccion = obtener_instruccion(solicitud->pid, solicitud->program_counter);
			if (!instruccion)
			{
				log_error(logger_memoria, "Error al obtener instruccion de la lista");
				free(solicitud);
				list_destroy(paquete);
				break;
			}
			enviar_respuesta_instruccion(instruccion, socket_cpu);
			free(instruccion);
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
		case SOLICITUD_ESPACIO_LIBRE:
		log_trace(logger_memoria, "Solicitud de espacio libre recibida de Kernel");
		uint32_t espacio_libre = 2048; //lo pongo de ejemplo, el checkpoint pide que sea un mock nomás.
		if (send(fd_kernel, &espacio_libre, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
		{
			log_error(logger_memoria, "Error al enviar espacio libre a Kernel");
			break;
			
		}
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