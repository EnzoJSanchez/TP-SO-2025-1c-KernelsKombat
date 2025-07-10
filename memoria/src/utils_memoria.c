#include "../include/utils_memoria.h"

/*---------------------------- KERNEL-------------------------*/

//Memoria deserializa lo enviado de Kernel
t_m_crear_proceso* deserializar_iniciar_proceso(t_list* lista_paquete) {
    t_m_crear_proceso* crear_proceso = malloc(sizeof(t_m_crear_proceso));

    crear_proceso->pid = *((uint32_t*) list_get(lista_paquete, 0));
    crear_proceso->tamanio_proceso = *((uint32_t*) list_get(lista_paquete, 1));
 	crear_proceso->archivo_pseudocodigo = strdup((char*) list_get(lista_paquete, 2));

    return crear_proceso;
}

//Memoria envia proceso creado a Kernel
void enviar_respuesta_iniciar_proceso(t_m_crear_proceso* crear_proceso ,int socket_kernel, op_code cod_ope) {
    t_paquete* paquete_crear_proceso;
 
    paquete_crear_proceso = crear_paquete(cod_ope);
 
    agregar_a_paquete(paquete_crear_proceso, &crear_proceso->pid,  sizeof(uint32_t));
     
    enviar_paquete(paquete_crear_proceso, socket_kernel);

    eliminar_paquete(paquete_crear_proceso);

	log_info(logger_memoria,"Se notifico a Kernel correctamente.");
}

/*---------------------------- CPU-------------------------*/

t_mem_lectura* deserializar_lectura_memoria(t_paquete* lista_paquete) {

	t_mem_lectura* t_lectura = malloc(sizeof(t_mem_lectura));

    uint32_t pid = *((uint32_t*) list_get(lista_paquete, 0));
	uint32_t direccion_leida = *((uint32_t*) list_get(lista_paquete, 1));
    uint32_t tamanio_leido = *((uint32_t*) list_get(lista_paquete, 2));

	t_lectura->pid = pid;
	t_lectura->dir_fisica = direccion_leida;
	t_lectura->tamanio = tamanio_leido;

	return t_lectura;
}

t_mem_escritura* deserializar_escritura_memoria(t_paquete* lista_paquete) {
    t_mem_escritura* t_escritura = malloc(sizeof(t_mem_escritura));

	t_escritura->pid = *((uint32_t*) list_get(lista_paquete, 0));
	t_escritura->dir_fisica = *((uint32_t*) list_get(lista_paquete, 1));
	t_escritura->tamanio = *((uint32_t*) list_get(lista_paquete, 2));
	t_escritura->contenido = (char*) list_get(lista_paquete, 3);
	return t_escritura;
}


void enviar_respuesta_escribir_memoria(int socket_cpu,op_code op_code) {
    t_paquete* paquete;
 
    paquete = crear_paquete(op_code);
	agregar_a_paquete(paquete, &op_code, sizeof(op_code));
    
    enviar_paquete(paquete,socket_cpu);   
    log_trace(logger_memoria,"Respuesta de escritura en memoria enviada a CPU correctamente. \n"); 
    eliminar_paquete(paquete);

	return;
}

void enviar_respuesta_memoria(int fd_cpu,char* contenido_leido,op_code op_code) {
	t_paquete* paquete;
 
    paquete = crear_paquete(op_code);

	if(op_code == LEER_EN_MEMORIA_RTA_OK){
		uint32_t tam_leido = strlen(contenido_leido);
		log_trace(logger_memoria, "tamanio enviado: %d", tam_leido);
		agregar_a_paquete(paquete,&tam_leido, sizeof(uint32_t));
		agregar_a_paquete(paquete,contenido_leido, tam_leido);
	}
     
    enviar_paquete(paquete,fd_cpu);

    eliminar_paquete(paquete);
	free(contenido_leido);

	log_info(logger_memoria,"Contenido enviado a CPU correctamente");

	return;
}

uint32_t deserializar_finalizar_proceso(t_list*  lista_paquete){

    uint32_t proceso_a_finalizar;
    
    proceso_a_finalizar = *(uint32_t*)list_get(lista_paquete, 0);

    return proceso_a_finalizar;
}

