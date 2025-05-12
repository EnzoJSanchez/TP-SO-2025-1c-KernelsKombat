#include"../include/cpu_utils.h"

int tamanioParams;
int tamanioInterfaces;
t_proceso* proceso_actual;
uint32_t handshake  = HANDSHAKE;
bool flag_sementation_fault;
instr_t* fetch(int conexion, t_proceso* proceso){
    
    pedir_instruccion(proceso, conexion); 
    log_info(logger_cpu, "PID:%d -FETCH- Program Counter: %d", proceso->pid,proceso->PC); //LOG OBLIGATORIO   
    // sem_wait(&sem_valor_instruccion);
    return prox_inst;
}

tipo_instruccion decode(instr_t* instr, int conexion_memo){
    log_trace(logger_cpu, "EL codigo de instrucción es %d ",instr->id);
     
    return instr->id  ; 
  
}


void execute(instr_t* inst,tipo_instruccion tipo_inst, t_proceso* proceso, int conexion, int socket_dispatch, int socket_interrupt){
    
        switch(tipo_inst){      

            default:
                log_trace(logger_cpu, "Hubo un error: instrucción no encontrada");
        }

}
void check_interrupt(int conexion_kernel){
    log_trace(logger_cpu,"ENTRO EN CHECK INTERRUPT\n");    
  
    // pthread_mutex_lock(&mutex_interrupcion_kernel);
    
    if(interrupcion_kernel && proceso_actual != NULL){
        log_trace(logger_cpu,"ENTRO EN IF DEL  CHECK INTERRUPT\n");
      
        interrupcion_kernel = false;
    }
    // pthread_mutex_unlock(&mutex_interrupcion_kernel);
    
}

void pedir_instruccion(t_proceso* proceso,int conexion){  
    
    t_paquete* paquete_pedido_instruccion;
    paquete_pedido_instruccion = crear_paquete(SOLICITUD_INSTRUCCION);
    log_trace(logger_cpu,"SOLICITANDO INSTRUCICON A MEM: PID=%d",proceso->pid);  
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pid),  sizeof(uint32_t));
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->PC),  sizeof(uint32_t));  
        
    enviar_paquete(paquete_pedido_instruccion, conexion); 
    eliminar_paquete(paquete_pedido_instruccion);
}

//////////////////////////////////////// INSTRUCCIONES //////////////////////////////////////////

void limpiarCadena(char* cadena) {
    char* token;
    char delimitadores[] = " \n\t"; // Espacio, salto de línea y tabulador
    char cadenaLimpia[100] = ""; // Asegúrate de que esta cadena sea lo suficientemente grande

    // Obtener el primer token
    token = strtok(cadena, delimitadores);
    
    // Iterar sobre los siguientes tokens
    while (token != NULL) {
        strcat(cadenaLimpia, token);
        token = strtok(NULL, delimitadores);
    }

    // Copiar la cadena limpia de vuelta a la cadena original
    strcpy(cadena, cadenaLimpia);
}



//////////////////////////////////////// SYSCALLS //////////////////////////////////////////


void enviar_process_exit_a_kernel(int conexion_kernel){
    t_paquete* paquete_process_exit_kernel;   
    paquete_process_exit_kernel = crear_paquete(PROCESO_SALIR); 
    
    agregar_a_paquete(paquete_process_exit_kernel,  &proceso_actual->pid,  sizeof(uint32_t));   
    enviar_paquete(paquete_process_exit_kernel, conexion_kernel); 
    eliminar_paquete(paquete_process_exit_kernel);    
   // proceso_actual = NULL;
}


void enviar_thread_exit_a_kernel(int conexion_kernel){
    t_paquete* paquete_thread_exit_kernel;   
    paquete_thread_exit_kernel = crear_paquete(HILO_SALIR);  
    agregar_a_paquete(paquete_thread_exit_kernel,  &proceso_actual->pid,  sizeof(uint32_t));    
    enviar_paquete(paquete_thread_exit_kernel, conexion_kernel); 
    eliminar_paquete(paquete_thread_exit_kernel);  
    //proceso_actual = NULL;    
}


////////////////////////////////  UTILS //////////////////////////////////////////

bool ciclo_de_instrucciones(int *conexion_mer, t_proceso *proceso, int *socket_dispatch, int *socket_interrupt)
{  
      
    return false;//continuara con el siguiente ciclo
}

