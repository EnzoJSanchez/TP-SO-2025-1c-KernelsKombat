#include <../include/init_kernel.h>

//******************      SYSCALLS         *******************************
void process_create(char* ruta_instrucciones,int tam_proceso){
    t_pcb* pcb_nuevo=NULL;
     pcb_nuevo= crear_pcb(tam_proceso,ruta_instrucciones);

    sem_wait(&(semaforos->mutex_lista_global_procesos));
         list_add(lista_procesos_global,pcb_nuevo);
    sem_post(&(semaforos->mutex_lista_global_procesos));

    sem_wait(&(semaforos->mutex_lista_new));
          list_add(lista_new,pcb_nuevo);
    sem_post(&(semaforos->mutex_lista_new));

    log_trace(logger_kernel, "nuevo proceso con pid %d",pcb_nuevo->pid);

    log_info(logger_kernel,"## (<PID>:%d) Se crea el proceso - Estado: NEW",pcb_nuevo->pid);

    sem_post(&(semaforos->sem_procesos_new));
    
    log_trace(logger_kernel, "Crear proceso: %s",ruta_instrucciones);
}