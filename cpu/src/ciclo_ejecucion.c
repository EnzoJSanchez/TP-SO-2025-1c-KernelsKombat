#include "../include/ciclo_ejecucion.h"

void ejecutar_ciclo_de_instrucciones(void)
{  
    while(1){
        // Espero señal de hilo dispatch
        sem_wait(&sem_inicio_ejecucion);
        log_trace(logger_cpu, "Inicio ciclo de ejecución");

        while(!fin_ciclo){
            int conexion_mem = *socket_memoria;
            int dispatch = *socket_kernel_dispatch;
            int interrupt = *socket_kernel_interrupt;
            
            log_trace(logger_cpu, "Inicio etapa Fetch: PC=%d", proceso_actual->pc);
            instr_t *inst = fetch(conexion_mem, proceso_actual);

            tipo_instruccion tipo_inst;
            log_trace(logger_cpu, "Inicio etapa Decode");
            tipo_inst = decode(inst);

            log_trace(logger_cpu, "Inicio etapa Execute");

        }
    }
}