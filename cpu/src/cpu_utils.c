#include"../include/cpu_utils.h"

int tamanioParams;
int tamanioInterfaces;
t_proceso* proceso_actual = NULL;
uint32_t handshake_cpu  = HANDSHAKE_CPU;
int respuesta_syscall;
bool error_contenido_pag_memoria = false;
bool error_entrada_tp_memoria = false;
bool error_volcar_pag_a_memoria = false;
bool error_escribir_en_memoria = false;
bool error_leer_en_memoria = false;
uint32_t tam_pag, entradas_por_tabla, cantidad_niveles_tp;
t_tlb* tlb = NULL;
t_cache* cache = NULL;
bool cache_hit = false;
bool cache_habilitada = false;
bool tlb_habilitada = false;
char* contenido_recibido = NULL;
int puntero_cache = 0;
uint32_t marco_pedido_a_mem = 0;
char* valor_leido_en_memoria = NULL;
bool apagar_cpu = false;
bool es_contenido_leido = false;

//////////////////////////////////////// CICLO DE INSTRUCCIÓN //////////////////////////////////////////

instr_t* fetch(int conexion, t_proceso* proceso){
    log_info(logger_cpu, "## PID: %d - FETCH - Program Counter: %d", proceso->pid,proceso->pc); //LOG OBLIGATORIO   
    pedir_instruccion(proceso, conexion);
    pthread_mutex_lock(&mutex_proceso_actual); 
    pthread_mutex_unlock(&mutex_proceso_actual);
    sem_wait(&sem_valor_instruccion);
    return instr_a_ejecutar;
}

op_code decode(instr_t* instr){
    // log_trace(logger_cpu, "EL código de instrucción es %d ",instr->id);
    return instr->id;
}


void execute(instr_t* inst,op_code tipo_inst, t_proceso* proceso, int conexion, int socket_dispatch, int socket_interrupt){
    
        switch(tipo_inst){
            // INSTRUCIONES
            case NOOP:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: NOOP", proceso->pid); //LOG OBLIGATORIO
                // usleep(2000*1000);
                break;
            };
            case WRITE:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: WRITE - %s %s", proceso->pid,inst->param1,inst->param2); //LOG OBLIGATORIO
                write_inst(inst->param1,inst->param2,proceso,conexion);
                break;
            };
            case READ:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: READ - %s %s", proceso->pid,inst->param1,inst->param2); //LOG OBLIGATORIO
                read_inst(inst->param1,inst->param2,proceso,conexion); 
                break;
            };
            case GOTO:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: GOTO - %s", proceso->pid, inst->param1); //LOG OBLIGATORIO
                goto_inst(inst->param1, proceso, conexion);
                break;
            };

            // SYSCALLS
            case IO:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: IO - %s %s", proceso->pid, inst->param1, inst->param2); //LOG OBLIGATORIO
                io_syscall(inst->param1, inst->param2,socket_dispatch);
                break;
            };
            case INIT_PROC:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: INIT_PROC - %s %s", proceso->pid,inst->param1, inst->param2); //LOG OBLIGATORIO
                // usleep(1000*1000);
                init_proc_syscall(inst->param1, inst->param2, socket_dispatch);
                break;
            };
            case DUMP_MEMORY:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: DUMP_MEMORY", proceso->pid);                
                dump_memory_syscall(socket_dispatch);
                break;
            };
            case EXIT:{
                log_info(logger_cpu, "## PID: %u - Ejecutando: EXIT", proceso->pid);
                exit_syscall(socket_dispatch);  
                break;
            };
            default:
                log_trace(logger_cpu, "Hubo un error: instrucción no encontrada");
        }

}
void check_interrupt(int conexion_kernel){
    // log_trace(logger_cpu,"Verifico si hubo interrupción");    
  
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
    // log_trace(logger_cpu,"SOLICITANDO INSTRUCICON A MEM: PID=%d, PC=%d",proceso->pid, proceso->pc);  
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pid),  sizeof(uint32_t));
    agregar_a_paquete(paquete_pedido_instruccion,  &(proceso->pc),  sizeof(uint32_t));  
    pthread_mutex_unlock(&mutex_proceso_actual);
    enviar_paquete(paquete_pedido_instruccion, conexion); 
    eliminar_paquete(paquete_pedido_instruccion);
}

//////////////////////////////////////// INSTRUCCIONES //////////////////////////////////////////


void read_inst(char* dir_logica, char* tamanio, t_proceso* proceso, int conexion){ 
    uint32_t dir_fisica_result = 0, dir_log_num;
    dir_log_num = strtol(dir_logica, NULL, 10);
    uint32_t nro_pag = floor(dir_log_num / tam_pag);
    uint32_t desplazamiento = dir_log_num % tam_pag;
    int pos_pag_en_cache;
    uint32_t tamanio_num = (uint32_t) strtoul(tamanio, NULL, 10);

     //Chequeo si cache esta habilitada
    if (cache_habilitada) return read_en_cache(&nro_pag, &desplazamiento, tamanio, &pos_pag_en_cache);

    operar_en_memoria(&dir_fisica_result, &nro_pag, &desplazamiento, &tamanio_num, leer_en_memoria);
    sem_wait(&sem_leer_en_memoria);
    // Chequeo si hubo error al escribir en memoria
    if (error_escribir_en_memoria) return;

    pthread_mutex_lock(&mutex_valor_leido);
    log_info(logger_cpu, "## PID: %u - Acción: LEER - Dirección Física: %u - Valor: %s", proceso_actual->pid,dir_fisica_result, valor_leido_en_memoria); //LOG OBLIGATORIO
    pthread_mutex_unlock(&mutex_valor_leido);
}

