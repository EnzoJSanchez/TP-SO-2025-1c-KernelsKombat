#include "../include/init_memoria.h"

int socket_memoria;
int socket_cpu;
// int socket_kernel;

t_log *logger_memoria;
t_config *file_cfg_memoria;
t_config_memoria *cfg_memoria;

void *memoria_usuario; // espacio de usuario

// Funcion que hace la inicializacion de las config y logger
int init(char *path_config)
{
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

    file_cfg_memoria = config_create(path_config);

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

// Funcion que inicia las variables necesarias para el funcionamiento de memoria (listas, particiones, usuario, etc)
int inicializar_memoria()
{
    logger_memoria = log_create("memoria.log", "Memoria", true, log_level_from_string(cfg_memoria->LOG_LEVEL));

    if (logger_memoria == NULL)
    {
        return false;
    }

    return true;
}

void cerrar_programa()
{

    log_trace(logger_memoria, "TERMINADA_LA_CONFIG");
    log_trace(logger_memoria, "TERMINANDO_EL_LOG");
    log_destroy(logger_memoria);
}
