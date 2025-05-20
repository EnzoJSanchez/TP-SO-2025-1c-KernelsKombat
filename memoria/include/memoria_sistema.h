#ifndef MEMORIA_SISTEMA_H
#define MEMORIA_SISTEMA_H

#include <stdlib.h>
#include <stdio.h>
#include "../../utils/src/utils.h"
#include "init_memoria.h"

void loggear_instruccion(t_instruccion* instruccion);
t_instruccion* obtener_instruccion(uint32_t pid,uint32_t pc);

#endif