void read_en_cache(uint32_t* nro_pag, uint32_t* desplazamiento, char* tamanio, int* pos_pag_en_cache){
    char* contenido_leido = NULL;
    
    // Compruebo si la página esta en la cache
    if (is_cache_hit(nro_pag, pos_pag_en_cache)) {
        contenido_leido = leer_pag_en_cache(desplazamiento, tamanio, cache[*pos_pag_en_cache].contenido);
        cache[*pos_pag_en_cache].uso = 1;
    } else {
        uint32_t dir_fisica_result;
        *desplazamiento = 0;
        operar_en_memoria(&dir_fisica_result, nro_pag, desplazamiento, &tam_pag, leer_en_memoria);
        sem_wait(&sem_leer_en_memoria);

        // Chequeo si hubo error al escribir en memoria
        if (error_escribir_en_memoria) return;

        guardar_contenido_en_cache(nro_pag, pos_pag_en_cache, valor_leido_en_memoria, desplazamiento);
        cache[*pos_pag_en_cache].modificado = 0;
        contenido_leido = leer_pag_en_cache(desplazamiento, tamanio, cache[*pos_pag_en_cache].contenido);
        uint32_t tamanio_num = (uint32_t) strtoul(tamanio, NULL, 10);
        contenido_leido[tamanio_num] = '\0';
        log_info(logger_cpu, "## PID: %u - Acción: LEER - Dirección Física: %u - Valor: %s", proceso_actual->pid,dir_fisica_result, contenido_leido); //LOG OBLIGATORIO
    }
    free(contenido_leido);

}

void write_inst(char* dir_logica, char* datos, t_proceso* proceso, int conexion){
    uint32_t dir_fisica_result = 0, dir_log_num;
    dir_log_num = strtol(dir_logica, NULL, 10);
    uint32_t nro_pag = floor(dir_log_num / tam_pag);
    uint32_t desplazamiento = dir_log_num % tam_pag;

    // Chequeo si cache esta habilitada
    if (cache_habilitada) return write_en_cache(&nro_pag, &desplazamiento, datos);

    operar_en_memoria(&dir_fisica_result, &nro_pag, &desplazamiento, datos, escribir_en_memoria);
    sem_wait(&sem_escribir_en_memoria);

    // Chequeo si hubo error al escribir en memoria
    if (error_escribir_en_memoria) return;
    
    log_info(logger_cpu, "## PID: %u - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", proceso_actual->pid,dir_fisica_result,datos); //LOG OBLIGATORIO
}

void write_en_cache(uint32_t* nro_pag, uint32_t* desplazamiento, char* datos){
    int pos_pag_en_cache;
    // Compruebo si la página esta en la cache
    if (is_cache_hit(nro_pag, &pos_pag_en_cache)) {
        escribir_pag_en_cache(desplazamiento, datos, cache[pos_pag_en_cache].contenido);
        cache[pos_pag_en_cache].uso = 1;
        cache[pos_pag_en_cache].modificado = 1;
    } else {
        uint32_t dir_fisica_result;
        uint32_t desplaza = 0;
        operar_en_memoria(&dir_fisica_result, nro_pag, &desplaza, &tam_pag, leer_en_memoria);
        sem_wait(&sem_leer_en_memoria);

        // Chequeo si hubo error al escribir en memoria
        if (error_escribir_en_memoria) return;
        pthread_mutex_lock(&mutex_valor_leido);
        if (strcmp(valor_leido_en_memoria, "") == 0){
            guardar_contenido_en_cache(nro_pag, &pos_pag_en_cache, datos, &desplaza);
            // log_trace(logger_cpu, "La página buscada aún vacía");
        } else {
            // log_trace(logger_cpu, "Valor de la página buscada: %s", valor_leido_en_memoria);
            guardar_contenido_en_cache(nro_pag, &pos_pag_en_cache, valor_leido_en_memoria, &desplaza);
        }
        pthread_mutex_unlock(&mutex_valor_leido);
        escribir_pag_en_cache(desplazamiento, datos, cache[pos_pag_en_cache].contenido);
        cache[pos_pag_en_cache].uso = 1;
        cache[pos_pag_en_cache].modificado = 1;
    }
}

void operar_en_memoria(uint32_t* dir_fisica_result, uint32_t* nro_pag, uint32_t* desplazamiento,  void* variable, void (*operacion)(uint32_t*, void*)){
    uint32_t marco_a_usar = -1;

    // Realizo todas las traducciones y comunicaciones con memoria necesarias
    realizar_traduccion(nro_pag, &marco_a_usar);

    // Chequeo si hubo errores
    if (error_contenido_pag_memoria || error_entrada_tp_memoria) return;

    // Calcular dirección física
    *dir_fisica_result = mmu_calcular_dir_fisica(desplazamiento, &marco_a_usar);

    // Realizo operación pasada por parámetro
    operacion(dir_fisica_result, variable);
}

