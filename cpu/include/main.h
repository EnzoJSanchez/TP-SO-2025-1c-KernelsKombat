#ifndef CPU_MAIN_H
#define CPU_MAIN_H

#include <stdlib.h>
#include <stdio.h>
#include "../include/init_cpu.h"
#include "../../utils/src/utils.h"
#include "../include/cliente_memoria.h"
#include "../include/cliente_interrupt.h"
#include "../include/cliente_dispatch.h"
#include "../include/instructions_cpu.h"
#include <signal.h>
#include <commons/config.h>
#include <pthread.h>

void ejecutar_ciclo() ;


#endif //CPU_MAIN_H