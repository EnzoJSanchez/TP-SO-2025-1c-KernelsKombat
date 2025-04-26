#ifndef INSTRUCTIONS_CPU_H
#define INSTRUCTIONS_CPU_H

#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <inttypes.h>
#include <commons/log.h>
#include "../../utils/src/utils.h"
#include "../include/init_cpu.h"

t_proceso *proceso_deserializar(t_list*  lista_paquete_proceso ) ;

instr_t* instruccion_deserializar(t_list* lista_paquete_inst);

void armar_instr(instr_t *instr, const char *input);

#endif //INSTRUCTIONS_CPU_H