void goto_inst(char *valor, t_proceso* proceso, int conexion){
    uint32_t valor_num = (uint32_t) strtoul(valor, NULL, 10);
    // log_trace(logger_cpu, "Muevo el PC de %d a %d", proceso->pc, valor_num);
    pthread_mutex_lock(&mutex_proceso_actual);
    proceso_actual->pc = valor_num;
    pthread_mutex_unlock(&mutex_proceso_actual);
    return;
}

instr_t* instruccion_deserializar(t_list* lista_paquete_inst, int* code_num){
    // log_trace(logger_cpu, "Paquete recibido, entró en %s", __func__);
    instr_t* instr_nueva = malloc(sizeof(instr_t));
    // log_trace(logger_cpu, "Instrucción recibida: %d", *code_num);
    armar_instr(instr_nueva, code_num, lista_paquete_inst);
	return instr_nueva;
}

void armar_instr(instr_t *instr, int *code_num, t_list* lista_paquete_inst){


    // Inicialización completa de la estructura
    instr->id = -1;
    instr->param1 = NULL;
    instr->param1Length = 0;
    instr->param2 = NULL;
    instr->param2Length = 0;
    char* valor;
    // Asignamos el ID de la instrucción
    instr->id = str_to_op_code(code_num);

    int tam_lista = list_size(lista_paquete_inst);
    int contador = 0;
    // Asignamos parámetros
    if (tam_lista == 0) {
        // log_trace(logger_cpu, "La instrucción no tiene parámetros");
        return;
    }
    while (contador < tam_lista) {
        valor = (char*) list_get(lista_paquete_inst, contador);
//         log_trace(logger_cpu, "Parámetro %d: %s", param_count + 1, token);
        switch (contador + 1) {
            case 1:
                instr->param1 = strdup(valor);
                instr->param1Length = strlen(valor);
                break;
            case 2:
                instr->param2 = strdup(valor);
                instr->param2Length = strlen(valor);
                break;
            default:
                log_trace(logger_cpu, "Parámetro extra ignorado: %s", valor);
                break;
        }
        contador++;
     }
    // log_trace(logger_cpu, "Los parámetros de la instrucción son: %s - %s", instr->param1, instr->param2);
}

op_code str_to_op_code(int* code_num) {

    op_code instruccion_a_devolver = -1;
    if (*code_num == NOOP) instruccion_a_devolver = NOOP;
    else if (*code_num == WRITE) instruccion_a_devolver = WRITE;
    else if (*code_num == READ) instruccion_a_devolver = READ;
    else if (*code_num == GOTO) instruccion_a_devolver = GOTO;
    else if (*code_num == IO) instruccion_a_devolver = IO;
    else if (*code_num == INIT_PROC) instruccion_a_devolver = INIT_PROC;
    else if (*code_num == DUMP_MEMORY) instruccion_a_devolver = DUMP_MEMORY;
    else if (*code_num == EXIT) instruccion_a_devolver = EXIT;
    else log_trace(logger_cpu, "Instrucción desconocida, código de operación: %d", *code_num);

    // log_trace(logger_cpu, "Código de instrucción devuelto: %d", instruccion_a_devolver);

    return instruccion_a_devolver;
}

void* recibir_buffer_instruccion(int* size, int socket_cliente, int* code_num)  
{
    void* buffer;

    recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
    // log_trace(logger_cpu, "EL size es: %d", *size);

    // El código de instrucción está al inicio del buffer
    int tam_buffer_real = *size - sizeof(int);
    *code_num = 0;

    buffer = malloc(tam_buffer_real);
    if (!buffer) {
        log_error(logger_cpu, "malloc falló con size=%d", tam_buffer_real);
        return NULL;
    }

    // Primero recibimos el código
    recv(socket_cliente, code_num, sizeof(int), MSG_WAITALL);
    // Luego el resto del buffer
    recv(socket_cliente, buffer, tam_buffer_real, MSG_WAITALL);

    return buffer;
}

t_list* recibir_paquete_instruccion(int socket_cliente, int* code_num) 
{
    int size;
    int desplazamiento = 0;
    void* buffer;
    t_list* valores = list_create();
    int tamanio;

    buffer = recibir_buffer_instruccion(&size, socket_cliente, code_num);
    if (!buffer) return valores;

    int tam_buffer_real = size - sizeof(int);

    while (desplazamiento < tam_buffer_real)
    {
        memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        if (desplazamiento + tamanio > tam_buffer_real) {
            // log_error(logger_cpu, "Tamaño inválido: tamanio=%d, desplazamiento=%d, buffer_real=%d", tamanio, desplazamiento, tam_buffer_real);
            break;
        }

        char* valor = malloc(tamanio +1);
        memcpy(valor, buffer + desplazamiento, tamanio);
        valor[tamanio] = '\0';
        desplazamiento += tamanio;

        list_add(valores, valor);
    }

    free(buffer);
    return valores;    
}


void free_instr(instr_t *instr) {
    if (instr == NULL) return;

    // log_trace(logger_cpu, "Liberando memoria de instr_t...");
    if (instr->param1) { free(instr->param1); instr->param1 = NULL; }
    if (instr->param2) { free(instr->param2); instr->param2 = NULL; }

    free(instr);
    // log_trace(logger_cpu, "instr_t liberado correctamente.");
}



