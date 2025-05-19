#include "../include/memoria_sistema.h"

const char* obtener_nombre_instruccion(uint32_t codigo) {
    switch (codigo) {
        case NOOP:
            return "NOOP";
        case WRITE:
            return "WRITE";
        case READ:
            return "READ";
        case GOTO:
            return "GOTO";
        case IO:
            return "IO";
        case INIT_PROC:
            return "INIT_PROC";
        case DUMP_MEMORY:
            return "DUMP_MEMORY";
        case EXIT:
            return "EXIT";
        default:
            return "EXIT";
    }
}

void loggear_instruccion(t_instruccion* instruccion) {
    const char* nombre_instruccion = obtener_nombre_instruccion(instruccion->codigo_instruccion);

    if(instruccion->parametro[0] && instruccion->parametro[1] && instruccion->parametro[2])
        log_info(logger_memoria,"## PID: %d - Obtener instruccion: %d - Instruccion: %s %s %s %s",instruccion->pid,instruccion->nro_instruccion,nombre_instruccion,instruccion->parametro[0],instruccion->parametro[1],instruccion->parametro[2]);
    else if(instruccion->parametro[0] && instruccion->parametro[1])
        log_info(logger_memoria,"## PID: %d - Obtener instruccion: %d - Instruccion: %s %s %s",instruccion->pid,instruccion->nro_instruccion,nombre_instruccion,instruccion->parametro[0],instruccion->parametro[1]);
    else if(instruccion->parametro[0])
        log_info(logger_memoria,"## PID: %d - Obtener instruccion: %d - Instruccion: %s %s",instruccion->pid,instruccion->nro_instruccion,nombre_instruccion,instruccion->parametro[0]);
    else if(!instruccion->parametro[0])
        log_info(logger_memoria,"## PID: %d - Obtener instruccion: %d - Instruccion: %s",instruccion->pid,instruccion->nro_instruccion,nombre_instruccion);
    
    return;
}