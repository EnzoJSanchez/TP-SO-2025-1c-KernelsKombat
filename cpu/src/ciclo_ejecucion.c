#include "../include/ciclo_ejecucion.h"

void* ejecutar_ciclo_de_instrucciones(void)
{  
    while (!apagar_cpu){
        // Espero señal de hilo dispatch
        sem_wait(&sem_inicio_ejecucion);
        if (apagar_cpu) return NULL;
        while(!fin_ciclo){

            // Chequeo si hay interrupciones
            pthread_mutex_lock(&mutex_interrupcion_kernel);
            if (interrupcion_kernel){
                log_trace(logger_cpu,"Hubo una interrupción");
                liberar_cpu();
                devolver_proceso_a_kernel();
                cortar_ciclo();
                 pthread_mutex_unlock(&mutex_interrupcion_kernel);
                break;
            }
            pthread_mutex_unlock(&mutex_interrupcion_kernel);  
            
            // Etapa Fetch
            pthread_mutex_lock(&mutex_instruccion);
            instr_t *inst = fetch(socket_memoria, proceso_actual);
            pthread_mutex_unlock(&mutex_instruccion);
            
            // Etapa Decode
            op_code tipo_inst;
            pthread_mutex_lock(&mutex_instruccion);
            tipo_inst = decode(inst);
            pthread_mutex_unlock(&mutex_instruccion);

            // Etapa Execute;
            pthread_mutex_lock(&mutex_instruccion);
            execute(inst, tipo_inst, proceso_actual, socket_memoria, socket_kernel_dispatch, socket_kernel_interrupt);
            pthread_mutex_unlock(&mutex_instruccion);

            if (tipo_inst != EXIT && tipo_inst != GOTO) {
                actualizar_program_counter();
            }

            if (es_syscall_bloqueante(tipo_inst) || tipo_inst == EXIT){
                log_trace(logger_cpu, "Desalojando proceso");
                liberar_cpu();
                pthread_mutex_lock(&mutex_interrupcion_kernel);
                cortar_ciclo();
                pthread_mutex_unlock(&mutex_interrupcion_kernel);
            }          
        }
        log_trace(logger_cpu, "Terminó ciclo de instrucciones de proceso, %s libre", cpu_nombre);  
        sem_post(&sem_nuevo_proceso);
    }
    if (socket_kernel_dispatch == -1 || socket_kernel_interrupt == -1) log_trace(logger_cpu, "Conexión con kernel terminada, se termina ciclo de ejecución");
    if (socket_memoria == -1) log_trace(logger_cpu, "Conexión con kernel terminada, se termina ciclo de ejecución");
    return NULL;
}