//////////////////////////////////////// SYSCALLS //////////////////////////////////////////

void dump_memory_syscall(int socket_dispatch){

    t_paquete* paquete_dump_memory;   
    paquete_dump_memory = crear_paquete(PEDIDO_MEMORY_DUMP);
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_dump_memory, &proceso_actual->pid, sizeof(uint32_t));
    agregar_a_paquete(paquete_dump_memory, &proceso_actual->pc, sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    enviar_paquete(paquete_dump_memory, socket_dispatch); 
    eliminar_paquete(paquete_dump_memory);  
}

void io_syscall(char* dispositivo, char* tiempo, int socket_dispatch) {
    t_paquete* paquete_io = crear_paquete(IO_EJECUTAR);
    char* endptr;
    uint32_t tiempo_num = (uint32_t)strtoul(tiempo, &endptr, 10);
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_io, &proceso_actual->pid, sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_io, &tiempo_num, sizeof(uint32_t));
    uint32_t len_dispositivo = strlen(dispositivo) + 1;
    agregar_a_paquete(paquete_io, dispositivo, len_dispositivo);
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_io, &proceso_actual->pc, sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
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
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_create_process,  &proceso_actual->pid,  sizeof(uint32_t)); 
    pthread_mutex_unlock(&mutex_proceso_actual);
    enviar_paquete(paquete_create_process, socket_dispatch); 
    eliminar_paquete(paquete_create_process);
}

void exit_syscall(int conexion_kernel){
    t_paquete* paquete_process_exit_kernel;   
    paquete_process_exit_kernel = crear_paquete(PROCESO_SALIR); 
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_process_exit_kernel,  &proceso_actual->pid,  sizeof(uint32_t)); 
    pthread_mutex_unlock(&mutex_proceso_actual);  
    enviar_paquete(paquete_process_exit_kernel, conexion_kernel); 
    eliminar_paquete(paquete_process_exit_kernel);    
}

bool es_syscall_bloqueante(op_code tipo_instr){
    return tipo_instr == IO ||
           tipo_instr == DUMP_MEMORY;
}

////////////////////////////////  CONEXIÓN MEMORIA //////////////////////////////////////////

void mmu_calcular_marco(uint32_t* nro_pag){

    uint32_t entrada_nivel_x, i = 1;
    while(i <= cantidad_niveles_tp){
        entrada_nivel_x = ((uint32_t)floor(*nro_pag/pow(entradas_por_tabla, cantidad_niveles_tp - i)))%entradas_por_tabla;
        pedir_entrada_a_memoria(&entrada_nivel_x, &i);
        sem_wait(&sem_entrada_tp);
        if (error_entrada_tp_memoria) return;
        i++;
    }
    pthread_mutex_lock(&mutex_marco_pedido);
    log_info(logger_cpu, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", proceso_actual->pid, *nro_pag, marco_pedido_a_mem);
    pthread_mutex_unlock(&mutex_marco_pedido);
    return;
}

uint32_t mmu_calcular_dir_fisica(uint32_t* desplazamiento, uint32_t* marco_a_usar){
     return tam_pag * *marco_a_usar + *desplazamiento;
}

// TLB
void iniciar_tlb(void){
    sem_wait(&sem_valor_tam_pag);
    tlb = malloc(sizeof(t_tlb) * cfg_cpu->ENTRADAS_TLB);
    for (int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        tlb[i].validez = 0;
    }
    tlb_habilitada = true;
    // log_trace(logger_cpu, "TLB habilitada e inicializada con %d entradas", cfg_cpu->ENTRADAS_TLB);
}

bool is_tlb_hit(uint32_t* nro_pag, uint32_t* marco_tlb){
    for (int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        if (tlb[i].validez == 1 && tlb[i].pagina == *nro_pag) {
            log_info(logger_cpu, "PID: %d - TLB HIT - Pagina: %d", proceso_actual->pid, *nro_pag); //LOG OBLIGATORIO
            *marco_tlb = tlb[i].marco;
            log_info(logger_cpu, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", proceso_actual->pid, *nro_pag, *marco_tlb);
            // Si el algoritmo de reemplazo es LRU, guardo la referencia a la página
            if (strcmp(cfg_cpu->REEMPLAZO_TLB, "LRU") == 0) tlb[i].instante = time(NULL);
            return true;
        }
    }
    log_info(logger_cpu, "PID: %d - TLB MISS - Pagina: %d", proceso_actual->pid, *nro_pag); //LOG OBLIGATORIO
    return false;
}

bool is_tlb_full(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar){
    bool entrada_encontrada = false;
    int entrada = 0;
    while (!entrada_encontrada && entrada < cfg_cpu->ENTRADAS_TLB) {
        if (tlb[entrada].validez == 0){
            log_trace(logger_cpu, "Agrego página %d a TLB", *pag_a_guardar);
            agregar_a_tlb(pag_a_guardar, marco_a_guardar, &entrada);
            entrada_encontrada = true;
            return false;
        }
        entrada++;
    }
    log_trace(logger_cpu, "TLB llena");
    return true;
}

void agregar_a_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar, int* entrada){
    tlb[*entrada].pagina = *pag_a_guardar;
    tlb[*entrada].marco = *marco_a_guardar;
    tlb[*entrada].validez = 1;
    tlb[*entrada].instante = time(NULL);
}


void guardar_marco_en_tlb(uint32_t* nro_pag){
    pthread_mutex_lock(&mutex_marco_pedido);
    if (is_tlb_full(nro_pag, &marco_pedido_a_mem)) reemplazar_en_tlb(nro_pag, &marco_pedido_a_mem);
    pthread_mutex_unlock(&mutex_marco_pedido);
}

void reemplazar_en_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar){
    if(strcmp(cfg_cpu->REEMPLAZO_TLB, "FIFO") == 0) return ejecutar_algoritmo_tlb(pag_a_guardar, marco_a_guardar);
    if(strcmp(cfg_cpu->REEMPLAZO_TLB, "LRU") == 0) return ejecutar_algoritmo_tlb(pag_a_guardar, marco_a_guardar);
    
    log_warning(logger_cpu, "Algoritmo de reemplazo desconocido");
}