tipo_instruccion str_to_tipo_instruccion(const char *str) {
    char *mutable_str = strdup(str);  // Creamos una copia mutable
    trim_newline(mutable_str);

    tipo_instruccion instruccion_a_devolver = -1;
    if (strcmp(mutable_str, "NOOP") == 0) instruccion_a_devolver = NOOP;
    else if (strcmp(mutable_str, "WRITE") == 0) instruccion_a_devolver = WRITE;
    else if (strcmp(mutable_str, "READ") == 0) instruccion_a_devolver = READ;
    else if (strcmp(mutable_str, "GOTO") == 0) instruccion_a_devolver = GOTO;
    else if (strcmp(mutable_str, "IO") == 0) instruccion_a_devolver = IO;
    else if (strcmp(mutable_str, "INIT_PROC") == 0) instruccion_a_devolver = INIT_PROC;
    else if (strcmp(mutable_str, "DUMP_MEMORY") == 0) instruccion_a_devolver = DUMP_MEMORY;
    else if (strcmp(mutable_str, "EXIT") == 0) instruccion_a_devolver = EXIT;
    else log_trace(logger_cpu, "Instrucción desconocida: %s", str);

    log_trace(logger_cpu, "Código de instrucción devuelto: %d", instruccion_a_devolver);

    free(mutable_str);
    return instruccion_a_devolver;
}


void trim_newline(char *str) {
    char *end = str + strlen(str) - 1;
    if (*end == '\n') {
        *end = '\0';  // Reemplaza el '\n' con un terminador nulo
    }
}


////////////////////////////////  HANDSHAKES //////////////////////////////////////////

bool realizar_handshake_con_memoria (int socket_cliente){
    
    if (send(socket_cliente, &handshake, sizeof(uint32_t), 0) == -1) {
        log_error(logger_cpu, "Fallo al enviar handshake a Memoria");
        close(socket_cliente);
        return false;
    }
    
    if (recibir_operacion(socket_cliente) == HANDSHAKE_OK)
    {
        log_trace(logger_cpu, "Handshake correcto con Memoria");
    }
    else
    {
        log_trace(logger_cpu, "Error en handshake con Memoria");
        log_trace(logger_cpu, "Cerrando conexión con Memoria");
        close(socket_cliente);
        return false;
    }
    return true;
}

bool realizar_handshake_con_kernel(int socket_cliente, char* servidor_nombre){

    // Creo paquete
    t_paquete* handshake_paquete = crear_paquete(handshake);

    int tamanio_nombre = strlen(cpu_nombre) + 1;
    // Agrego el nombre de CPU al buffer
    agregar_a_buffer(handshake_paquete->buffer, cpu_nombre, tamanio_nombre);

    // Envio paquete
    enviar_paquete(handshake_paquete, socket_cliente);

    eliminar_paquete(handshake_paquete);

    // Recibir respuesta del handshake
    if (recibir_operacion(socket_cliente) == HANDSHAKE_OK)
    {
        log_trace(logger_cpu, "Handshake correcto con %s", servidor_nombre);
        // sem_post(&sem_servidor_creado);
    }
    else
    {
        log_trace(logger_cpu, "Error en handshake con %s", servidor_nombre);
        log_trace(logger_cpu, "Cerrando conexión con %s", servidor_nombre);
        close(socket_cliente);
        return false;
    }
    return true;
}

////////////////////////////////  MEMORIA //////////////////////////////////////////

void liberar_memoria()
{
    // Liberar semáforos
    // sem_destroy(&sem_valor_instruccion);

    // sem_destroy(&sem_valor_base_particion);

    /*free(prox_inst);*/

    // Liberar strings
   /* free(path_config);
    free(ip_cpu);
*/

    // Liberar config y logger(declarados en init_cpu)
    cerrar_programa();
}

 void solicitar_contexto_a_memoria(t_proceso* proceso, int conexion){
    printf("entro a paquete_solicitud_contexto\n");
    t_paquete* paquete_solicitud_contexto;

    paquete_solicitud_contexto = crear_paquete(SOLICITUD_CONTEXTO); 
    log_trace(logger_cpu,"pidiendo contexto a memoria pid:%d",proceso->pid);
    agregar_a_paquete(paquete_solicitud_contexto, &proceso->pid,  sizeof(uint32_t));
    enviar_paquete(paquete_solicitud_contexto, conexion); 
    eliminar_paquete(paquete_solicitud_contexto);
 }