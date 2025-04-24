#include "memoria_sistema.h"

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
        case IO:
            return "IO";
        default:
            return "EXIT";
    }
}

void loggear_instruccion(t_instruccion* instruccion) {
    const char* nombre_instruccion = obtener_nombre_instruccion(instruccion->codigo_instruccion);

    if(instruccion->parametro[0] && instruccion->parametro[1] && instruccion->parametro[2])
        log_info(logger_memoria,"## Obtener instruccion - (PID:TID) - %d %d - Instruccion: %s %s %s %s",instruccion->pid,instruccion->tid,nombre_instruccion,instruccion->parametro[0],instruccion->parametro[1],instruccion->parametro[2]);
    else if(instruccion->parametro[0] && instruccion->parametro[1])
        log_info(logger_memoria,"## Obtener instruccion - (PID:TID) - %d %d - Instruccion: %s %s %s",instruccion->pid,instruccion->tid,nombre_instruccion,instruccion->parametro[0],instruccion->parametro[1]);
    else if(instruccion->parametro[0])
        log_info(logger_memoria,"## Obtener instruccion - (PID:TID) - %d %d - Instruccion: %s %s",instruccion->pid,instruccion->tid,nombre_instruccion,instruccion->parametro[0]);
    else if(!instruccion->parametro[0])
        log_info(logger_memoria,"## Obtener instruccion - (PID:TID) - %d %d - Instruccion: %s",instruccion->pid,instruccion->tid,nombre_instruccion);
    
    return;
}

t_instruccion* obtener_instruccion(uint32_t pid,uint32_t pc) {
    t_list_iterator* i_instrucciones = list_iterator_create(instrucciones);
    t_instruccion* instruccion;

    while(list_iterator_has_next(i_instrucciones)) {
        instruccion = list_iterator_next(i_instrucciones);

        if(instruccion->pid == pid && instruccion->nro_instruccion == pc) {
            loggear_instruccion(instruccion);
            list_iterator_remove(i_instrucciones);
            break;
        }
    }

    list_iterator_destroy(i_instrucciones);

    return instruccion;
}