void enviar_respuesta_finalizar_proceso(uint32_t pid_proceso_a_finalizar ,int socket_kernel, op_code cod_ope) {
    t_paquete* paquete_finalizar_proceso;
 
    paquete_finalizar_proceso = crear_paquete(cod_ope);

	agregar_a_paquete(paquete_finalizar_proceso,&pid_proceso_a_finalizar, sizeof(uint32_t));
    
    enviar_paquete(paquete_finalizar_proceso, socket_kernel);   
    
    eliminar_paquete(paquete_finalizar_proceso); 
}

t_proceso_memoria* deserializar_solicitud_instruccion(t_list*  lista_paquete ){

    t_proceso_memoria* proxima_instruccion = malloc(sizeof(t_proceso_memoria));
    
    proxima_instruccion->pid = *((uint32_t*)list_get(lista_paquete, 0));
    log_trace(logger_memoria,"Pid recibido: %d \n", proxima_instruccion->pid);
    proxima_instruccion->program_counter = *((uint32_t*)list_get(lista_paquete, 1));
    log_trace(logger_memoria,"Program counter: %d \n", proxima_instruccion->program_counter);

    return proxima_instruccion;
}

void serializar_instruccion(t_paquete* paquete,t_instruccion* instruccion) {

	log_trace(logger_memoria, "param[0] addr: %p", instruccion->parametro[0]);
	if(instruccion->parametro[0] == NULL)
		instruccion->tam_par_uno = 0;
	else
		instruccion->tam_par_uno = strlen(instruccion->parametro[0]) + 1; 

	if(instruccion->parametro[1] == NULL)
		instruccion->tam_par_dos = 0;
	else 
		instruccion->tam_par_dos = strlen(instruccion->parametro[1]) + 1; 

	paquete->buffer->size = (sizeof(uint32_t) * 3) + instruccion->tam_par_uno + instruccion->tam_par_dos;
		
	paquete->buffer->offset = 0;
	
	paquete->buffer->stream = malloc(paquete->buffer->size);

	//memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->pid, sizeof(uint32_t));
	//paquete->buffer->offset += sizeof(uint32_t);

	//memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->nro_instruccion, sizeof(uint32_t));
	//paquete->buffer->offset += sizeof(uint32_t);

	log_trace(logger_memoria, "Código op: %d", instruccion->codigo_instruccion);
	memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->codigo_instruccion, sizeof(uint32_t));
	paquete->buffer->offset += sizeof(uint32_t);

	if (instruccion->tam_par_uno > 0){
		memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->tam_par_uno, sizeof(uint32_t));
		paquete->buffer->offset += sizeof(uint32_t);

		memcpy(paquete->buffer->stream + paquete->buffer->offset, instruccion->parametro[0],instruccion->tam_par_uno);
		paquete->buffer->offset += instruccion->tam_par_uno;
	}

	if (instruccion->tam_par_dos > 0){
		memcpy(paquete->buffer->stream + paquete->buffer->offset, &instruccion->tam_par_dos, sizeof(uint32_t));
		paquete->buffer->offset += sizeof(uint32_t);

		memcpy(paquete->buffer->stream + paquete->buffer->offset, instruccion->parametro[1],instruccion->tam_par_dos);
		paquete->buffer->offset += instruccion->tam_par_dos;
	}

	log_trace(logger_memoria, "Tamanio buffer: %d, tam param 1: %d, tam param 2: %d", paquete->buffer->size, instruccion->tam_par_uno, instruccion->tam_par_dos);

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

/*
t_instruccion* deserializar_instruccion(t_buffer* buffer) {
	t_instruccion* instruccion = malloc(sizeof(t_instruccion));

	void* stream = buffer->stream;

    memcpy(&(instruccion->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

	memcpy(&(instruccion->nro_instruccion), stream, sizeof(uint32_t));
	stream += sizeof(uint32_t);

	memcpy(&(instruccion->codigo_instruccion), stream, sizeof(uint32_t));
	stream += sizeof(uint32_t);

}*/