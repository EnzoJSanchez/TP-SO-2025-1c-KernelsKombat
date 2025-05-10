#include "../include/utils_memoria.h"

/*---------------------------- KERNEL-------------------------*/

//Memoria deserializa lo enviado de Kernel
t_m_crear_proceso* deserializar_iniciar_proceso(t_list* lista_paquete) {
  
    // Crear la estructura del proceso y asignar espacio
    t_m_crear_proceso* crear_proceso = malloc(sizeof(t_m_crear_proceso));

    // Deserializar el PID
    crear_proceso->pid = *((uint32_t*) list_get(lista_paquete, 0));
    log_trace(logger_memoria,"Pid recibido: %d \n", crear_proceso->pid);

    // Deserializar el tamaño del proceso
    crear_proceso->tamanio_proceso = *((uint32_t*) list_get(lista_paquete, 1));
    log_trace(logger_memoria,"Tamanio recibido: %d \n", crear_proceso->tamanio_proceso);


    return crear_proceso;
}

//Memoria envia proceso creado a Kernel
void enviar_respuesta_iniciar_proceso(t_m_crear_proceso* crear_proceso ,int socket_kernel, op_code cod_ope) {
    t_paquete* paquete_crear_proceso;
 
    paquete_crear_proceso = crear_paquete(cod_ope);
 
     agregar_a_paquete(paquete_crear_proceso, &crear_proceso->pid,  sizeof(uint32_t));
     
    enviar_paquete(paquete_crear_proceso, socket_kernel);   
    log_trace(logger_memoria,"Proceso enviado: %i\n", crear_proceso->pid); 
    eliminar_paquete(paquete_crear_proceso);
    log_trace(logger_memoria,"PAQUETE ELIMINADO\n"); 
}

t_m_crear_hilo* deserializar_iniciar_hilo(t_list*  lista_paquete ){

    //Creamos una variable de tipo struct que ira guardando todo del paquete y le asignamos tamaño
    t_m_crear_hilo* crear_hilo = malloc(sizeof(t_m_crear_hilo));
    
    crear_hilo->pid = *((uint32_t*)list_get(lista_paquete, 0));
    log_trace(logger_memoria,"Pid recibido: %d \n", crear_hilo->pid);

    crear_hilo->tid = *((uint32_t*)list_get(lista_paquete, 1));
    log_trace(logger_memoria,"Tid recibido: %d \n", crear_hilo->tid);

    log_trace(logger_memoria,"Nombre del archivo: %s \n", (char*) list_get(lista_paquete, 2));
    crear_hilo->archivo_pseudocodigo = (char*) list_get(lista_paquete, 2);
    
    return crear_hilo;
}

/*---------------------------- CPU-------------------------*/

//Memoria deserializa/serializa lo enviado por Cpu


void deserializar_contexto(t_m_contexto* contexto,t_list*  lista_paquete ){

    //t_m_contexto* contexto = malloc(sizeof(t_m_contexto));
    
    contexto->pid = *(uint32_t*)list_get(lista_paquete, 0);
    log_trace(logger_memoria,"Pid recibido: %d \n", contexto->pid);
    
    contexto->tid = *(uint32_t*)list_get(lista_paquete, 1);
    log_trace(logger_memoria,"Tid recibido: %d \n", contexto->tid);

    contexto->registros.PC = *(uint32_t*)list_get(lista_paquete, 2);
    log_trace(logger_memoria,"Registro PC recibido: %d \n", contexto->registros.PC);

    contexto->registros.AX = *(uint32_t*)list_get(lista_paquete, 3);
    log_trace(logger_memoria,"Registro AX recibido: %d \n", contexto->registros.AX);

    contexto->registros.BX = *(uint32_t*)list_get(lista_paquete, 4);
    log_trace(logger_memoria,"Registro BX recibido: %d \n", contexto->registros.BX);

    contexto->registros.CX = *(uint32_t*)list_get(lista_paquete, 5);
    log_trace(logger_memoria,"Registro CX recibido: %d \n", contexto->registros.CX);

    contexto->registros.DX = *(uint32_t*)list_get(lista_paquete, 6);
    log_trace(logger_memoria,"Registro DX recibido: %d \n", contexto->registros.DX);

    contexto->registros.EX = *(uint32_t*)list_get(lista_paquete, 7);
    log_trace(logger_memoria,"Registro EX recibido: %d \n", contexto->registros.EX);

    contexto->registros.FX = *(uint32_t*)list_get(lista_paquete, 8);
    log_trace(logger_memoria,"Registro FX recibido: %d \n", contexto->registros.FX);

    contexto->registros.GX = *(uint32_t*)list_get(lista_paquete, 9);
    log_trace(logger_memoria,"Registro GX recibido: %d \n", contexto->registros.GX);

    contexto->registros.HX = *(uint32_t*)list_get(lista_paquete, 10);
    log_trace(logger_memoria,"Registro HX recibido: %d \n", contexto->registros.HX);

    contexto->base = *(uint32_t*)list_get(lista_paquete, 11);
    log_trace(logger_memoria,"Registro base recibido: %d \n", contexto->base);

    contexto->limite = *(uint32_t*)list_get(lista_paquete, 12);
    log_trace(logger_memoria,"Registro limite recibido: %d \n", contexto->limite);

   // return contexto;
}