void ejecutar_algoritmo_tlb(uint32_t* pag_a_guardar, uint32_t* marco_a_guardar){
    int pos_pag;
    t_tlb pag_a_reemplazar = busqueda_lineal_tlb(&pos_pag);
    log_trace(logger_cpu, "Remplazo de página %d por página %d en TLB", pag_a_reemplazar.pagina, *pag_a_guardar);
    agregar_a_tlb(pag_a_guardar, marco_a_guardar, &pos_pag);
    return;
}

t_tlb busqueda_lineal_tlb(int* pos_pag){
    t_tlb pag_a_reemplazar = tlb[0];
    *pos_pag = 0;
    for (int i = 1; i < cfg_cpu->ENTRADAS_TLB; i++){
        if (tlb[i].instante < pag_a_reemplazar.instante){
            pag_a_reemplazar = tlb[i];
            *pos_pag = i;
        }
    } 
    return pag_a_reemplazar;
}

void vaciar_tlb(void){
    for(int i = 0; i < cfg_cpu->ENTRADAS_TLB; i++){
        tlb[i].validez = 0;
    }
    // log_trace(logger_cpu, "TLB vaciada con éxito");
}


// CACHE
void iniciar_cache(void){
    sem_wait(&sem_valor_tam_pag);
    cache = malloc(sizeof(t_cache) * cfg_cpu->ENTRADAS_CACHE);
    for (int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        cache[i].pagina = 0;
        cache[i].contenido = malloc(tam_pag);
        memset(cache[i].contenido, 0, tam_pag);
        cache[i].modificado = 0;
        cache[i].validez = 0;
        cache[i].uso = 0;
    }
    cache_habilitada = true;
    // log_trace(logger_cpu, "CACHE habilitada e inicializada con %d entradas", cfg_cpu->ENTRADAS_CACHE);
    puntero_cache = 0;
    // log_trace(logger_cpu, "Puntero apuntando a la cima de la cache");
}

bool is_cache_hit(uint32_t* nro_pag, int* pos){

    // log_trace(logger_cpu,"Aplico retardo: %d ms", cfg_cpu->RETARDO_CACHE);
    aplicar_retardo(cfg_cpu->RETARDO_CACHE);

    for (int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        if (cache[i].validez == 1 && cache[i].pagina == *nro_pag){
            *pos = i;
            log_info(logger_cpu, "PID: %u - Cache Hit - Pagina: %u", proceso_actual->pid, *nro_pag);
            return true;
        }
    }
    log_info(logger_cpu, "PID: %u - Cache Miss - Pagina: %u", proceso_actual->pid, *nro_pag);
    return false;
}

bool is_cache_full(uint32_t* nro_pag, char* contenido, int* pos_pag_en_cache, uint32_t* desplazamiento){
     for(int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        if(cache[i].validez == 0){
            *pos_pag_en_cache = i;
            agregar_a_cache(nro_pag, contenido, i, desplazamiento);
            return false;
        }
    }
    return true;
}

void aplicar_retardo(int valor){

    usleep(valor*1000);
}

void reemplazar_en_cache(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento){
    if(strcmp(cfg_cpu->REEMPLAZO_CACHE, "CLOCK") == 0) return ejecutar_algoritmo_clock(pag_a_guardar, contenido_a_guardar, pos_pag_en_cache, desplazamiento);
    if(strcmp(cfg_cpu->REEMPLAZO_CACHE, "CLOCK-M") == 0) return ejecutar_algoritmo_clock_m(pag_a_guardar, contenido_a_guardar, pos_pag_en_cache, desplazamiento);
    
    log_warning(logger_cpu, "Algoritmo de reemplazo desconocido");
}

