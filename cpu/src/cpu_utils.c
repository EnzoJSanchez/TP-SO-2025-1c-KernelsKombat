#include"../include/cpu_utils.h"

int tamanioParams;
int tamanioInterfaces;
t_proceso* proceso_actual;
uint32_t handshake  = HANDSHAKE;
int respuesta_syscall;
char* valor_read_mem;
bool error_read_memoria = false;
bool error_write_memoria = false;
uint32_t tam_pag, entradas_por_tabla, cantidad_niveles;
t_tlb* tlb;
t_cache* cache;
bool cache_hit = false;
bool cache_habilitada = false;
bool tlb_habilitada = false;


//////////////////////////////////////// CICLO DE INSTRUCCIÓN //////////////////////////////////////////

instr_t* fetch(int conexion, t_proceso* proceso){
    pedir_instruccion(proceso, conexion); 
    log_info(logger_cpu, "PID:%d - FETCH - Program Counter: %d", proceso->pid,proceso->pc); //LOG OBLIGATORIO   
    sem_wait(&sem_valor_instruccion);
    return instr_a_ejecutar;
}

op_code decode(instr_t* instr){
    log_trace(logger_cpu, "EL código de instrucción es %d ",instr->id);
    return instr->id; 
}


void execute(instr_t* inst,op_code tipo_inst, t_proceso* proceso, int conexion, int socket_dispatch, int socket_interrupt){
    
        switch(tipo_inst){
            // INSTRUCIONES
            case NOOP:{
                log_info(logger_cpu, "PID: %u - Ejecutando: NOOP", proceso->pid); //LOG OBLIGATORIO
                // Nose bien que hacer acá todavía
                break;
            };
            case WRITE:{
                log_info(logger_cpu, "PID: %u - Ejecutando: WRITE - %s %s", proceso->pid,inst->param1,inst->param2); //LOG OBLIGATORIO
                write_inst(inst->param1,inst->param2,proceso,conexion);
                break;
            };
            case READ:{
                log_info(logger_cpu, "PID: %u - Ejecutando: READ - %s %s", proceso->pid,inst->param1,inst->param2); //LOG OBLIGATORIO
                read_inst(inst->param1,inst->param2,proceso,conexion); 
                break;
            };
            case GOTO:{
                log_info(logger_cpu, "PID: %u - Ejecutando: GOTO - %s", proceso->pid, inst->param1); //LOG OBLIGATORIO
                goto_inst(inst->param1, proceso, conexion);
                break;
            };

            // SYSCALLS
            case IO:{
                proceso->pc += 1;
                log_info(logger_cpu, "PID: %u - Ejecutando: IO - %s %s", proceso->pid, inst->param1, inst->param2); //LOG OBLIGATORIO
                io_syscall(inst->param1, inst->param2,socket_dispatch);
                break;
            };
            case INIT_PROC:{
                proceso->pc += 1;
                log_info(logger_cpu, "PID: %u - Ejecutando: INIT_PROC - %s %s", proceso->pid,inst->param1, inst->param2); //LOG OBLIGATORIO
                init_proc_syscall(inst->param1, inst->param2, socket_dispatch);
                break;
            };
            case DUMP_MEMORY:{
                proceso->pc += 1;
                log_info(logger_cpu, "PID: %u - Ejecutando: DUMP_MEMORY", proceso->pid);                
                dump_memory_syscall(socket_dispatch);
                break;
            };
            case EXIT:{
                log_info(logger_cpu, "PID: %u - Ejecutando: EXIT", proceso->pid);
                exit_syscall(socket_dispatch);  
                break;
            };
            default:
                log_trace(logger_cpu, "Hubo un error: instrucción no encontrada");
        }

}
void check_interrupt(int conexion_kernel){
    log_trace(logger_cpu,"Verifico si hubo interrupción");    
  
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
    log_trace(logger_cpu,"SOLICITANDO INSTRUCICON A MEM: PID=%d, PC=%d",proceso->pid, proceso->pc);  
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pid),  sizeof(uint32_t));
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pc),  sizeof(uint32_t));  
        
    enviar_paquete(paquete_pedido_instruccion, conexion); 
    eliminar_paquete(paquete_pedido_instruccion);
}

