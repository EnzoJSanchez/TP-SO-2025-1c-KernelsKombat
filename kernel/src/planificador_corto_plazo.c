#include "../include/init_kernel.h"



void inicializar_hilos_planificador()
{

    if (strcmp(config_kernel->algoritmo_planif, "FIFO") == 0)
    {
        log_trace(logger_kernel, "Planificador FIFO seleccionado");
        crear_hilo_planificador_fifo();
    }
    else if (strcmp(config_kernel->algoritmo_planif, "SJF") == 0)
    {
        log_trace(logger_kernel, "Planificador por SJF seleccionado");
        crear_hilo_planificador_sjf();
    }
    else if (strcmp(config_kernel->algoritmo_planif, "SRT") == 0)
    {
        log_trace(logger_kernel, "Planificador por SJF con desalojo seleccionado");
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
        int procesos_en_ready;
        sem_getvalue(&(semaforos->contador_procesos_en_ready), &procesos_en_ready);
        log_trace(logger_kernel, "Valor de procesos en ready: %d", procesos_en_ready);
        sem_wait(&(semaforos->contador_procesos_en_ready));
        int espacio_en_cpu;
        sem_getvalue(&(semaforos->espacio_en_cpu), &espacio_en_cpu);
        log_trace(logger_kernel, "Valor de espacio en cpu: %d", espacio_en_cpu);
        sem_wait(&(semaforos->espacio_en_cpu));
        // saco de ready
        sem_wait(&(semaforos->mutex_lista_ready));
        t_pcb *pcb = NULL;
        pcb = list_remove(lista_ready, 0);
        sem_post(&(semaforos->mutex_lista_ready));
        // agrego a exec
        sem_wait(&(semaforos->mutex_lista_exec));
        list_add(lista_exec, pcb);
        sem_post(&(semaforos->mutex_lista_exec));

        log_trace(logger_kernel, "Paso a exec el pcb con pid:%d", pcb->pid);

        // sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb);
    }
}

void *planificar_sjf()
{
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));
        sem_wait(&(semaforos->espacio_en_cpu));

        ordenar_cola_ready_sjf();
        // saco de ready
        sem_wait(&(semaforos->mutex_lista_ready));
        t_pcb *pcb = NULL;
        pcb = list_remove(lista_ready, 0);  
        pcb -> tiempo_restante = 0;
        sem_post(&(semaforos->mutex_lista_ready));
        // agrego a exec
        sem_wait(&(semaforos->mutex_lista_exec));
        list_add(lista_exec, pcb);
        sem_post(&(semaforos->mutex_lista_exec));

        log_trace(logger_kernel,"Paso a exec el pcb con pid:%d ",pcb->pid);

        // sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb);
    }
}

void *planificar_srt()
{
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));
        int size_espacio_de_cpu;
        sem_getvalue(&(semaforos->espacio_en_cpu), &size_espacio_de_cpu);
        if (size_espacio_de_cpu == 0) {

            //desalojo
            sem_wait(&(semaforos->mutex_lista_ready));
            ordenar_cola_ready_sjf();
            pthread_mutex_lock(&(semaforos->mutex_pcb_a_ready));
            pcb_en_ready = list_remove(lista_ready, 0);
            pthread_mutex_unlock(&(semaforos->mutex_pcb_a_ready));
            sem_post(&(semaforos->mutex_lista_ready));

            // evaluar si dicho proceso tiene una rafaga más corta que los que se encuentran en ejecución
            sem_wait(&(semaforos->mutex_lista_exec));
            t_list* cpus_posibles_a_desalojar = list_filter(lista_exec, tiene_rafaga_mas_larga);

            t_pcb* pcb_a_desalojar = list_get_maximum(cpus_posibles_a_desalojar, tiene_mayor_tiempo_estimado);

            if (list_size(lista_exec) > 0) {
                log_info(logger_kernel, "Enviando interrupción a CPU INTERRUPT");
                list_remove_element(lista_exec, pcb_a_desalojar);
                ajustar_estimacion(pcb_a_desalojar->pid); // confio en que anda
                enviar_interrumpir_cpu(pcb_a_desalojar, REPLANIFICACION);
                log_info(logger_kernel, "## (<%d>) - Desalojo por algoritmo SRT",pcb_a_desalojar->pid);

                continue;
            }
            sem_post(&(semaforos->mutex_lista_exec));
        } else {
            //asigno a cpu libre
            sem_wait(&(semaforos->espacio_en_cpu));
            ordenar_cola_ready_sjf();
            t_pcb* pcb_a_ejecutar = list_remove(lista_ready, 0);

            sem_wait(&(semaforos->mutex_lista_exec));
            list_add(lista_exec, pcb_a_ejecutar);
            sem_post(&(semaforos->mutex_lista_exec));

            enviar_thread_a_cpu(pcb_a_ejecutar);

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
    t_paquete* paquete=crear_paquete(motivo_interrrupt);
    agregar_a_paquete(paquete,&(pcb->pid),sizeof(int));
    enviar_paquete(paquete,config_kernel->conexion_cpu_interrupt);
    eliminar_paquete(paquete);
}
 // -----------------------------------------------------------------------------------------

void pasar_ready_a_execute()
{
    mover_procesos(lista_ready, lista_exec, &(semaforos->mutex_lista_ready), &(semaforos->mutex_lista_exec), EXEC,PID_NO_ESPECIFICADO);
}
void pasar_execute_a_ready()
{
    mover_procesos(lista_exec, lista_ready, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_ready), READY,PID_NO_ESPECIFICADO);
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