void agregar_a_cache(uint32_t* pag_a_guardar, char* contenido_a_guardar, int pos_pag_en_cache, uint32_t* desplazamiento){
    // Validaciones
    if(pos_pag_en_cache < 0 || pos_pag_en_cache >= cfg_cpu->ENTRADAS_CACHE){
        log_error(logger_cpu, "Índice de caché inválido: %d", pos_pag_en_cache);
        return;
    }
    
    size_t len = strlen(contenido_a_guardar);
    
    // Actualizar entrada
    cache[pos_pag_en_cache].pagina = *pag_a_guardar;
    cache[pos_pag_en_cache].validez = 1;
    cache[pos_pag_en_cache].uso = 1;
    
    // log_trace(logger_cpu, "EL contenido a guardar es: %s, largo contenido: %zu, la posicion: %d, desplazamiento: %d", contenido_a_guardar,len, pos_pag_en_cache, *desplazamiento);

    // Reseteo contenido
    memset(cache[pos_pag_en_cache].contenido, 0, tam_pag);

    // Copiar contenido
    memcpy(cache[pos_pag_en_cache].contenido + *desplazamiento, contenido_a_guardar, len);

    log_info(logger_cpu, "PID: %u - Cache Add - Pagina: %u", proceso_actual->pid, *pag_a_guardar);

    // Pone modificado a 1, excepto cuando se guarda en cache contenido que viene de memoria
    if (es_contenido_leido) {
        es_contenido_leido = false;
        return;
    } 
    
    // cache[pos_pag_en_cache].modificado = 1;
}

void ejecutar_algoritmo_clock(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento){
    bool victima_encontrada = false;
    
    while(!victima_encontrada){
        if (cache[puntero_cache].uso == 0 && cache[puntero_cache].validez == 1){
            if (cache[puntero_cache].modificado == 1) volcar_contenido_cache();
            victima_encontrada = true;
            *pos_pag_en_cache = puntero_cache;
        }
        if (cache[puntero_cache].uso == 1) cache[puntero_cache].uso = 0;
        
        actualizar_puntero_cache();
    }
    agregar_a_cache(pag_a_guardar, contenido_a_guardar, *pos_pag_en_cache, desplazamiento);
}

void ejecutar_algoritmo_clock_m(uint32_t* pag_a_guardar, char* contenido_a_guardar, int* pos_pag_en_cache, uint32_t* desplazamiento) {
    bool victima_encontrada = false;
    int vueltas = 0;

    while (!victima_encontrada) {
        // Primer ciclo: buscar (uso = 0, modificado = 0)
        for (int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++) {
            if (cache[puntero_cache].validez &&
                cache[puntero_cache].uso == 0 &&
                cache[puntero_cache].modificado == 0) {

                *pos_pag_en_cache = puntero_cache;
                agregar_a_cache(pag_a_guardar, contenido_a_guardar, *pos_pag_en_cache, desplazamiento);
                victima_encontrada = true;

                actualizar_puntero_cache();
                return;
            }
            actualizar_puntero_cache();
        }

        // Segundo ciclo: buscar (uso = 0, modificado = 1)
        for (int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++) {
            if (cache[puntero_cache].validez &&
                cache[puntero_cache].uso == 0 &&
                cache[puntero_cache].modificado == 1) {

                volcar_contenido_cache(&cache[puntero_cache]);  // volcar la página a memoria
                *pos_pag_en_cache = puntero_cache;
                agregar_a_cache(pag_a_guardar, contenido_a_guardar, *pos_pag_en_cache, desplazamiento);
                victima_encontrada = true;

                actualizar_puntero_cache();
                return;
            }

            // Dar segunda oportunidad a los que tienen uso = 1
            if (cache[puntero_cache].uso == 1)
                cache[puntero_cache].uso = 0;

            actualizar_puntero_cache();
        }

        // Si llegó hasta acá sin encontrar víctima, da otra vuelta
        vueltas++;
        if (vueltas > 2 * cfg_cpu->ENTRADAS_CACHE) {
            // Por si hay error lógico, para no quedar en bucle infinito
            log_error(logger_cpu, "No se encontró víctima en CLOCK-M modificado después de 2 vueltas");
            exit(1);
        }
    }
}

void escribir_pag_en_cache(uint32_t *desplazamiento, char* valor_a_escribir, char* contenido) {
    size_t tam_valor_a_escribir = strlen(valor_a_escribir);

    if (*desplazamiento + tam_valor_a_escribir > tam_pag) {
        log_trace(logger_cpu, "El tamaño de los valores a escribir excede el tamaño de página");
        return;
    }

    // Sobreescribo el contenido desde el desplazamiento
    memcpy(
        contenido + *desplazamiento, 
        valor_a_escribir, 
        tam_valor_a_escribir
    );
}

char* leer_pag_en_cache(uint32_t* desplazamiento, char* tamanio, char* contenido){
    char* endptr;
    size_t tam_contenido_leido = (uint32_t) strtoul(tamanio, &endptr, 10);
    char* contenido_leido = malloc(tam_contenido_leido);

    if (*desplazamiento + tam_contenido_leido > tam_pag) {
        log_trace(logger_cpu, "El tamaño de los valores a escribir excede el tamaño de página");
        return NULL;
    }

    memcpy(contenido_leido, contenido + *desplazamiento, tam_contenido_leido);

    return contenido_leido;
}

void vaciar_cache(void){
    for(int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        if (cache[i].modificado == 1) {
            uint32_t marco;
            realizar_traduccion(&(cache[i].pagina), &marco);
            uint32_t desp = 0;
            uint32_t dir_fi = mmu_calcular_dir_fisica(&desp, &marco);
            char* contenido_a_pasar = malloc(tam_pag+1);
            memcpy(contenido_a_pasar, cache[i].contenido, tam_pag);
            contenido_a_pasar[tam_pag] = '\0';
            escribir_en_memoria(&dir_fi, cache[i].contenido);
            sem_wait(&sem_escribir_en_memoria);
            free(contenido_a_pasar);
        }
        cache[i].modificado = 0;
        cache[i].validez = 0;
        cache[i].uso = 0;
    }
    // log_trace(logger_cpu, "Cache vaciada con éxito");
}

