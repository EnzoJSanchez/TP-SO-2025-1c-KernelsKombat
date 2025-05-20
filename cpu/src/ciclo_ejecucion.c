#include "../include/ciclo_ejecucion.h"

void ejecutar_ciclo_de_instrucciones(void)
{  
    while(1){
        // Espero señal de hilo dispatch
        sem_wait(&sem_inicio_ejecucion);
        log_trace(logger_cpu, "Inicio ciclo de ejecución");

        while(!fin_ciclo){
            
            log_trace(logger_cpu, "Inicio etapa Fetch: PC=%d", proceso_actual->pc);
            instr_t *inst = fetch(socket_memoria, proceso_actual);

            tipo_instruccion tipo_inst;
            log_trace(logger_cpu, "Inicio etapa Decode");
            tipo_inst = decode(inst);

            log_trace(logger_cpu, "Inicio etapa Execute");
            execute(inst, tipo_inst, proceso_actual, socket_memoria, socket_kernel_dispatch, socket_kernel_interrupt);

            if (!es_syscall(tipo_inst) && tipo_inst != GOTO) {
                proceso_actual->pc += 1;
            }

            if(es_syscall(tipo_inst) || flag_sementation_fault ){
                if (flag_sementation_fault){
                    flag_sementation_fault = false;
                }
                sem_wait(&sem_respuesta_syscall);// el post se hace con respuestas del puerto de interrupt
                if(respuesta_syscall==REPLANIFICACION){  // ISSUE: 4396
                    log_trace(logger_cpu, "EL PROCESO ACTUAL desalojado por syscall, esperando otro...");
                    //free(proceso_actual); este free pone en null tambien al proceso pasado por parametro a esta funcion
                    pthread_mutex_lock(&mutex_proceso_actual);
                    if (proceso_actual != NULL) {
                        free(proceso_actual);
                        proceso_actual = NULL;
                    }
                    pthread_mutex_unlock(&mutex_proceso_actual);
                    pthread_mutex_lock(&mutex_interrupcion_kernel);
                    interrupcion_kernel = false;
                    respuesta_syscall=-1;
                    pthread_mutex_unlock(&mutex_interrupcion_kernel);
                    return true;
                    //che kernel, ya termine de 
                }
            }
            

            log_trace(logger_cpu, "Voy a entrar a check_interrupt");
            // check_interrupt(socket_kernel_dispatch);
            pthread_mutex_lock(&mutex_interrupcion_kernel);
            if(interrupcion_kernel && proceso_actual != NULL){
                log_trace(logger_cpu,"ENTRO EN IF DEL  CHECK INTERRUPT\n");
                interrupcion_kernel = false;
                respuesta_syscall=-1;
                pthread_mutex_unlock(&mutex_interrupcion_kernel);
                return true;
            }
            pthread_mutex_unlock(&mutex_interrupcion_kernel);

            // free(inst->param1);
            // free(inst->param2);
            // free(inst->param3);
            // free(inst->param4);
            // free(inst->param5);
            //free(inst);
            log_trace(logger_cpu, "Termino ciclo de instrucciones");   
            return false;//continuara con el siguiente ciclo
        }
    }
}