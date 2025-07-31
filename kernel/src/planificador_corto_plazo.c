#include "../include/init_kernel.h"



void inicializar_hilos_planificador()
{

    if (strcmp(config_kernel->algoritmo_planif, "FIFO") == 0)
    {
        // log_trace(logger_kernel, "Planificador FIFO seleccionado");
        crear_hilo_planificador_fifo();
    }
    else if (strcmp(config_kernel->algoritmo_planif, "SJF") == 0)
    {
        // log_trace(logger_kernel, "Planificador por SJF seleccionado");
        crear_hilo_planificador_sjf();
    }
    else if (strcmp(config_kernel->algoritmo_planif, "SRT") == 0)
    {
        // log_trace(logger_kernel, "Planificador por SJF con desalojo seleccionado");
        crear_hilo_planificador_srt();
    }
    else
    {
        log_error(logger_kernel, "Planificador no reconocido");
    }
}
void crear_hilo_planificador_fifo()
{
    pthread_create(&(hilos->hilo_fifo), NULL, planificar_fifo, NULL);
    pthread_detach(hilos->hilo_fifo);
}
void crear_hilo_planificador_sjf()
{
    pthread_create(&(hilos->hilo_sjf), NULL, planificar_sjf, NULL);
    pthread_detach(hilos->hilo_sjf);
}

void crear_hilo_planificador_srt()
{
    pthread_create(&(hilos->hilo_srt), NULL, planificar_srt, NULL);
    pthread_detach(hilos->hilo_srt);
}

void *planificar_fifo()
{
    // mueve procesos de ready a exec
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));
        sem_wait(&(semaforos->espacio_en_cpu));

        sem_wait(&(semaforos->mutex_lista_ready));
        if (list_size(lista_ready) < 1) {
            sem_post(&(semaforos->mutex_lista_ready));
            continue;
        }
        t_pcb *pcb = list_get(lista_ready, 0);
        sem_post(&(semaforos->mutex_lista_ready));

        pasar_ready_a_execute(pcb->pid);

        log_trace(logger_kernel, "Paso a exec el pcb con pid:%d", pcb->pid);

        enviar_thread_a_cpu(pcb);
    }
}

void *planificar_sjf()
{
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));
        sem_wait(&(semaforos->espacio_en_cpu));

        sem_wait(&(semaforos->mutex_lista_ready));
        if (list_size(lista_ready) < 1) {
            sem_post(&(semaforos->mutex_lista_ready));
            continue;
        }
        sem_post(&(semaforos->mutex_lista_ready));

        ordenar_cola_ready_sjf();
        // saco de ready
        sem_wait(&(semaforos->mutex_lista_ready));
        t_pcb *pcb = list_get(lista_ready, 0);  
        pcb -> tiempo_restante = 0;
        sem_post(&(semaforos->mutex_lista_ready));
        // agrego a exec
        pasar_ready_a_execute(pcb->pid);

        log_trace(logger_kernel,"Paso a exec el pcb con pid:%d ",pcb->pid);

        // sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb);
    }
}