void volcar_contenido_cache(){
    uint32_t marco;
    realizar_traduccion(&(cache[puntero_cache].pagina), &marco);
    uint32_t desp = 0;
    uint32_t dir_fi = mmu_calcular_dir_fisica(&desp, &marco);
    char* contenido_a_pasar = malloc(tam_pag+1);
    memcpy(contenido_a_pasar, cache[puntero_cache].contenido, tam_pag);
    contenido_a_pasar[tam_pag] = '\0';
    escribir_en_memoria(&dir_fi, cache[puntero_cache].contenido);
    sem_wait(&sem_escribir_en_memoria);
    free(contenido_a_pasar);
    pthread_mutex_lock(&mutex_marco_pedido);
    log_info(logger_cpu, "PID: %u - Memory Update - Página: %u - Frame: %u", proceso_actual->pid, cache[puntero_cache].pagina, marco_pedido_a_mem);
    pthread_mutex_unlock(&mutex_marco_pedido);
}


void guardar_contenido_en_cache(uint32_t* nro_pag, int* pos_pag_en_cache, char* contenido, uint32_t* desplazamiento){
    if (is_cache_full(nro_pag, contenido, pos_pag_en_cache, desplazamiento)){
        reemplazar_en_cache(nro_pag, contenido, pos_pag_en_cache, desplazamiento);
    }
}

void actualizar_puntero_cache(){
    if (puntero_cache < cfg_cpu->ENTRADAS_CACHE - 1) 
        puntero_cache++;
    else 
        puntero_cache = 0;
}

void realizar_traduccion(uint32_t* nro_pag, uint32_t* marco_a_usar){

    // Chequeo que si el marco esta en la tlb
    if (tlb_habilitada && is_tlb_hit(nro_pag, marco_a_usar))return;
    
    // Utilizo MMU
    mmu_calcular_marco(nro_pag);
    if (error_entrada_tp_memoria) return;
    pthread_mutex_lock(&mutex_marco_pedido);
    *marco_a_usar = marco_pedido_a_mem;
    pthread_mutex_unlock(&mutex_marco_pedido);

    // Guardo marco en TLB
    if (tlb_habilitada) guardar_marco_en_tlb(nro_pag);
}

////////////////////////////////  COMUNICACIÓN MEMORIA  //////////////////////////////////////////

void pedir_entrada_a_memoria(uint32_t* entrada_nivel_x, uint32_t* nivel){
        
    t_paquete* paquete_pedido_entrada_memoria;
    paquete_pedido_entrada_memoria = crear_paquete(SOLICITUD_ENTRADA_TP);
    pthread_mutex_lock(&mutex_proceso_actual); 
    agregar_a_paquete(paquete_pedido_entrada_memoria, &proceso_actual->pid, sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_pedido_entrada_memoria, entrada_nivel_x, sizeof(uint32_t));  
    agregar_a_paquete(paquete_pedido_entrada_memoria, nivel, sizeof(uint32_t));
    enviar_paquete(paquete_pedido_entrada_memoria, socket_memoria); 
    eliminar_paquete(paquete_pedido_entrada_memoria);
}

void escribir_en_memoria(uint32_t* dir_fi, void* param){
    char* datos = (char*) param; 
    t_paquete* paquete_escribir_en_memoria = crear_paquete(ESCRIBIR_EN_MEMORIA);
    pthread_mutex_lock(&mutex_proceso_actual); 
    agregar_a_paquete(paquete_escribir_en_memoria, &proceso_actual->pid,  sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_escribir_en_memoria, dir_fi,  sizeof(uint32_t));
    uint32_t tam_datos = strlen(datos);
    agregar_a_paquete(paquete_escribir_en_memoria, &tam_datos,  sizeof(uint32_t));
    agregar_a_paquete(paquete_escribir_en_memoria, datos,  tam_datos);    
    enviar_paquete(paquete_escribir_en_memoria, socket_memoria);
    log_trace(logger_cpu, "Se envian los datos %s a memoria", datos);
    eliminar_paquete(paquete_escribir_en_memoria);
}

