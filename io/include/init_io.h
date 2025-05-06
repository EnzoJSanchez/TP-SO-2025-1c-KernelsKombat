#ifndef INIT_IO_H
#define INIT_IO_H

#include <stdbool.h>
#include <commons/log.h>
#include <commons/config.h>
#include <string.h>

extern t_log *logger_io;
extern t_config *config_io;

bool inicializar_io(char *path_config);
void cerrar_programa();
char *config_nombre_dispositivo();

#endif