//////////////////////////////////////// INSTRUCCIONES //////////////////////////////////////////

void read_inst(char* dir_logica, char* tamaño, t_proceso* proceso, int conexion){ 
    uint32_t dir_fisica_result;
    realizar_traduccion(&dir_logica, &dir_fisica_result);
    if (cache_hit) return;
    pedir_valor_a_memoria(dir_fisica_result,tamaño,proceso->pid,conexion);
    sem_wait(&sem_esperando_read_mem);
    if (error_read_memoria) return;
    log_info(logger_cpu, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %d", proceso_actual->pid,dir_fisica_result,valor_read_mem); //LOG OBLIGATORIO
}


void write_inst(char* dir_logica, char* datos, t_proceso* proceso, int conexion){
    uint32_t dir_fisica_result;
    realizar_traduccion(&dir_logica, &dir_fisica_result);
    if (cache_hit) return;
    enviar_valor_a_memoria(dir_fisica_result,proceso->pid,datos,conexion);
    sem_wait(&sem_esperando_write_mem);
    if (error_write_memoria) return;
    log_info(logger_cpu, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u", proceso_actual->pid,dir_fisica_result,datos); //LOG OBLIGATORIO
}

void goto_inst(char *valor, t_proceso* proceso, int conexion){
    log_trace(logger_cpu, "Muevo el PC de %s a %s", proceso->pc, *valor);
    strcpy(proceso->pc, valor);
}

instr_t* instruccion_deserializar(t_list* lista_paquete_inst){
    instr_t *instruccion_nueva = malloc(sizeof(instr_t));
    log_trace(logger_cpu, "Paquete recibido, entró en instruccion deserealizar");
    char* instruccion = list_get(lista_paquete_inst, 0);
    log_trace(logger_cpu,"Instrucción recibida: %s", instruccion);
    armar_instr(instruccion_nueva, instruccion);
  
	return instruccion_nueva;
}

void armar_instr(instr_t *instr, const char *input) {
    // Copia la cadena de entrada para no modificar el original
    char *input_copy = strdup(input);
    char *token = strtok(input_copy, " ");

    if (token == NULL) {
        free(input_copy);
        return;
    }

    log_trace(logger_cpu, "El primer token es: %s", token);

    // Inicialización completa de la estructura
    instr->id = -1;
    instr->idLength = 0;
    instr->param1 = NULL;
    instr->param1Length = 0;
    instr->param2 = NULL;
    instr->param2Length = 0;
    instr->param3 = NULL;
    instr->param3Length = 0;
    instr->param4 = NULL; 
    instr->param4Length = 0;
    instr->param5 = NULL;
    instr->param5Length = 0;

    // Asignamos el ID de la instrucción
    instr->id = str_to_op_code(token);
    instr->idLength = strlen(token);

    int param_count = 0;
    while ((token = strtok(NULL, " ")) != NULL) {
        log_trace(logger_cpu, "Parámetro %d: %s", param_count + 1, token);
        switch (param_count) {
            case 0:
                instr->param1 = strdup(token);
                instr->param1Length = strlen(token);
                break;
            case 1:
                instr->param2 = strdup(token);
                instr->param2Length = strlen(token);
                break;
            case 2:
                instr->param3 = strdup(token);
                instr->param3Length = strlen(token);
                break;
            case 3:
                instr->param4 = strdup(token);
                instr->param4Length = strlen(token);
                break;
            case 4:
                instr->param5 = strdup(token);
                instr->param5Length = strlen(token);
                break;
            default:
                log_trace(logger_cpu, "Parámetro extra ignorado: %s", token);
                break;
        }
        param_count++;
    }

    free(input_copy);
}

op_code str_to_op_code(const char *str) {
    char *mutable_str = strdup(str);  // Creamos una copia mutable
    trim_newline(mutable_str);

    op_code instruccion_a_devolver = -1;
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

void free_instr(instr_t *instr) {
    if (instr == NULL) return;

    log_trace(logger_cpu, "Liberando memoria de instr_t...");
    if (instr->param1) { free(instr->param1); instr->param1 = NULL; }
    if (instr->param2) { free(instr->param2); instr->param2 = NULL; }
    if (instr->param3) { free(instr->param3); instr->param3 = NULL; }
    if (instr->param4) { free(instr->param4); instr->param4 = NULL; }
    if (instr->param5) { free(instr->param5); instr->param5 = NULL; }

    free(instr);
    log_trace(logger_cpu, "instr_t liberado correctamente.");
}



//////////////////////////////////////// SYSCALLS //////////////////////////////////////////

void dump_memory_syscall(int socket_dispatch){

    t_paquete* paquete_dump_memory;   
    paquete_dump_memory = crear_paquete(PEDIDO_MEMORY_DUMP);
    
    agregar_a_paquete(paquete_dump_memory, &proceso_actual->pid,  sizeof(uint32_t));
    enviar_paquete(paquete_dump_memory, socket_dispatch); 
    eliminar_paquete(paquete_dump_memory);  
}

void io_syscall(char* dispositivo, char* tiempo,int socket_dispatch){

    t_paquete* paquete_io;
    char *endptr;   
    paquete_io = crear_paquete(IO_EJECUTAR);     
    uint32_t tiempo_num = (uint32_t)strtoul(tiempo, &endptr, 10);// Convertir la cadena a uint32_t
    uint32_t dispositivo_lenght = strlen(dispositivo) + 1;
    agregar_a_paquete(paquete_io, &proceso_actual->pid,  sizeof(uint32_t));
    agregar_a_paquete(paquete_io, &dispositivo_lenght, sizeof(uint32_t));
    agregar_a_paquete(paquete_io, &tiempo_num,  sizeof(uint32_t));
    enviar_paquete(paquete_io, socket_dispatch); 
    eliminar_paquete(paquete_io);       
}

void init_proc_syscall(char* nombre_pseudocodigo, char* tamanio_proceso, int socket_dispatch){

    t_paquete* paquete_create_process;
    char *endptr;
    paquete_create_process = crear_paquete(PROCESO_CREAR);
    int tamanio_nombre_pseudocodigo = string_length(nombre_pseudocodigo)+1;
  
    agregar_a_paquete(paquete_create_process, nombre_pseudocodigo, tamanio_nombre_pseudocodigo);
    uint32_t tamanio_proceso_num = (uint32_t)strtoul(tamanio_proceso, &endptr, 10);// Convertir la cadena a uint32_t
    agregar_a_paquete(paquete_create_process, &tamanio_proceso_num,  sizeof(uint32_t));
    enviar_paquete(paquete_create_process, socket_dispatch); 
    eliminar_paquete(paquete_create_process);
}

void exit_syscall(int conexion_kernel){
    t_paquete* paquete_process_exit_kernel;   
    paquete_process_exit_kernel = crear_paquete(PROCESO_SALIR); 
    
    agregar_a_paquete(paquete_process_exit_kernel,  &proceso_actual->pid,  sizeof(uint32_t));   
    enviar_paquete(paquete_process_exit_kernel, conexion_kernel); 
    eliminar_paquete(paquete_process_exit_kernel);    
}

bool es_syscall(op_code tipo_instr){
    return tipo_instr == IO ||
           tipo_instr == INIT_PROC || 
           tipo_instr == DUMP_MEMORY || 
           tipo_instr == EXIT;
}

////////////////////////////////  CONEXIÓN MEMORIA //////////////////////////////////////////

uint32_t mmu(uint32_t* nro_pag, uint32_t* desplazamiento){
    
    uint32_t direc_fisica;
    return direc_fisica;
}

// TLB
void iniciar_tlb(void){
    tlb = malloc(sizeof(tlb_t) * cfg_cpu->ENTRADAS_TLB);
    for (int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        tlb[i].valido = 0;
    }
    tlb_habilitada = true;
    log_trace(logger_cpu, "TLB habilitada e inicializada con %d entradas", cfg_cpu->ENTRADAS_TLB);
}

bool is_tlb_hit(uint32_t* nro_pag, uint32_t* marco_tlb){
    for (int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        if (tlb[i].valido == 1 && tlb[i].pagina == *nro_pag) {
            log_trace(logger_cpu, "PID: %d - TLB HIT - Pagina: %d", proceso_actual->pid, nro_pag); //LOG OBLIGATORIO
            *marco_tlb = tlb[i].marco;
            log_trace(logger_cpu, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", proceso_actual->pid, nro_pag, *marco_tlb);
            // Si el algoritmo de reemplazo es LRU, guardo la referencia a la página
            if (strcmp(cfg_cpu->REEMPLAZO_TLB, "LRU") == 0) tlb[i].instante = time(NULL);
            return true;
        }
    }
    log_trace(logger_cpu, "PID: %d - TLB MISS - Pagina: %d", proceso_actual->pid, nro_pag); //LOG OBLIGATORIO
    return false;
}

bool is_tlb_full(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar){
    bool entrada_encontrada = false;
    int entrada = 0;
    while (!entrada_encontrada) {
        if (tlb[entrada].valido == 0){
            log_trace(logger_cpu, "Agrego página %d a TLB", pag_a_guardar);
            agregar_a_tlb(&pag_a_guardar, &marco_a_guardar, &entrada);
            entrada_encontrada = true;
            return false;
        }
        entrada++;
    }
    log_trace(logger_cpu, "TLB llena");
    return true;
}

void agregar_a_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar, int* entrada){
    tlb[*entrada].pagina = pag_a_guardar;
    tlb[*entrada].marco = *marco_a_guardar;
    tlb[*entrada].valido = 1;
    tlb[*entrada].instante = time(NULL);
}

void reemplazar_en_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar){
    // Buscar página a reemplazar
    int pos_pag;
    t_tlb* pag_a_reemplazar = busqueda_lineal_tlb(&pos_pag);
    log_trace(logger_cpu, "Remplazo de página %d por página %d en TLB", pag_a_reemplazar, pag_a_guardar);
    agregar_a_tlb(&pag_a_guardar, &marco_a_guardar, &pos_pag);
    return;
}

void vaciar_tlb(void){
    for(int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        tlb[i].valido = 0;
    }
    log_trace(logger_cpu, "TLB vaciada con éxito");
}

t_tlb* busqueda_lineal_tlb(int* pos_pag){
    t_tlb* pag_a_reemplazar = tlb[0];
    *pos_pag = 0;
    for (int i = 1; i < cfg_cpu->ENTRADAS_TLB; i++){
        if (tlb[i].instante > pag_a_reemplazar->instante){
            pag_a_reemplazar = tlb[i];
            *pos_pag = i;
        }
    } 
    return pag_a_reemplazar;
}

// CACHE
void iniciar_cache(void){
    cache = malloc(sizeof(cache_t) * cfg_cpu->ENTRADAS_CACHE);
    for (int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        cache[i].valido = 0;
    }
    cache_habilitada = true;
    log_trace(logger_cpu, "CACHE habilitada e inicializada con %d entradas", cfg_cpu->ENTRADAS_CACHE);
}

void agregar_a_cache(){
    
}

bool is_cache_hit(uint32_t* nro_pag){

}

bool is_cache_full(){

}

void reemplazar_en_cache(){

}

void modificar_pag_en_cache(){

}

void volcar_pag_a_memoria(){

}

void vaciar_cache(){
    
}

void realizar_traduccion(const uint32_t* direc_logica, uint32_t* dir_fisica_result){
    uint32_t *nro_pag = floor(*direc_logica / tam_pag);
    int entrada_nivel_X = floor(*nro_pag / cfg_cpu->);
    uint32_t *desplazamiento = *direc_logica % tam_pag;

    // Chequeo si la pagina esta en la cache
    if (cfg_cpu->ENTRADAS_CACHE != 0 && is_cache_hit(&nro_pag)){
        return;
    }
    uint32_t marco_tlb;
    // Chequeo que si la dirección esta en la tlb
    if (cfg_cpu->ENTRADAS_TLB != 0 && is_tlb_hit(&nro_pag, &marco_tlb)){
        return;
    }
    
    log_trace(logger_cpu, "Accedo a MMU, valor de nro de página: %d y desplazamiento: %d", nro_pag, desplazamiento);
    // Utilizo MMU 
    dir_fisica_result = mmu(&nro_pag, &desplazamiento);
    agregar_a_tlb(&direc_logica, &dir_fisica_result);
    
}

void pedir_valor_a_memoria(uint32_t dir_fisica, char* tamaño, uint32_t pid, int conexion){
        printf("entro a pedir_valor_a_memoria\n");
        t_paquete* paquete_pedido_valor_memoria;
        char *endptr;
        uint32_t tam_enviar = (uint32_t) strtoul(tamaño, &endptr, 10);
        paquete_pedido_valor_memoria = crear_paquete(READ_MEMORIA); 
        agregar_a_paquete(paquete_pedido_valor_memoria,  &pid,  sizeof(uint32_t));      
        agregar_a_paquete(paquete_pedido_valor_memoria,  &dir_fisica,  sizeof(uint32_t));          
        agregar_a_paquete(paquete_pedido_valor_memoria,  &tam_enviar,  sizeof(uint32_t));      
        enviar_paquete(paquete_pedido_valor_memoria, conexion); 
        eliminar_paquete(paquete_pedido_valor_memoria);

}

void enviar_valor_a_memoria(uint32_t dir_fisica, uint32_t pid, uint32_t valor, int conexion){
        printf("entro a enviar_valor_a_memoria\n");
        t_paquete* paquete_pedido_valor_memoria;
        paquete_pedido_valor_memoria = crear_paquete(WRITE_MEMORIA); 
        log_trace(logger_cpu, "direccion fisica a enviar: %d valor: %d \n", dir_fisica, valor);
        agregar_a_paquete(paquete_pedido_valor_memoria,  &pid,  sizeof(uint32_t));    
        agregar_a_paquete(paquete_pedido_valor_memoria,  &dir_fisica,  sizeof(uint32_t));
        agregar_a_paquete(paquete_pedido_valor_memoria,  &valor,  sizeof(uint32_t));    
        enviar_paquete(paquete_pedido_valor_memoria, conexion); 
        eliminar_paquete(paquete_pedido_valor_memoria);
}

////////////////////////////////  UTILS //////////////////////////////////////////

t_proceso *proceso_deserializar(t_list*  lista_paquete_proceso ) {
    t_proceso *proceso_nuevo = malloc(sizeof(t_proceso));
   
    proceso_nuevo->pid = *((uint32_t*)list_get(lista_paquete_proceso, 0));
    log_trace(logger_cpu, "Recibí el pid:%u",proceso_nuevo->pid);

    proceso_nuevo->pc = *((uint32_t*)list_get(lista_paquete_proceso, 1));
    log_trace(logger_cpu, "Recibí el pc:%u",proceso_nuevo->pc);

	return proceso_nuevo;
}

void trim_newline(char *str) {
    char *end = str + strlen(str) - 1;
    if (*end == '\n') {
        *end = '\0';  // Reemplaza el '\n' con un terminador nulo
    }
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

void resetear_cpu(void){

    interrupcion_kernel = false;
    respuesta_syscall = -1;
    fin_ciclo = false;

    if (proceso_actual != NULL) {
        free(proceso_actual);
        proceso_actual = NULL;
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

    t_paquete* handshake_paquete = crear_paquete(HANDSHAKE);
    agregar_a_buffer(handshake_paquete->buffer, cpu_nombre, strlen(cpu_nombre) + 1);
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

    /*free(instr_a_ejecutar);*/

    // Liberar strings
   /* free(path_config);
    free(ip_cpu);
*/

    // Liberar config y logger(declarados en init_cpu)
    cerrar_programa();
}