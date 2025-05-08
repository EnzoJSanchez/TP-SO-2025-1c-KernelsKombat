#include"../include/cpu_utils.h"

int tamanioParams;
int tamanioInterfaces;
t_proceso* proceso_actual;
uint32_t handshake  = HANDSHAKE;
bool flag_sementation_fault;
instr_t* fetch(int conexion, t_proceso* proceso){
    
    pedir_instruccion(proceso, conexion); 
    log_info(logger_cpu, "TID:%d -FETCH- Program Counter: %d", proceso->tid,proceso->registros_cpu.PC); //LOG OBLIGATORIO   
    sem_wait(&sem_valor_instruccion);
    return prox_inst;
}

tipo_instruccion decode(instr_t* instr, int conexion_memo){
    log_trace(logger_cpu, "EL codigo de instrucción es %d ",instr->id);
     
    return instr->id  ; 
  
}


void execute(instr_t* inst,tipo_instruccion tipo_inst, t_proceso* proceso, int conexion, int socket_dispatch, int socket_interrupt){
    
        switch(tipo_inst){
            case SET:
            {      
                log_info(logger_cpu, "TID: %u - Ejecutando: SET - %s %s", proceso->tid,inst->param1,inst->param2); //LOG OBLIGATORIO           
                set(inst->param1, inst->param2, proceso);
                break;
            }
            case SUM:
            {
                log_info(logger_cpu, "TID: %u - Ejecutando: SUM - %s %s", proceso->tid,inst->param1,inst->param2); //LOG OBLIGATORIO
                sum(inst->param1, inst->param2, proceso);
                break;
            }         

            default:
                log_trace(logger_cpu, "Hubo un error: instrucción no encontrada");
        }

}
void check_interrupt(int conexion_kernel){
    log_trace(logger_cpu,"ENTRO EN CHECK INTERRUPT\n");    
  
    pthread_mutex_lock(&mutex_interrupcion_kernel);
    
    if(interrupcion_kernel && proceso_actual != NULL){
        log_trace(logger_cpu,"ENTRO EN IF DEL  CHECK INTERRUPT\n");
      
        interrupcion_kernel = false;
    }
    pthread_mutex_unlock(&mutex_interrupcion_kernel);
    
}

void pedir_instruccion(t_proceso* proceso,int conexion){  
    
    t_paquete* paquete_pedido_instruccion;
    paquete_pedido_instruccion = crear_paquete(SOLICITUD_INSTRUCCION);
    log_trace(logger_cpu,"SOLICITANDO INSTRUCICON A MEM: PID=%d, TID:%d",proceso->pid,proceso->tid) ;  
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pid),  sizeof(uint32_t));
    agregar_a_paquete(paquete_pedido_instruccion, &(proceso->tid),  sizeof(uint32_t));
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->registros_cpu.PC),  sizeof(uint32_t));  
        
    enviar_paquete(paquete_pedido_instruccion, conexion); 
    eliminar_paquete(paquete_pedido_instruccion);
}

//////////////////////////////////////// INSTRUCCIONES //////////////////////////////////////////
void set(char* registro, char* valor_char, t_proceso* proceso){
    char *endptr;     
    registros registro_elegido = identificarRegistro(registro);
    //uint32_t valor = strtoul(valor_char, &endptr, 10);// Convertir la cadena a uint32_t
    uint32_t valor = atoi(valor_char);
    //pthread_mutex_lock(&mutex_proceso_actual);
    switch(registro_elegido){
        case PC:
        {
          proceso->registros_cpu.PC = valor;
            break;
        }
        case AX:
        {
          proceso->registros_cpu.AX = valor;
            break;
        }
        case BX:
        {
          proceso->registros_cpu.BX = valor;
            break;
        }
        case CX:
        {
          proceso->registros_cpu.CX = valor;
            break;
        }
        case DX:
        {
          proceso->registros_cpu.DX = valor;
            break;
        }
        case EX:
        {
          proceso->registros_cpu.EX = valor;
            break;
        }
        case FX: 
        {
          proceso->registros_cpu.FX = valor;
            break;
        }
        case GX:
        {
          proceso->registros_cpu.GX = valor;
            break;
        }
        case HX:
        {
          proceso->registros_cpu.HX = valor;
            break;
        }
        case base:
        {
          proceso->registros_cpu.base = valor;
            break;
        }
        case limite:
        {
          proceso->registros_cpu.limite = valor;
            break;
        }
        
        default:
        log_trace(logger_cpu, "El registro no existe");
    }
   // pthread_mutex_unlock(&mutex_proceso_actual);

    //proceso->pcb->registros_cpu.AX;
   // registro = valor;
}

