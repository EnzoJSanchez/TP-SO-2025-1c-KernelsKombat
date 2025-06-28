#include "../include/ciclo_ejecucion.h"

void* ejecutar_ciclo_de_instrucciones(void)
{  
    while (socket_kernel_dispatch != -1 && socket_kernel_interrupt != -1 && socket_memoria != -1){
        // Espero señal de hilo dispatch
        sem_wait(&sem_inicio_ejecucion);
        log_trace(logger_cpu, "Inicio ciclo de ejecución");

        while(!fin_ciclo){
            
            log_trace(logger_cpu, "Inicio etapa Fetch: PC=%d", proceso_actual->pc);
            instr_t *inst = fetch(socket_memoria, proceso_actual);

            op_code tipo_inst;
            log_trace(logger_cpu, "Inicio etapa Decode");
            tipo_inst = decode(inst);

            log_trace(logger_cpu, "Inicio etapa Execute");
            execute(inst, tipo_inst, proceso_actual, socket_memoria, socket_kernel_dispatch, socket_kernel_interrupt);

            if (tipo_inst != EXIT && tipo_inst != GOTO) {
                proceso_actual->pc += 1;
            }

            if (es_syscall_bloqueante(tipo_inst) || tipo_inst == EXIT){
                log_trace(logger_cpu, "Desalojando proceso");
                pthread_mutex_lock(&mutex_proceso_actual);
                pthread_mutex_unlock(&mutex_proceso_actual);
                liberar_cpu();
                pthread_mutex_lock(&mutex_interrupcion_kernel);
                cortar_ciclo();
                pthread_mutex_unlock(&mutex_interrupcion_kernel);
            }

            // Chequeo si hay interrupciones
            pthread_mutex_lock(&mutex_interrupcion_kernel);
            if (interrupcion_kernel){
                log_trace(logger_cpu,"Hubo una interrupción");
                liberar_cpu();
                cortar_ciclo();
            }
            pthread_mutex_unlock(&mutex_interrupcion_kernel);            
        }
        log_trace(logger_cpu, "Terminó ciclo de instrucciones de proceso, %s libre", cpu_nombre);  
        sem_post(&sem_nuevo_proceso);
    }
    if (socket_kernel_dispatch == -1 || socket_kernel_interrupt == -1) log_trace(logger_cpu, "Conexión con kernel terminada, se termina ciclo de ejecución");
    if (socket_memoria == -1) log_trace(logger_cpu, "Conexión con kernel terminada, se termina ciclo de ejecución");
    return NULL;
}