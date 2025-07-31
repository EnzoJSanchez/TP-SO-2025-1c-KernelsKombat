#include "../include/init_memoria.h"
#include "../include/swap.h"
#include "../include/main.h"
#include "../include/memoria_usuario.h"

t_log *logger_memoria;
t_config_memoria *cfg_memoria;
t_list* instrucciones;
void* memoria_usuario;
t_list* bitmap_marcos;
t_list* procesos_con_tablas = NULL;
t_list* metricas_procesos;
pthread_mutex_t mutex_memoria = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_contexto_tp = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_swap = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_instrucciones = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_metricas = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_marcos = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_procesos_con_tablas = PTHREAD_MUTEX_INITIALIZER;

void crear_memoria_usuario(int tam_memoria) {
    memoria_usuario = malloc(tam_memoria);
    // memset(memoria_usuario, 0, tam_memoria);

    if(memoria_usuario)
        log_trace(logger_memoria,"Memoria de usuario inicializada correctamente. Tamanio asignado: %d Bytes",tam_memoria);
    else
        log_error(logger_memoria,"Error al inicializar la memoria de usuario");

    return;
}

void crear_marcos_memoria(uint32_t tamanio_memoria, uint32_t tamanio_marco) {
	uint32_t cantidad_marcos = tamanio_memoria / tamanio_marco;

	bitmap_marcos = list_create();

	for(int i = 0; i < cantidad_marcos; i++) {
		t_marco *marco = malloc(sizeof(t_marco));
		marco->pid = -1;
		marco->libre = 1;
		marco->numero = i;
		list_add(bitmap_marcos, marco);
	}

    log_trace(logger_memoria,"Memoria dividida en marcos correctamente. Cantidad: %d",cantidad_marcos);

    return;
}

int init(char *path_config) {
    cfg_memoria = malloc(sizeof(t_config_memoria));
    return cfg_memoria != NULL && checkProperties(path_config);
}

// Funcion que checkea las propiedades
int checkProperties(char *path_config)
{
    t_config *config = config_create(path_config);
    if (config == NULL)
    {
        printf("No se pudo abrir el archivo de configuración\n");
        return false;
    }

    char *required[] = {
        "PUERTO_ESCUCHA",
        "TAM_MEMORIA",
        "TAM_PAGINA",
        "ENTRADAS_POR_TABLA",
        "CANTIDAD_NIVELES",
        "RETARDO_MEMORIA",
        "PATH_SWAPFILE",
        "RETARDO_SWAP",
        "LOG_LEVEL",
        "DUMP_PATH",
        NULL};

    if (!config_has_all_properties(config, required))
    {
        printf("Faltan propiedades requeridas en el archivo de configuración\n");
        config_destroy(config);
        return false;
    }

    config_destroy(config);
    return true;
}

// Cargo todas las configuraciones en las variables tipo config
int cargar_configuracion(char *path_config)
{

    t_config *file_cfg_memoria = config_create(path_config);

    // Cargo en la variable tipo config las configuraciones iniciales
    cfg_memoria->PUERTO_ESCUCHA = strdup(config_get_string_value(file_cfg_memoria, "PUERTO_ESCUCHA"));

    cfg_memoria->TAM_MEMORIA = config_get_int_value(file_cfg_memoria, "TAM_MEMORIA");

    cfg_memoria->TAM_PAGINA = config_get_int_value(file_cfg_memoria, "TAM_PAGINA");

    cfg_memoria->ENTRADAS_POR_TABLA = config_get_int_value(file_cfg_memoria, "ENTRADAS_POR_TABLA");

    cfg_memoria->CANTIDAD_NIVELES = config_get_int_value(file_cfg_memoria, "CANTIDAD_NIVELES");

    cfg_memoria->RETARDO_MEMORIA = config_get_int_value(file_cfg_memoria, "RETARDO_MEMORIA");

    cfg_memoria->PATH_SWAPFILE = strdup(config_get_string_value(file_cfg_memoria, "PATH_SWAPFILE"));

    cfg_memoria->RETARDO_SWAP = config_get_int_value(file_cfg_memoria, "RETARDO_SWAP");

    cfg_memoria->LOG_LEVEL = strdup(config_get_string_value(file_cfg_memoria, "LOG_LEVEL"));

    cfg_memoria->DUMP_PATH = strdup(config_get_string_value(file_cfg_memoria, "DUMP_PATH"));

    config_destroy(file_cfg_memoria);
    return true;
}

int inicializar_memoria() {
    logger_memoria = log_create("memoria.log", "Memoria", true, log_level_from_string(cfg_memoria->LOG_LEVEL));

    if (!logger_memoria) return false;
    
    instrucciones = list_create();
    procesos_con_tablas = list_create();
    metricas_procesos = list_create();
    contexto_tp = dictionary_create();

    if(!instrucciones) return false;

    crear_marcos_memoria(cfg_memoria->TAM_MEMORIA,cfg_memoria->TAM_MEMORIA / cfg_memoria->TAM_PAGINA);
    crear_memoria_usuario(cfg_memoria->TAM_MEMORIA);

    return true;
}

void cerrar_programa()
{
    close_memoria();
    log_trace(logger_memoria, "TERMINADA_LA_CONFIG");
    log_trace(logger_memoria, "TERMINANDO_EL_LOG");
    log_destroy(logger_memoria);
}
