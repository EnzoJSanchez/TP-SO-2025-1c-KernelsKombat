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