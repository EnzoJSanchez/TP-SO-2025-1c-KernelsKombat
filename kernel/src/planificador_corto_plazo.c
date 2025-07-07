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
    log_trace(logger_kernel, "Hilo de Planificador FIFO creado correctamente");
}
void crear_hilo_planificador_sjf()
{
    pthread_create(&(hilos->hilo_sjf), NULL, planificar_sjf, NULL);
    pthread_detach(hilos->hilo_sjf);
    log_trace(logger_kernel, "Hilo de Planificador por SJF creado correctamente");
}

void crear_hilo_planificador_srt()
{
    pthread_create(&(hilos->hilo_srt), NULL, planificar_srt, NULL);
    pthread_detach(hilos->hilo_srt);
    log_trace(logger_kernel, "Hilo de Planificador por SJF con desalojo creado correctamente");
}

void *planificar_fifo()
{
    // mueve procesos de ready a exec
    while (1)
    {

        sem_wait(&(semaforos->contador_procesos_en_ready));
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

        sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb,config_kernel->conexion_cpu_dispatch);
        sem_post(&(semaforos->disponibles_cpu));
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

        sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb,config_kernel->conexion_cpu_dispatch);
        sem_post(&(semaforos->disponibles_cpu));
    }
}

void *planificar_srt()
{
    while (1)
    {
        sem_wait(&(semaforos->contador_procesos_en_ready));
        sem_wait(&(semaforos->espacio_en_cpu));
        //TODO: CON DESALOJO

        sem_wait(&(semaforos->mutex_lista_exec));
        if (list_size(lista_exec) > 0) {
            log_info(logger_kernel, "Enviando interrupción a CPU INTERRUPT");
            t_pcb *pcb = NULL;
            pcb = list_remove(lista_exec, 0);   
            pcb -> tiempo_restante = pcb -> estimacion_rafaga - pcb -> tiempo_restante;
            enviar_interrumpir_cpu(pcb, INTERRUPCION);
            log_info(logger_kernel, "## (<%d>) - Desalojo por algoritmo SRT",pcb->pid);

            continue;
        }
        sem_post(&(semaforos->mutex_lista_exec));

        ordenar_cola_ready_sjf();

        sem_wait(&(semaforos->mutex_lista_ready));
        t_pcb *pcb = NULL;
        pcb = list_remove(lista_ready, 0);
        pcb -> tiempo_restante = 0;
        sem_post(&(semaforos->mutex_lista_ready));
        // agrego a exec
        sem_wait(&(semaforos->mutex_lista_exec));
        list_add(lista_exec, pcb);
        sem_post(&(semaforos->mutex_lista_exec));

        log_trace(logger_kernel,"Paso a exec el pcb con pid:%d",pcb->pid);

        sem_wait(&(semaforos->disponibles_cpu));
        enviar_thread_a_cpu(pcb,config_kernel->conexion_cpu_dispatch);
        sem_post(&(semaforos->disponibles_cpu));
    }
}

void ordenar_cola_ready_sjf(void) {
    sem_wait(&(semaforos->mutex_lista_ready));
    list_sort(lista_ready, (void*) algoritmo_SJF);

    for (int i = 0; i < list_size(lista_ready); i++) {
        t_pcb* tmp = (t_pcb*) list_get(lista_ready, i);
        log_warning(logger_kernel, "%d - PID:%d - Estimacion %f - Tiempo restante %f", 
                    i, tmp->pid, tmp->estimacion_rafaga, tmp->tiempo_restante);
    }

    sem_post(&(semaforos->mutex_lista_ready));
}
bool algoritmo_SJF(t_pcb* proceso1, t_pcb* proceso2) {
    double p1 = proceso1 -> tiempo_restante ? proceso1 -> tiempo_restante : proceso1 -> estimacion_rafaga;
    double p2 = proceso2 -> tiempo_restante ? proceso2 -> tiempo_restante : proceso2 -> estimacion_rafaga;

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
    mover_procesos(lista_ready, lista_exec, &(semaforos->mutex_lista_ready), &(semaforos->mutex_lista_exec), EXEC);
}
void pasar_execute_a_ready()
{
    mover_procesos(lista_exec, lista_ready, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_ready), READY);
}
void pasar_blocked_a_exit()
{
    mover_procesos(lista_blocked, lista_exit, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_exit), EXITT);
}
void pasar_blocked_a_ready()
{
    mover_procesos(lista_blocked, lista_ready, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_ready), READY);
}
void pasar_execute_a_exit()
{
    mover_procesos(lista_exec, lista_exit, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_exit), EXITT);
}
void pasar_aux_a_exit()
{
    mover_procesos(lista_aux, lista_exit, &(semaforos->mutex_lista_aux), &(semaforos->mutex_lista_exit), EXITT);
}
void pasar_execute_a_blocked()
{
    mover_procesos(lista_exec, lista_blocked, &(semaforos->mutex_lista_exec), &(semaforos->mutex_lista_blocked), BLOCKED);
}

void pasar_blocked_a_suspblocked(){
    mover_procesos(lista_blocked, lista_suspblocked, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_susblocked), SUSPBLOCKED);
}

void pasar_blocked_a_suspready(){
    mover_procesos(lista_blocked, lista_suspready, &(semaforos->mutex_lista_blocked), &(semaforos->mutex_lista_susready), SUSPREADY);
}
void pasar_suspblocked_a_suspready(){
    mover_procesos(lista_suspblocked, lista_suspready, &(semaforos->mutex_lista_susblocked), &(semaforos->mutex_lista_susready), SUSPREADY);
}

void pasar_suspready_a_ready(){
    mover_procesos(lista_suspready, lista_ready, &(semaforos->mutex_lista_susready), &(semaforos->mutex_lista_ready), READY);
}