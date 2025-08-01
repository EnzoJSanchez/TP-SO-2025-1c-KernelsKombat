#include "../include/init_cpu.h"

t_log *logger_cpu; // Definición de la variable global
t_config_cpu *cfg_cpu;  //Definición global del config
t_config *file_cfg_cpu;

char *path_config;
bool fin_ciclo = false;
bool interrupcion_kernel;
int socket_kernel_dispatch = -1;
int socket_kernel_interrupt = -1;
int socket_memoria = -1;
// int rta_resize;
char* cpu_nombre;

instr_t *instr_a_ejecutar;



//////////////////////////////////////// SEMÁFOROS //////////////////////////////////////////

sem_t sem_inicio_ejecucion;
sem_t sem_interrupcion_kernel;
sem_t sem_check_interrupcion_kernel;
sem_t sem_nuevo_proceso;
sem_t sem_valor_instruccion;
sem_t sem_conexion_dispatch_iniciada;
sem_t sem_conexion_interrupt_iniciada;
sem_t sem_conexion_memoria;
sem_t sem_esperando_write_mem;
sem_t sem_esperando_read_mem;
sem_t sem_contenido_pag;
sem_t sem_entrada_tp;
sem_t sem_escribir_en_memoria;
sem_t sem_leer_en_memoria;
sem_t sem_esperar_conexion_dispatch;
sem_t sem_valor_tam_pag;
pthread_mutex_t mutex_proceso_actual;
pthread_mutex_t mutex_proceso_interrumpido_actual;
pthread_mutex_t mutex_interrupcion_kernel;
pthread_mutex_t mutex_instruccion;
pthread_mutex_t mutex_valor_leido;
pthread_mutex_t mutex_marco_pedido;
pthread_mutex_t mutex_contenido_recibido;

void iniciar_semaforos(void){
    sem_init(&sem_inicio_ejecucion, 0, 0);
    sem_init(&sem_interrupcion_kernel, 0, 0);
    sem_init(&sem_check_interrupcion_kernel, 0, 0);
    sem_init(&sem_nuevo_proceso, 0, 1);
    sem_init(&sem_valor_instruccion, 0, 0);
    sem_init(&sem_conexion_dispatch_iniciada, 0, 0);
    sem_init(&sem_conexion_interrupt_iniciada, 0, 0);
    sem_init(&sem_conexion_memoria, 0, 0);
    sem_init(&sem_esperando_write_mem, 0, 0);
    sem_init(&sem_esperando_read_mem, 0, 0);
    sem_init(&sem_contenido_pag, 0, 0);
    sem_init(&sem_entrada_tp, 0, 0);
    sem_init(&sem_escribir_en_memoria, 0, 0);
    sem_init(&sem_leer_en_memoria, 0, 0);
    sem_init(&sem_esperar_conexion_dispatch, 0, 0);
    sem_init(&sem_valor_tam_pag, 0, 0);
    pthread_mutex_init(&mutex_interrupcion_kernel, NULL);
    pthread_mutex_init(&mutex_proceso_interrumpido_actual, NULL);
    pthread_mutex_init(&mutex_proceso_actual, NULL);
    pthread_mutex_init(&mutex_instruccion, NULL);
    pthread_mutex_init(&mutex_valor_leido, NULL);
    pthread_mutex_init(&mutex_marco_pedido, NULL);
    pthread_mutex_init(&mutex_contenido_recibido, NULL);

}

t_config_cpu *cfg_cpu_start()
{
    t_config_cpu *cfg = malloc(sizeof(t_config_cpu));
    return cfg;
}

int checkProperties(char *path_config) {
    // config validañ
    t_config *config = config_create(path_config);
    if (config == NULL) {
        log_error(logger_cpu, "Ocurrió un error al intentar abrir el archivo config");
        return false;
    }

    char *properties[] = {
            "IP_MEMORIA",
            "PUERTO_MEMORIA",
            "IP_KERNEL",
            "PUERTO_KERNEL_DISPATCH",
            "PUERTO_KERNEL_INTERRUPT",
            "ENTRADAS_TLB",
            "REEMPLAZO_TLB",
            "ENTRADAS_CACHE",
            "REEMPLAZO_CACHE",
            "RETARDO_CACHE",
            "LOG_LEVEL",
            NULL // ?
            };

    // Falta alguna propiedad
    if (!config_has_all_properties(config, properties)) {
        log_error(logger_cpu, "Propiedades faltantes en el archivo de configuracion");
        config_destroy(config);
        return false;
    }

    config_destroy(config);

    return true;
}

