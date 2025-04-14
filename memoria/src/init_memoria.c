#include "../include/init_memoria.h"


//-------------------------Definicion de variables globales----------------------


int socket_memoria;
int socket_cpu;
//int socket_kernel;
//int socket_filesystem;

t_log *logger_memoria; 
t_config *file_cfg_memoria;
t_config_memoria *cfg_memoria;

void* memoria_usuario;                          //espacio de usuario

uint32_t tamanio_total_memoria;
char * algoritmo_alocacion;
pthread_mutex_t mutex_memoria;





//-------------------------Definicion de funciones----------------------------


//-------------------Configuraciones---------------------------


t_config_memoria *cfg_memoria_start(){

    t_config_memoria *cfg = malloc(sizeof(t_config_memoria));
    return cfg;
}


//Funcion que hace la inicializacion de las config y logger
int init(char *path_config){
    //inicializo estructura de configuracion
    cfg_memoria = cfg_memoria_start();


    //inicializo el archivo de configuracion
   // file_cfg_memoria = iniciar_config(path_config,logger_memoria);

    //Retorna lo que devuelve la funcion check luego de validar la propierties
    return checkProperties(path_config);
}


//Funcion que checkea las propiedades
int checkProperties(char *path_config){
    
    //Creamos una config y verificamos si puede ser abierto
    t_config *config = config_create(path_config);

    //Si no pudo ser abierto el config sera informado por consola
    if (config == NULL) {
        return false;
    }

    char *properties[] = {
            "PUERTO_ESCUCHA",
            "IP_FILESYSTEM",
            "PUERTO_FILESYSTEM",
            "TAM_MEMORIA",
            "PATH_INSTRUCCIONES",
            "RETARDO_RESPUESTA",
            "ESQUEMA",
            "ALGORITMO_BUSQUEDA",
            "PARTICIONES",
            "LOG_LEVEL",
            NULL
            };

    //Verifico si falta alguna de las propiedades en confid
    if (!config_has_all_properties(config, properties)) {
        return false;
    }

    config_destroy(config);

    return true;
}


//Cargo todas las configuracionde en las variables tipo config
int cargar_configuracion(char *path_config){

    file_cfg_memoria = config_create(path_config);

    //Cargo en la variable tipo config las configuraciones iniciales
    cfg_memoria->PUERTO_ESCUCHA = strdup(config_get_string_value(file_cfg_memoria, "PUERTO_ESCUCHA"));

    cfg_memoria->IP_FILESYSTEM = strdup(config_get_string_value(file_cfg_memoria, "IP_FILESYSTEM"));

    cfg_memoria->PUERTO_FILESYSTEM = strdup(config_get_string_value(file_cfg_memoria, "PUERTO_FILESYSTEM"));

    cfg_memoria->TAM_MEMORIA = config_get_int_value(file_cfg_memoria, "TAM_MEMORIA");

    cfg_memoria->PATH_INSTRUCCIONES = strdup(config_get_string_value(file_cfg_memoria, "PATH_INSTRUCCIONES"));

    cfg_memoria->RETARDO_RESPUESTA = config_get_int_value(file_cfg_memoria, "RETARDO_RESPUESTA");

    cfg_memoria->ESQUEMA = strdup(config_get_string_value(file_cfg_memoria, "ESQUEMA"));

    cfg_memoria->ALGORITMO_BUSQUEDA = strdup(config_get_string_value(file_cfg_memoria, "ALGORITMO_BUSQUEDA"));

    cfg_memoria->PARTICIONES = config_get_array_value(file_cfg_memoria, "PARTICIONES");

    cfg_memoria->LOG_LEVEL = strdup(config_get_string_value(file_cfg_memoria, "LOG_LEVEL"));


    config_destroy(file_cfg_memoria);
    return true;
}



//-------------------Variables---------------------------
//Funcion que inicia las variables necesarias para el funcionamiento de memoria (listas, particiones, usuario, etc)
int inicializar_memoria(){
    logger_memoria = log_create("memoria.log", "Memoria", true, log_level_from_string(cfg_memoria->LOG_LEVEL));

    //Si hubo un error al crear el logger se informara por consola
    if (logger_memoria == NULL) {
        return false;
    }
    
    return true;   
}


void cerrar_programa(){


    //cortar_conexiones();
    //cerrar_servers();  
   // config_destroy(file_cfg_memoria);
    log_trace(logger_memoria,"TERMINADA_LA_CONFIG");
    log_trace(logger_memoria, "TERMINANDO_EL_LOG");
    log_destroy(logger_memoria);
}

//========================= Funciones de uso general para proceso =============================

void mostrar_instrucciones(t_list* lista_de_instrucciones) {
    if (lista_de_instrucciones == NULL) return; // Verifica que no sea NULL

    // Recorre y muestra cada instrucción
    for (int i = 0; i < list_size(lista_de_instrucciones); i++) {
        char *instruccion = list_get(lista_de_instrucciones, i);
        log_trace(logger_memoria,"    Instrucción: %s\n", instruccion);
    }
}

char* generar_nombre_archivo(uint32_t pid, uint32_t tid) {
    // Obtener el timestamp actual en segundos desde Epoch
    time_t current_time = time(NULL);
    if (current_time == ((time_t)-1)) {
        return NULL; // Error al obtener el tiempo
    }

    // Reservar memoria para la cadena del nombre de archivo
    // Longitud máxima para el formato: PID-TID-TIMESTAMP.dmp
    // PID máximo: 10 dígitos, TID máximo: 10 dígitos, TIMESTAMP: 10 dígitos
    // Formato fijo y la extensión ".dmp" = 15 caracteres adicionales
    char* nombre_archivo = malloc(35 * sizeof(char));
    if (nombre_archivo == NULL) {
        return NULL; // Error al asignar memoria
    }

    // Formatear la cadena con PID, TID y TIMESTAMP
    snprintf(nombre_archivo, 35, "%u-%u-%ld.dmp", pid, tid, current_time);

    return nombre_archivo;
}