void *planificar_srt()
{
    while (1)
    {
        sem_wait(&(semaforos->sem_replanificacion));

        sem_wait(&(semaforos->mutex_lista_ready));
        if (list_size(lista_ready) < 1) {
            sem_post(&(semaforos->mutex_lista_ready));
            continue;
        }
        sem_post(&(semaforos->mutex_lista_ready));

        ordenar_cola_ready_sjf();

        int size_espacio_de_cpu;
        sem_getvalue(&(semaforos->espacio_en_cpu), &size_espacio_de_cpu);
        if (size_espacio_de_cpu > 0) {

            //asigno a cpu libre
            sem_wait(&(semaforos->espacio_en_cpu));

            sem_wait(&(semaforos->mutex_lista_ready));
            t_pcb* pcb_a_ejecutar = list_get(lista_ready, 0);
            sem_post(&(semaforos->mutex_lista_ready));

            pasar_ready_a_execute(pcb_a_ejecutar->pid);
            enviar_thread_a_cpu(pcb_a_ejecutar); 
           
        } else {
            // No hay CPU libre → evaluar desalojo
            
            sem_wait(&(semaforos->mutex_lista_ready));
            pthread_mutex_lock(&(semaforos->mutex_pcb_a_ready));
            pcb_en_ready = list_get(lista_ready, 0);
            pthread_mutex_unlock(&(semaforos->mutex_pcb_a_ready));
            sem_post(&(semaforos->mutex_lista_ready));

            // evaluar si dicho proceso tiene una rafaga más corta que los que se encuentran en ejecución
            sem_wait(&(semaforos->mutex_lista_exec));
            t_list* posibles_a_desalojar = list_filter(lista_exec, tiene_rafaga_mas_larga);
            sem_post(&(semaforos->mutex_lista_exec));

            log_trace(logger_kernel, "Evaluando si (%d) puede desalojar a algún proceso, posibles a desalojar: (%d)", pcb_en_ready->pid, list_size(posibles_a_desalojar));
            if(posibles_a_desalojar != NULL && list_size(posibles_a_desalojar) > 0){

                t_pcb* pcb_a_desalojar = list_get_maximum(posibles_a_desalojar, tiene_mayor_tiempo_estimado);
                
                if (pcb_a_desalojar != NULL) {
                    log_info(logger_kernel, "Enviando interrupción a CPU INTERRUPT");
                    enviar_interrumpir_cpu(pcb_a_desalojar, REPLANIFICACION);
                    log_info(logger_kernel, "## (<%d>) - Desalojo por algoritmo SRT",pcb_a_desalojar->pid);
                }
                
            }

            list_destroy_and_destroy_elements(posibles_a_desalojar,free);
        }
    }
}

void *planificar_srt2()
{
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));

        ordenar_cola_ready_sjf();

        int size_espacio_de_cpu;
        sem_getvalue(&(semaforos->espacio_en_cpu), &size_espacio_de_cpu);
        if (size_espacio_de_cpu > 0) {

            //asigno a cpu libre
            sem_wait(&(semaforos->espacio_en_cpu));

            sem_wait(&(semaforos->mutex_lista_ready));
            t_pcb* pcb_a_ejecutar = list_get(lista_ready, 0);
            sem_post(&(semaforos->mutex_lista_ready));

            pasar_ready_a_execute(pcb_a_ejecutar->pid);
            enviar_thread_a_cpu(pcb_a_ejecutar); 
           
        } else {
            // No hay CPU libre → evaluar desalojo
            
            sem_wait(&(semaforos->mutex_lista_ready));
            pthread_mutex_lock(&(semaforos->mutex_pcb_a_ready));
            pcb_en_ready = list_get(lista_ready, 0);
            pthread_mutex_unlock(&(semaforos->mutex_pcb_a_ready));
            sem_post(&(semaforos->mutex_lista_ready));

            bool desalojo = false;

            sem_wait(&(semaforos->mutex_lista_exec));
            t_pcb* pcb_a_desalojar = list_get(lista_exec, 0);
            sem_post(&(semaforos->mutex_lista_exec));
            
            log_info(logger_kernel, "Enviando interrupción a CPU INTERRUPT");
            enviar_interrumpir_cpu(pcb_a_desalojar, REPLANIFICACION);
            log_info(logger_kernel, "## (<%d>) - Desalojo por algoritmo SRT",pcb_a_desalojar->pid);
            sem_wait(&(semaforos->sem_interrupcion_srt));

            pasar_ready_a_execute(pcb_en_ready->pid);
            enviar_thread_a_cpu(pcb_en_ready); 
        }
    }
}

bool tiene_rafaga_mas_larga(void* ptr){
    t_pcb* pcb = (t_pcb*)ptr;
    return pcb->estimacion_rafaga > pcb_en_ready->estimacion_rafaga;
}

void* tiene_mayor_tiempo_estimado(void* ptr1, void* ptr2){
    t_pcb* proc1 = (t_pcb*)ptr1;
    t_pcb* proc2 = (t_pcb*)ptr2;

    return proc1->tiempo_restante > proc2->tiempo_restante ? proc1 : proc2;
}