void leer_en_memoria(uint32_t* dir_fi, void* tamanio_num){
    uint32_t tamanio = *(uint32_t*) tamanio_num; 
    // log_trace(logger_cpu, "Direccion fisica: %d", *dir_fi);
    t_paquete* paquete_leer_en_memoria = crear_paquete(LEER_EN_MEMORIA);
    pthread_mutex_lock(&mutex_proceso_actual); 
    agregar_a_paquete(paquete_leer_en_memoria, &proceso_actual->pid,  sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_leer_en_memoria, dir_fi,  sizeof(uint32_t));
    agregar_a_paquete(paquete_leer_en_memoria, &tamanio, sizeof(uint32_t));    
    enviar_paquete(paquete_leer_en_memoria, socket_memoria);
    eliminar_paquete(paquete_leer_en_memoria);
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

void devolver_proceso_a_kernel(){
    t_paquete* paquete_devolver_proceso = crear_paquete(PROCESO_DEVUELTO);
    pthread_mutex_lock(&mutex_proceso_actual);
    agregar_a_paquete(paquete_devolver_proceso, &proceso_actual->pid, sizeof(uint32_t));
    agregar_a_paquete(paquete_devolver_proceso, &proceso_actual->pc, sizeof(uint32_t));
    pthread_mutex_unlock(&mutex_proceso_actual);
    enviar_paquete(paquete_devolver_proceso, socket_kernel_dispatch);
    eliminar_paquete(paquete_devolver_proceso);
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

void actualizar_program_counter(void){
    pthread_mutex_lock(&mutex_proceso_actual);
    proceso_actual->pc += 1;
    pthread_mutex_unlock(&mutex_proceso_actual);
}

void liberar_variable(char* var){
    free(var);
    var = NULL;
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

void cortar_ciclo(void){
    fin_ciclo = true;
}

void liberar_cpu(void){
    if (cache_habilitada) {
        log_trace(logger_cpu, "Vaciando CACHE");
        vaciar_cache();
    }
    if (tlb_habilitada){
        log_trace(logger_cpu, "Vaciando TLB");
        vaciar_tlb();
    }
}


////////////////////////////////  HANDSHAKES //////////////////////////////////////////

bool realizar_handshake_con_memoria (int socket_cliente){
    
    if (send(socket_cliente, &handshake_cpu, sizeof(uint32_t), 0) == -1) {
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

    int cod_op;

    if (recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) <= 0) {
        printf("Error o desconexión al leer cod_op\n");
        close(socket_cliente);
        return false;
    }
    // Recibir datos de memoria
    t_list* paquete_handshake_memoria = recibir_paquete(socket_cliente);

    if (paquete_handshake_memoria == NULL) {
        log_error(logger_cpu, "Error: paquete_handshake_memoria vino NULL");
        close(socket_cliente);
        list_destroy_and_destroy_elements(paquete_handshake_memoria, free);
        return false;
    }
    if (list_size(paquete_handshake_memoria) != 3) {
        log_error(logger_cpu, "Error: el paquete_handshake_memoria no tiene 3 elementos, tiene: %d", list_size(paquete_handshake_memoria));
        close(socket_cliente);
        list_destroy_and_destroy_elements(paquete_handshake_memoria, free);
        return false;
    }

    tam_pag = *(uint32_t*)list_get(paquete_handshake_memoria, 0);
    entradas_por_tabla = *(uint32_t*)list_get(paquete_handshake_memoria, 1);
    cantidad_niveles_tp = *(uint32_t*)list_get(paquete_handshake_memoria, 2);

    //Avisto que ya tengo el valor de tam_pag para iniciar cache y tlb
    sem_post(&sem_valor_tam_pag);
    sem_post(&sem_valor_tam_pag);

    // log_trace(logger_cpu, "Los valores recibidos en handshake-memoria tam_pag: %d, cantidad_niveles_pag: %d y cantidad_niveles_tp: %d", tam_pag, entradas_por_tabla, cantidad_niveles_tp);
    list_destroy_and_destroy_elements(paquete_handshake_memoria, free);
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
    // Liberar semáforos y mutex
    // Liberar variables
    pthread_mutex_lock(&mutex_contenido_recibido);
    if (contenido_recibido != NULL) liberar_variable(contenido_recibido);
    pthread_mutex_unlock(&mutex_contenido_recibido);
    pthread_mutex_lock(&mutex_valor_leido);
    if (valor_leido_en_memoria != NULL) liberar_variable(valor_leido_en_memoria);
    pthread_mutex_lock(&mutex_valor_leido);

    free(proceso_actual);
    // Liberar config y logger(declarados en init_cpu)
    liberar_sem_mutex();
    cerrar_programa();
}

void liberar_sem_mutex(){
    sem_destroy(&sem_inicio_ejecucion);
    sem_destroy(&sem_interrupcion_kernel);
    sem_destroy(&sem_check_interrupcion_kernel);
    sem_destroy(&sem_nuevo_proceso);
    sem_destroy(&sem_valor_instruccion);
    sem_destroy(&sem_conexion_dispatch_iniciada);
    sem_destroy(&sem_conexion_interrupt_iniciada);
    sem_destroy(&sem_conexion_memoria);
    sem_destroy(&sem_esperando_write_mem);
    sem_destroy(&sem_esperando_read_mem);
    sem_destroy(&sem_contenido_pag);
    sem_destroy(&sem_entrada_tp);
    sem_destroy(&sem_escribir_en_memoria);
    sem_destroy(&sem_leer_en_memoria);
    pthread_mutex_destroy(&mutex_interrupcion_kernel);
    pthread_mutex_destroy(&mutex_proceso_interrumpido_actual);
    pthread_mutex_destroy(&mutex_proceso_actual);
}

void liberar_configuracion(void) {
    free(cfg_cpu->IP_MEMORIA);
    free(cfg_cpu->PUERTO_MEMORIA);
    free(cfg_cpu->IP_KERNEL);
    free(cfg_cpu->PUERTO_KERNEL_DISPATCH);
    free(cfg_cpu->PUERTO_KERNEL_INTERRUPT);
    free(cfg_cpu->REEMPLAZO_TLB);
    free(cfg_cpu->REEMPLAZO_CACHE);
    free(cfg_cpu->LOG_LEVEL);
}