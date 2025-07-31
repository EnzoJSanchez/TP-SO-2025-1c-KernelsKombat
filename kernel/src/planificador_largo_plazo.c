#include "../include/init_kernel.h"

//No se si esto esta bien aca
t_list* lista_new;
t_list* lista_ready;
t_list* lista_exec;
t_list* lista_aux;
t_list* lista_blocked;
t_list* lista_exit;
t_list* lista_suspblocked;
t_list* lista_suspready;
t_list* lista_procesos_global;
t_list* lista_espera_io;
t_list* lista_mutex;

void inicializar_listas() {
    lista_new = list_create();
    lista_ready = list_create();
    lista_exec = list_create();
    lista_aux = list_create();
    lista_exit = list_create();
    lista_blocked = list_create();
    lista_suspblocked = list_create();
    lista_suspready = list_create();
    lista_procesos_global=list_create();
    lista_espera_io = list_create();
    lista_mutex = list_create();
}
void inicializar_hilos_largo_plazo(){
    pthread_create(&(hilos->hilo_planif_largo_plazo),NULL,planificar_procesos,NULL);
}

void* planificar_procesos() {
    log_info(logger_kernel, "Planificador de largo plazo detenido. Presioná ENTER para iniciar...");
    sem_wait(&(semaforos->inicializar_planificador));

    log_info(logger_kernel, "Planificador de largo plazo iniciado.");

    while (1) {
        // sem_wait(&(semaforos->sem_procesos_new));
        sem_wait(&(semaforos->hay_espacio_en_memoria));

        if (intentar_admitir_proceso(lista_suspready, &(semaforos->mutex_lista_susready), "SUSPREADY", pasar_suspready_a_ready,true))
            continue;

        intentar_admitir_proceso(lista_new, &(semaforos->mutex_lista_new), "NEW", pasar_new_a_ready,false);
    }
    return NULL;
}

bool intentar_admitir_proceso(t_list* lista, sem_t* mutex, char* nombre_lista, void (*mover_funcion)(), bool estaSuspendido) {
    t_pcb* un_pcb = NULL;

    sem_wait(mutex);
    if (!list_is_empty(lista)) {
        if (strcmp(config_kernel->algoritmo_planif_largo_plazo, "FIFO") == 0) {
            un_pcb = list_get(lista, 0);
        } else {
            proceso_mas_chico(lista);
            un_pcb = list_get(lista, 0);
        }
    }
    sem_post(mutex);

    if (un_pcb == NULL)
        return false;

    int respuesta = 0;

    if(estaSuspendido){
        int socket_memoria_susp = conectar_a_memoria();

        t_paquete* paquete_a_enviar=crear_paquete(DESUSPENDER_PROCESO);
        agregar_a_paquete(paquete_a_enviar,&(un_pcb->pid),sizeof(uint32_t));

        enviar_paquete(paquete_a_enviar,socket_memoria_susp);
        eliminar_paquete(paquete_a_enviar);

        int respuesta_susp = recibir_resp_de_memoria_a_solicitud(socket_memoria_susp);
        finalizar_conexion(socket_memoria_susp);
        close(socket_memoria_susp);

        if (respuesta_susp == SUSPENSION_OK) {
            log_trace(logger_kernel, "recibi ok para mover proceso <%d> de %s a READY", un_pcb->pid, nombre_lista);
            mover_funcion();
            sem_post(&(semaforos->contador_procesos_en_ready));
            sem_post (&(semaforos->sem_replanificacion));
            sem_post(&(semaforos->hay_espacio_en_memoria));
            return true;
        } else {
            log_trace(logger_kernel, "No hay espacio en memoria para proceso <%d> de %s", un_pcb->pid, nombre_lista);
            return false;
        }

    }else{
        int socket_memoria = conectar_a_memoria();
        enviar_solicitud_espacio_a_memoria(un_pcb, socket_memoria);
        respuesta = recibir_resp_de_memoria_a_solicitud(socket_memoria);
        finalizar_conexion(socket_memoria);
        close(socket_memoria);
    }

    if (respuesta == INICIAR_PROCESO_RTA_OK) {
        log_trace(logger_kernel, "recibi ok para mover proceso <%d> de %s a READY", un_pcb->pid, nombre_lista);
        mover_funcion();
        sem_post(&(semaforos->contador_procesos_en_ready));
        sem_post(&(semaforos->sem_replanificacion));
        sem_post(&(semaforos->hay_espacio_en_memoria));
        return true;
    } else {
        log_trace(logger_kernel, "No hay espacio en memoria para proceso <%d> de %s", un_pcb->pid, nombre_lista);
        return false;
    }
}