void sum(char* registro_destino, char* registro_origen, t_proceso* proceso){
    registros id_registro_destino = identificarRegistro(registro_destino);
    registros id_registro_origen = identificarRegistro(registro_origen);

    uint32_t valor_reg_destino = obtenerValorActualRegistro(id_registro_destino,proceso);
    uint32_t valor_reg_origen = obtenerValorActualRegistro(id_registro_origen,proceso);
    pthread_mutex_lock(&mutex_proceso_actual);
    switch(id_registro_destino){
        case PC:
        {
           proceso->registros_cpu.PC = valor_reg_destino + valor_reg_origen;
            break;
        }
        case AX:
        {
           proceso->registros_cpu.AX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case BX:
        {
           proceso->registros_cpu.BX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case CX:
        {
           proceso->registros_cpu.CX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case DX:
        {
           proceso->registros_cpu.DX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case EX:
        {
           proceso->registros_cpu.EX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case FX:
        {
           proceso->registros_cpu.FX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case GX:
        {
           proceso->registros_cpu.GX = valor_reg_destino + valor_reg_origen;
            break;
        }
        case HX:
        {
           proceso->registros_cpu.HX = valor_reg_destino + valor_reg_origen;
            break;
        }
        
        default:
        log_trace(logger_cpu, "El registro no existe");
    }
    pthread_mutex_unlock(&mutex_proceso_actual);


    
}

void sub(char* registro_destino, char* registro_origen, t_proceso* proceso){
    registros id_registro_destino = identificarRegistro(registro_destino);
    registros id_registro_origen = identificarRegistro(registro_origen);

    uint32_t valor_reg_destino = obtenerValorActualRegistro(id_registro_destino,proceso);
    uint32_t valor_reg_origen = obtenerValorActualRegistro(id_registro_origen,proceso);
    pthread_mutex_lock(&mutex_proceso_actual);
    switch(id_registro_destino){
        case PC:
        {
           proceso->registros_cpu.PC = valor_reg_destino - valor_reg_origen;
            break;
        }
        case AX:
        {
           proceso->registros_cpu.AX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case BX:
        {
           proceso->registros_cpu.BX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case CX:
        {
           proceso->registros_cpu.CX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case DX:
        {
           proceso->registros_cpu.DX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case EX:
        {
           proceso->registros_cpu.EX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case FX:
        {
           proceso->registros_cpu.FX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case HX:
        {
           proceso->registros_cpu.HX = valor_reg_destino - valor_reg_origen;
            break;
        }
        case GX:
        {
           proceso->registros_cpu.GX = valor_reg_destino - valor_reg_origen;
            break;
        }        
        default:
        log_trace(logger_cpu, "El registro no existe");
    }
    pthread_mutex_unlock(&mutex_proceso_actual);
  
}


void jnz(char* registro, char* inst_char, t_proceso* proceso){
    registros id_registro = identificarRegistro(registro);
    uint32_t valor_registro = obtenerValorActualRegistro(id_registro,proceso);
    int inst =  atoi(inst_char)  ;//string_a_uint32(inst_char);  
    if(valor_registro != 0){
        pthread_mutex_lock(&mutex_proceso_actual);
        log_trace(logger_cpu, "valor solcitado JNZ  %d", inst);
        proceso->registros_cpu.PC = inst;
        log_trace(logger_cpu, "valor nuevo  %d", proceso->registros_cpu.PC);
        pthread_mutex_unlock(&mutex_proceso_actual);
    }else{
        proceso->registros_cpu.PC += 1; // continuo en la siguiente instrucción
    }

}

void loguear(char* registro){
    registros id_registro = identificarRegistro(registro);
    uint32_t valor_reg = obtenerValorActualRegistro(id_registro,proceso_actual);
    log_trace(logger_cpu, "valor registro %s: %d",registro, valor_reg);
}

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


registros identificarRegistro(char* registro){
    printf("ENTRO A IDENTIFICAR_REGISTRO: %s\n",registro); 
    log_trace(logger_cpu, "Identificar Registro: %s", registro);
    limpiarCadena(registro);
    if(strcmp(registro,"PC") == 0){
        
        return PC;
    }
    else if(strcmp(registro,"AX") == 0){
         printf("Entro AX \n"); 
        return AX;
    }
    else if(strcmp(registro,"BX") == 0){
        return BX;
    }
    else if(strcmp(registro,"CX") == 0){
        return CX;
    }
    else if(strcmp(registro,"DX") == 0){
        return DX;
    }
    else if(strcmp(registro,"EX") == 0){
        return EX;
    }
    else if(strcmp(registro,"FX") == 0){
        return FX;
    }
    else if(strcmp(registro,"GX") == 0){
        return GX;
    }
    else if(strcmp(registro,"HX") == 0){
        return HX;
    }
    else if(strcmp(registro,"base") == 0){
        return base;
    }
    else if(strcmp(registro,"limite") == 0){
        return limite;
    }
    else{
        return REG_NO_ENC;
    }
}

uint32_t obtenerValorActualRegistro(registros id_registro, t_proceso* proceso){
    switch(id_registro){
        case PC:
        {
           return proceso->registros_cpu.PC;
            break;
        }
        case AX:
        {
           return proceso->registros_cpu.AX;
            break;
        }
        case BX:
        {
           return proceso->registros_cpu.BX;
            break;
        }
        case CX:
        {
           return proceso->registros_cpu.CX;
            break;
        }
        case DX:
        {
           return proceso->registros_cpu.DX;
            break;
        }
        case EX:
        {
           return proceso->registros_cpu.EX;
            break;
        }
        case FX:
        {
           return proceso->registros_cpu.FX;
            break;
        }
        case GX:
        {
           return proceso->registros_cpu.GX;
            break;
        }
        case HX:
        {
           return proceso->registros_cpu.HX;
            break;
        }
        case base:
        {
           return proceso->registros_cpu.base;
            break;
        }
        case limite:
        {
           return proceso->registros_cpu.limite;
            break;
        }
      
        default:
        log_trace(logger_cpu, "El registro no existe");
    }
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
    agregar_a_paquete(paquete_thread_exit_kernel,  &proceso_actual->tid,  sizeof(uint32_t));     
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
    if (strcmp(mutable_str, "SET") == 0) instruccion_a_devolver = SET;
    else if (strcmp(mutable_str, "READ_MEM") == 0) instruccion_a_devolver = READ_MEM;
    else if (strcmp(mutable_str, "WRITE_MEM") == 0) instruccion_a_devolver = WRITE_MEM;
    else if (strcmp(mutable_str, "SUM") == 0) instruccion_a_devolver = SUM;
    else if (strcmp(mutable_str, "SUB") == 0) instruccion_a_devolver = SUB;
    else if (strcmp(mutable_str, "JNZ") == 0) instruccion_a_devolver = JNZ;
    else if (strcmp(mutable_str, "LOG") == 0) instruccion_a_devolver = LOG;
    else if (strcmp(mutable_str, "DUMP_MEMORY") == 0) instruccion_a_devolver = DUMP_MEMORY;
    else if (strcmp(mutable_str, "IO") == 0) instruccion_a_devolver = IO;
    else if (strcmp(mutable_str, "PROCESS_CREATE") == 0) instruccion_a_devolver = PROCESS_CREATE;
    else if (strcmp(mutable_str, "THREAD_CREATE") == 0) instruccion_a_devolver = THREAD_CREATE;
    else if (strcmp(mutable_str, "THREAD_JOIN") == 0) instruccion_a_devolver = THREAD_JOIN;
    else if (strcmp(mutable_str, "THREAD_CANCEL") == 0) instruccion_a_devolver = THREAD_CANCEL;
    else if (strcmp(mutable_str, "MUTEX_CREATE") == 0) instruccion_a_devolver = MUTEX_CREATE;
    else if (strcmp(mutable_str, "MUTEX_LOCK") == 0) instruccion_a_devolver = MUTEX_LOCK;
    else if (strcmp(mutable_str, "MUTEX_UNLOCK") == 0) instruccion_a_devolver = MUTEX_UNLOCK;
    else if (strcmp(mutable_str, "THREAD_EXIT") == 0) instruccion_a_devolver = THREAD_EXIT;
    else if (strcmp(mutable_str, "PROCESS_EXIT") == 0) instruccion_a_devolver = PROCESS_EXIT;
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

bool realizar_handshake_con_memoria (int socket_cliente, char* servidor_nombre){
    
    printf("El handshake a enviar es: %d", handshake);
    send(socket_cliente, &handshake, sizeof(uint32_t), NULL);
    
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
    sem_destroy(&sem_valor_instruccion);

    sem_destroy(&sem_valor_base_particion);

    /*free(prox_inst);*/

    // Liberar strings
   /* free(path_config);
    free(ip_cpu);
    free(valor_registro_obtenido);
*/

    // Liberar config y logger(declarados en init_cpu)
    cerrar_programa();
}