int cargar_configuracion(char *path) {

    file_cfg_cpu = config_create(path);

    if (file_cfg_cpu == NULL){
		log_error(logger_cpu, "No se puedo abrir el archivo de configuración.");
		config_destroy(file_cfg_cpu);
		return false;
	};

    cfg_cpu->IP_MEMORIA = strdup(config_get_string_value(file_cfg_cpu, "IP_MEMORIA"));
    log_trace(logger_cpu, "IP_MEMORIA cargado correctamente: %s", cfg_cpu->IP_MEMORIA);

    cfg_cpu->PUERTO_MEMORIA = strdup(config_get_string_value(file_cfg_cpu, "PUERTO_MEMORIA"));
    log_trace(logger_cpu, "PUERTO_MEMORIA cargado correctamente: %s", cfg_cpu->PUERTO_MEMORIA);

    cfg_cpu->IP_KERNEL = strdup(config_get_string_value(file_cfg_cpu, "IP_KERNEL"));
    log_trace(logger_cpu, "IP_KERNEL cargado correctamente: %s", cfg_cpu->IP_KERNEL);

    cfg_cpu->PUERTO_KERNEL_DISPATCH = strdup(config_get_string_value(file_cfg_cpu, "PUERTO_KERNEL_DISPATCH"));
    log_trace(logger_cpu, "PUERTO_KERNEL_DISPATCH cargado correctamente: %s", cfg_cpu->PUERTO_KERNEL_DISPATCH);

    cfg_cpu->PUERTO_KERNEL_INTERRUPT = strdup(config_get_string_value(file_cfg_cpu, "PUERTO_KERNEL_INTERRUPT"));
    log_trace(logger_cpu, "PUERTO_KERNEL_INTERRUPT cargado correctamente: %s", cfg_cpu->PUERTO_KERNEL_INTERRUPT);

    cfg_cpu->ENTRADAS_TLB = config_get_int_value(file_cfg_cpu, "ENTRADAS_TLB");
    log_trace(logger_cpu, "ENTRADAS_TLB cargado correctamente: %d", cfg_cpu->ENTRADAS_TLB);

    cfg_cpu->REEMPLAZO_TLB = strdup(config_get_string_value(file_cfg_cpu, "REEMPLAZO_TLB"));
    log_trace(logger_cpu, "REEMPLAZO_TLB cargado correctamente: %s", cfg_cpu->REEMPLAZO_TLB);

    cfg_cpu->ENTRADAS_CACHE = config_get_int_value(file_cfg_cpu, "ENTRADAS_CACHE");
    log_trace(logger_cpu, "ENTRADAS_CACHE cargado correctamente: %d", cfg_cpu->ENTRADAS_CACHE);

    cfg_cpu->REEMPLAZO_CACHE = strdup(config_get_string_value(file_cfg_cpu, "REEMPLAZO_CACHE"));
    log_trace(logger_cpu, "REEMPLAZO_CACHE cargado correctamente: %s", cfg_cpu->REEMPLAZO_CACHE);

    cfg_cpu->RETARDO_CACHE = config_get_int_value(file_cfg_cpu, "RETARDO_CACHE");

    cfg_cpu-> LOG_LEVEL = strdup(config_get_string_value(file_cfg_cpu, "LOG_LEVEL"));
    log_trace(logger_cpu, "LOG LEVEL cargado correctamente: %s", cfg_cpu->LOG_LEVEL);

    log_trace(logger_cpu, "Archivo de configuracion cargado correctamente");
    config_destroy(file_cfg_cpu);
    return true;
}

int init(char *path_config) {
    //inicializo estructura de configuracion
    cfg_cpu = cfg_cpu_start();
    t_config *config_previo = config_create(path_config);

    char * nombre_log = conseguir_nombre_log();

    if (!config_has_property(config_previo, "LOG_LEVEL")) {
        fprintf(stderr, "No se encontró LOG_LEVEL en el archivo de configuración/n");
        return false;
    }

    logger_cpu = log_create(nombre_log, "CPU", true, log_level_from_string(config_get_string_value(config_previo, "LOG_LEVEL")));
    if (logger_cpu == NULL) {
        log_error(logger_cpu, "No se pudo crear el logger");
        return false;
    }

    iniciar_semaforos();
    instr_a_ejecutar = malloc(sizeof(instr_t));
    instr_a_ejecutar->param1 = NULL;
    instr_a_ejecutar->param2 = NULL;
    
    free(nombre_log);
    config_destroy(config_previo);
    return checkProperties(path_config);
}

char * conseguir_nombre_log(){
    const char* extension = ".log";
    
    char * nombre_log = malloc(strlen(extension)+ strlen(cpu_nombre) + 1);
    if (nombre_log == NULL) {
        fprintf(stderr, "Error al reservar memoria para el nombre del log\n");
        exit(EXIT_FAILURE);
    }
    
    strcpy(nombre_log, cpu_nombre);
    strcat(nombre_log, extension);
    return nombre_log;
}

void inicializar_estructuras(){
    if (cfg_cpu->ENTRADAS_TLB > 0) iniciar_tlb();
    if (cfg_cpu->ENTRADAS_CACHE > 0) iniciar_cache();
}

void cerrar_programa() {
    free(tlb);
    for(int i = 0; i < cfg_cpu->ENTRADAS_CACHE; i++){
        free(cache[i].contenido);
    }
    free(cache);
    free_instr(instr_a_ejecutar);
    liberar_configuracion();
    free(cfg_cpu);
    log_trace(logger_cpu,"TERMINADA_LA_CONFIG");
    log_trace(logger_cpu, "TERMINANDO_EL_LOG");
    log_destroy(logger_cpu);
}