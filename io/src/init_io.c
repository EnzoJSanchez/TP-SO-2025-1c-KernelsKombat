#include "../include/init_io.h"

t_log *logger_io = NULL;
t_config *config_io = NULL;

bool inicializar_io(char *path_config)
{
    config_io = config_create(path_config);
    if (config_io == NULL)
    {
        log_error(logger_io, "Error al abrir el archivo de configuración\n");
        return false;
    }

    char *log_level_io = config_get_string_value(config_io, "LOG_LEVEL");
    logger_io = log_create("IO.log", "IO", true, log_level_from_string(log_level_io));

    if (logger_io == NULL)
    {
        log_error(logger_io, "Error al crear el logger\n");
        config_destroy(config_io);
        return false;
    }

    log_trace(logger_io, "Logger y configuración inicializados correctamente");
    return true;
}

void cerrar_programa()
{
    log_destroy(logger_io);
    config_destroy(config_io);
}

char *config_nombre_dispositivo()
{
    return config_get_string_value(config_io, "NOMBRE_DISPOSITIVO");
}