void ordenar_cola_ready_sjf() {
    sem_wait(&(semaforos->mutex_lista_ready));

    list_sort(lista_ready, (void*) algoritmo_SJF);

    for (int i = 0; i < list_size(lista_ready); i++) {
        t_pcb* tmp = (t_pcb*) list_get(lista_ready, i);
        log_trace(logger_kernel, "%d - PID:%d - Estimacion %f - Tiempo restante %f", 
                    i, tmp->pid, tmp->estimacion_rafaga, tmp->tiempo_restante);
    }

    sem_post(&(semaforos->mutex_lista_ready));
}
bool algoritmo_SJF(t_pcb* proceso1, t_pcb* proceso2) {
    double p1 = proceso1 -> tiempo_restante > 0 ? proceso1 -> tiempo_restante : proceso1 -> estimacion_rafaga;
    double p2 = proceso2 -> tiempo_restante > 0 ? proceso2 -> tiempo_restante : proceso2 -> estimacion_rafaga;

    return (p1 <= p2);
}

void enviar_interrumpir_cpu(t_pcb* pcb, int motivo_interrrupt){

    int socket_interrupt = obtener_socket_interrupt_cpu_por_pid(pcb->pid);
    if(socket_interrupt != NULL){
        t_paquete* paquete=crear_paquete(REPLANIFICACION);
        agregar_a_paquete(paquete,&(pcb->pid),sizeof(int));
        enviar_paquete(paquete,socket_interrupt);
        eliminar_paquete(paquete);
    }else{
        log_error(logger_kernel, "No se encontró CPU ejecutando PID %d para desalojar", pcb->pid);
    }

}
 // -----------------------------------------------------------------------------------------

void pasar_ready_a_execute(uint32_t pid)
{
    mover_procesos(lista_ready, lista_exec, &(semaforos->mutex_lista_ready), &(semaforos->mutex_lista_exec), EXEC,pid);
}
void pasar_execute_a_ready(uint32_t pid)
{
    mover_procesos(lista_exec, lista_ready, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_ready), READY,pid);
}
void pasar_blocked_a_exit(uint32_t pid)
{
    mover_procesos(lista_blocked, lista_exit, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_exit), EXITT,pid);
}
void pasar_suspblocked_a_exit(uint32_t pid)
{
    mover_procesos(lista_suspblocked, lista_exit, &(semaforos->mutex_lista_susblocked), &(semaforos->mutex_lista_exit), EXITT,pid);
}
void pasar_blocked_a_ready(uint32_t pid)
{
    mover_procesos(lista_blocked, lista_ready, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_ready), READY,pid);
}
void pasar_execute_a_exit(uint32_t pid)
{
    mover_procesos(lista_exec, lista_exit, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_exit), EXITT,pid);
}
void pasar_aux_a_exit()
{
    mover_procesos(lista_aux, lista_exit, &(semaforos->mutex_lista_aux), &(semaforos->mutex_lista_exit), EXITT,PID_NO_ESPECIFICADO);
}
void pasar_execute_a_blocked(uint32_t pid)
{
    mover_procesos(lista_exec, lista_blocked, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_blocked), BLOCKED,pid);
}

void pasar_blocked_a_suspblocked(uint32_t pid){
    mover_procesos(lista_blocked, lista_suspblocked, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_susblocked), SUSPBLOCKED,pid);
}

void pasar_blocked_a_suspready(){
    mover_procesos(lista_blocked, lista_suspready, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_susready), SUSPREADY,PID_NO_ESPECIFICADO);
}
void pasar_suspblocked_a_suspready(uint32_t pid){
    mover_procesos(lista_suspblocked, lista_suspready, &(semaforos->mutex_lista_susblocked), &(semaforos->mutex_lista_susready), SUSPREADY,pid);
}

void pasar_suspready_a_ready(){
    mover_procesos(lista_suspready, lista_ready, &(semaforos->mutex_lista_susready), &(semaforos->mutex_lista_ready), READY,PID_NO_ESPECIFICADO);
}

void ajustar_estimacion(uint32_t pid) {
    t_pcb* pcb = buscar_en_lista(lista_procesos_global,pid,&(semaforos->mutex_lista_global_procesos));
    
    if(pcb!=NULL){ 
        pcb->tiempo_restante = get_tiempo_actual() - pcb->tiempo_cpu;
        pcb -> estimacion_rafaga = pcb->tiempo_restante * config_kernel-> alfa + (1 - config_kernel -> alfa) * pcb -> estimacion_rafaga;
    }
}

uint64_t get_tiempo_actual() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec) / 1000;
}

