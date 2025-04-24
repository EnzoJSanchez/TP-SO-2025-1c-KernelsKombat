#ifndef MEMORIA_SISTEMA_H
#define MEMORIA_SISTEMA_H

#include <stdlib.h>
#include <stdio.h>
#include "../../utils/src/utils.h"

t_list* instrucciones;

typedef struct instruccion {
    uint32_t pid;
    uint32_t nro_instruccion;
    uint32_t codigo_instruccion;
    uint32_t tam_par_uno;
    uint32_t tam_par_dos;
    uint32_t tam_par_tres;
    char* parametro[3];
}t_instruccion;

void loggear_instruccion(t_instruccion* instruccion);
t_instruccion* obtener_instruccion(uint32_t pid,uint32_t pc);

#endif