void finalizar_conexion(int socket){
    t_paquete* paquete = crear_paquete(FINALIZAR_CONEXION);
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

void mover_procesos(t_list* lista_origen, t_list* lista_destino, sem_t* sem_origen, sem_t* sem_destino, t_estado nuevo_estado, uint32_t pid) {
    if (!list_is_empty(lista_origen)) {
        sem_wait(sem_origen);

        t_pcb* pcb = NULL;
        if (pid != PID_NO_ESPECIFICADO) {
            sem_post(sem_origen);
            pcb = buscar_en_lista_y_cancelar(lista_origen, pid,sem_origen);
            if (pcb == NULL) {
                log_warning(logger_kernel, "No se encontró el PID %d en la lista origen", pid);
                return;
            }
        } else {
            pcb = (t_pcb*)list_remove(lista_origen, 0);
        }

        char* estado_anterior = estado_to_string(pcb->estado);

        actualizar_metrica_estado(pcb->metricasDeEstado, nuevo_estado);

        uint64_t tiempo_ms = 0;
        if (pcb->cronometro_estado != NULL) {
            tiempo_ms = temporal_gettime(pcb->cronometro_estado);
            temporal_destroy(pcb->cronometro_estado);
            pcb->cronometro_estado = NULL;
        }

        actualizar_metrica_tiempo(pcb->metricasDeTiempo, pcb->estado, tiempo_ms);

        pcb->cronometro_estado = temporal_create();

        sem_post(sem_origen);

        if (nuevo_estado == EXITT) {
            log_info(logger_kernel, "## (<%d>) - Finaliza el proceso", pcb->pid);
            log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <EXIT>", pcb->pid, estado_anterior);

            sem_wait(sem_destino);
            pcb->estado = nuevo_estado; 
            list_add(lista_destino, pcb);
            sem_post(sem_destino);

            sem_post (&(semaforos->sem_replanificacion));
            pthread_t hilo_manejo_exit;
            pthread_create(&hilo_manejo_exit, NULL, enviar_a_memoria_proceso_saliente, (void*)pcb);
            pthread_detach(hilo_manejo_exit);
        } else {
            sem_wait(sem_destino);
            pcb->estado = nuevo_estado;
            list_add(lista_destino, pcb);
            sem_post(sem_destino);

            if (nuevo_estado == NEW)
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <NEW>", pcb->pid, estado_anterior);
            else if (nuevo_estado == READY){
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <READY>", pcb->pid, estado_anterior);
            }
            else if (nuevo_estado == EXEC)
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <EXEC>", pcb->pid, estado_anterior);
            else if (nuevo_estado == BLOCKED) {
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <BLOCKED>", pcb->pid, estado_anterior);
                pthread_t hilo_suspension;
                pthread_create(&hilo_suspension, NULL, evaluar_suspension, (void*)pcb);
                pthread_detach(hilo_suspension);
            } else if (nuevo_estado == SUSPBLOCKED) 
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <SUSPEND BLOCKED>", pcb->pid, estado_anterior);
            else if (nuevo_estado == SUSPREADY)
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <SUSPEND READY>", pcb->pid, estado_anterior);
            else
                log_info(logger_kernel, "## (%d) Pasa del estado %s al estado <%d>", pcb->pid, estado_anterior, nuevo_estado);
        }
    }
}


void pasar_new_a_ready() {
    mover_procesos(lista_new, lista_ready, &(semaforos->mutex_lista_new), &(semaforos->mutex_lista_ready), READY,PID_NO_ESPECIFICADO); 
}

char* estado_to_string(t_estado estado) {
    switch (estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case AUX: return "AUX";
        case EXEC: return "EXEC";
        case BLOCKED: return "BLOCKED";
        case EXITT: return "EXITT";
        case SUSPREADY : return "SUSPREADY";
        case SUSPBLOCKED : return "SUSPBLOCKED";
        default: return "DESCONOCIDO";
    }
}

void actualizar_metrica_estado(t_list* lista, t_estado estado) {
    for(int i = 0; i < list_size(lista); i++) {
        metrica_estado_t* me = list_get(lista, i);
        if(me->estado == estado) {
            me->cantidad++;
            return;
        }
    }

    // Si no lo encontró, lo crea
    metrica_estado_t* nuevo = malloc(sizeof(metrica_estado_t));
    nuevo->estado = estado;
    nuevo->cantidad = 1;
    list_add(lista, nuevo);
}

void actualizar_metrica_tiempo(t_list* lista, t_estado estado, uint64_t tiempo_ms) {
    for (int i = 0; i < list_size(lista); i++) {
        metrica_tiempo_t* mt = list_get(lista, i);
        if (mt->estado==estado) {
            mt->tiempo_ms += tiempo_ms;
            return;
        }
    }

    metrica_tiempo_t* nuevo = malloc(sizeof(metrica_tiempo_t));
    nuevo->estado = estado;
    nuevo->tiempo_ms = tiempo_ms;
    list_add(lista, nuevo);
}

void agregar_a_lista(t_pcb *pcb,t_list* lista,sem_t* sem){
    sem_wait(sem);
    list_add(lista,pcb);
    sem_post(sem);
}

void proceso_mas_chico(t_list* procesos){
    list_sort(procesos, comparar_por_tamanio);
}

bool comparar_por_tamanio(void* pcb1, void* pcb2) {
    t_pcb* p1 = (t_pcb*)pcb1;
    t_pcb* p2 = (t_pcb*)pcb2;

    if (p1->tamanio_proceso < p2->tamanio_proceso)
        return true;
    if (p1->tamanio_proceso > p2->tamanio_proceso)
        return false;

    return p1->pid < p2->pid;
}


void loguear_metricas(t_pcb* pcb) {
    uint64_t tiempo_new = 0, tiempo_ready = 0, tiempo_exit = 0, tiempo_blocked = 0, tiempo_exec = 0, tiempo_suspblocked = 0, tiempo_suspready = 0;
    int cant_new = 0, cant_ready = 0, cant_exit = 0, cant_blocked = 0, cant_exec = 0, cant_suspready = 0, cant_suspblocked = 0;

    for (int i = 0; i < list_size(pcb->metricasDeEstado); i++) {
        metrica_estado_t* me = list_get(pcb->metricasDeEstado, i);
        switch (me->estado) {
            case NEW:         cant_new = me->cantidad; break;
            case READY:       cant_ready = me->cantidad; break;
            case EXITT:        cant_exit = me->cantidad; break;
            case BLOCKED:     cant_blocked = me->cantidad; break;
            case SUSPBLOCKED: cant_suspblocked = me->cantidad; break;
            case SUSPREADY:   cant_suspready = me->cantidad; break;
            case EXEC:        cant_exec = me->cantidad; break;
            default: break;
        }
    }

    for (int j = 0; j < list_size(pcb->metricasDeTiempo); j++) {
        metrica_tiempo_t* mt = list_get(pcb->metricasDeTiempo, j);
        switch (mt->estado) {
            case NEW:         tiempo_new = mt->tiempo_ms; break;
            case READY:       tiempo_ready = mt->tiempo_ms; break;
            case EXIT:        tiempo_exit = mt->tiempo_ms; break;
            case BLOCKED:     tiempo_blocked = mt->tiempo_ms; break;
            case SUSPBLOCKED: tiempo_suspblocked = mt->tiempo_ms; break;
            case SUSPREADY:   tiempo_suspready = mt->tiempo_ms; break;
            case EXEC:        tiempo_exec = mt->tiempo_ms; break;
            default: break;
        }
    }

    log_info(logger_kernel,
             "## (%d) - Métricas de estado: NEW (%d) (%lums), READY (%d) (%lums), EXEC (%d) (%lums), BLOCKED (%d) (%lums), EXIT (%d) (%lums), SUSPBLOCKED (%d) (%lums), SUSPREADY (%d) (%lums)",
             pcb->pid,
             cant_new, tiempo_new,
             cant_ready, tiempo_ready,
             cant_exec, tiempo_exec,
             cant_blocked, tiempo_blocked,
             cant_exit, tiempo_exit,
             cant_suspblocked, tiempo_suspblocked,
             cant_suspready, tiempo_suspready);
}