t_proceso_memoria* deserializar_solicitud_instruccion(t_list*  lista_paquete ){

    t_proceso_memoria* proxima_instruccion = malloc(sizeof(t_proceso_memoria));
    
    proxima_instruccion->pid = *((uint32_t*)list_get(lista_paquete, 0));
    log_trace(logger_memoria,"Pid recibido: %d \n", proxima_instruccion->pid);
    proxima_instruccion->program_counter = *((uint32_t*)list_get(lista_paquete, 2));
    log_trace(logger_memoria,"Program counter: %d \n", proxima_instruccion->program_counter);

    return proxima_instruccion;
}

void serializar_instruccion(t_paquete* paquete,t_instruccion* instruccion) {

	if(instruccion->parametro[0] == NULL)
		instruccion->tam_par_uno = 0;
	else
		instruccion->tam_par_uno = strlen(instruccion->parametro[0]) + 1; 

	if(instruccion->parametro[1] == NULL)
		instruccion->tam_par_dos = 0;
	else 
		instruccion->tam_par_dos = strlen(instruccion->parametro[1]) + 1; 

	paquete->buffer->size = (sizeof(uint32_t) * 5) + instruccion->tam_par_uno + instruccion->tam_par_dos;
		
	paquete->buffer->offset = 0;
	
	paquete->buffer->stream = malloc(paquete->buffer->size);

	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->pid, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->nro_instruccion, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->codigo_instruccion, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->tam_par_uno, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	if(instruccion->parametro[0] != NULL) {
		memcpy(paquete->buffer->stream + paquete->buffer->offset, instruccion->parametro[0],instruccion->tam_par_uno);
		paquete->buffer->offset += instruccion->tam_par_uno;
	}

	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->tam_par_dos, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	if(instruccion->parametro[1] != NULL) {
		memcpy(paquete->buffer->stream + paquete->buffer->offset, instruccion->parametro[1],instruccion->tam_par_dos);
		paquete->buffer->offset += instruccion->tam_par_dos;
	}
}

void enviar_instruccion(t_instruccion* instruccion,int socket_cpu) {
	t_paquete* paquete_instruccion;
 
    paquete_instruccion = crear_paquete(SOLICITUD_INSTRUCCION_RTA);

	serializar_instruccion(paquete_instruccion,instruccion);

	enviar_paquete(paquete_instruccion,socket_cpu);

	eliminar_paquete(paquete_instruccion);
}

/*
void enviar_instruccion(t_instruccion* proxima_instruccion ,int socket_cpu) {
    t_paquete* paquete_instruccion;
 
    paquete_instruccion = crear_paquete(SOLICITUD_INSTRUCCION_RTA);

    agregar_a_paquete(paquete_instruccion, proxima_instruccion,  strlen(proxima_instruccion));          
    
    enviar_paquete(paquete_instruccion, socket_cpu);   
    log_trace(logger_memoria,"Instruccion enviada %s\n", proxima_instruccion); 
    log_trace(logger_memoria,"LONGITUD DE LA INSTRUCCION: %d\n", strlen(proxima_instruccion));
    eliminar_paquete(paquete_instruccion);
}
*/

t_instruccion* deserializar_instruccion(t_buffer* buffer) {
	t_instruccion* instruccion = malloc(sizeof(t_instruccion));

	void* stream = buffer->stream;

    memcpy(&(instruccion->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

	memcpy(&(instruccion->nro_instruccion), stream, sizeof(uint32_t));
	stream += sizeof(uint32_t);

	memcpy(&(instruccion->codigo_instruccion), stream, sizeof(uint32_t));
	stream += sizeof(uint32_t);


	memcpy(&instruccion->tam_par_uno,stream, sizeof(uint32_t));

	if(instruccion->tam_par_uno == 0)
		return instruccion;
	else {
		stream += sizeof(uint32_t);

		instruccion->parametro[0] = malloc(instruccion->tam_par_uno);
		memcpy(instruccion->parametro[0],stream,instruccion->tam_par_uno);
		stream += instruccion->tam_par_uno;
	}

	memcpy(&instruccion->tam_par_dos,stream, sizeof(uint32_t));
	
	if(instruccion->tam_par_dos == 0)
		return instruccion;
	else {
		stream += sizeof(uint32_t);

		instruccion->parametro[1] = malloc(instruccion->tam_par_dos);
		memcpy(instruccion->parametro[1],stream,instruccion->tam_par_dos);
		stream += instruccion->tam_par_dos;
	}

	return instruccion;
}