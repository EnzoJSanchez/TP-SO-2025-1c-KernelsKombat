#include <../include/init_kernel.h>

//******************      SYSCALLS         *******************************
void process_create(char* ruta_instrucciones,int tam_proceso){
    t_pcb* pcb_nuevo=NULL;
     pcb_nuevo= crear_pcb(tam_proceso,ruta_instrucciones);

    sem_wait(&(semaforos->mutex_lista_global_procesos));
        list_add(lista_procesos_global,pcb_nuevo);
    sem_post(&(semaforos->mutex_lista_global_procesos));

    sem_wait(&(semaforos->mutex_lista_new));
        list_add(lista_new,pcb_nuevo); // TODO: mover_proceso();
    sem_post(&(semaforos->mutex_lista_new));

    log_info(logger_kernel,"## (<PID>:%d) Se crea el proceso - Estado: NEW",pcb_nuevo->pid);

    sem_post(&(semaforos->hay_espacio_en_memoria));
}

void memory_dump(uint32_t pid)
{   
    pthread_t hilo_dump; 
    uint32_t* pid_arg = malloc(sizeof(uint32_t));
    *pid_arg = pid;

    pthread_create(&hilo_dump,NULL,atender_dump_memory,pid_arg);
    pthread_detach(hilo_dump);
}

void* atender_dump_memory(void* arg){
    uint32_t pid = *((uint32_t*)arg);
    free(arg);
    pasar_execute_a_blocked(pid);
    sem_post(&(semaforos->conexion_memoria_dump));

    int pid_actual = pid;
    int socket_conexion_memoria = conectar_a_memoria();
    enviar_a_memoria_memory_dump(pid_actual, socket_conexion_memoria);

    int respuesta = recibir_operacion(socket_conexion_memoria);
    if (respuesta == PEDIDO_MEMORY_DUMP_RTA_ERROR){
        log_trace(logger_kernel,"Se recibio respuesta ERROR de dump para pid: %d",pid_actual);
        //Paso a exit el hilo en blocked en caso de error del dump

        t_pcb *pcb = NULL;

        pcb = buscar_en_lista(lista_procesos_global, pid_actual, &(semaforos->mutex_lista_global_procesos));

        if(pcb->estado ==BLOCKED){
            pasar_blocked_a_exit(pcb->pid);
        }
        else if(pcb->estado == SUSPBLOCKED){
            pasar_suspblocked_a_exit(pcb->pid);
        }

        sem_post (&(semaforos->sem_finalizacion_ejecucion_cpu));
        // sem_post(&(semaforos->espacio_en_cpu));
    }
    else if (respuesta == PEDIDO_MEMORY_DUMP_RTA_OK){
        log_trace(logger_kernel,"Se recibio respuesta OK de dump para  pid: %d",pid_actual);
        //Paso a ready el hilo en ready en caso de exito del dump para continuar con la ejecucion del mismo
        pasar_blocked_a_ready(pid_actual);
        //t_pcb *pcb = buscar_en_lista_y_cancelar(lista_blocked, pid_actual, &(semaforos->mutex_lista_blocked));
        //agregar_a_lista(pcb, lista_ready, &(semaforos->mutex_lista_ready));
        sem_post(&(semaforos->contador_procesos_en_ready));
            sem_post (&(semaforos->sem_replanificacion));
    }
    close(socket_conexion_memoria);
}

void enviar_a_memoria_memory_dump(int pid,int socket_conexion_memoria){
    t_paquete *paquete_dump = crear_paquete(PEDIDO_MEMORY_DUMP);
    agregar_a_paquete(paquete_dump,&(pid),sizeof(uint32_t));
    enviar_paquete(paquete_dump,socket_conexion_memoria);
    //log_trace(logger_kernel,"Se envio el pedido de dump a memoria");
    eliminar_paquete(paquete_dump);
}

/*
void ejecutar_io(char* nombre_io,int tiempo,t_list* lista_io,uint32_t pid,uint32_t pc){
    bool existe_io = false;
    t_io* io= NULL;
    for(int i = 0; i < list_size(lista_io); i++) {
        t_io* io_encontrado = list_get(lista_io, i);
        if(strcmp(io_encontrado->nombre, nombre_io) == 0) {
            existe_io = true;
            if (list_size(io_encontrado->lista_procesos_bloqueados) == 0){
                io = io_encontrado;
                break;
            }
        }
    }

    if(!existe_io || !io){
        pasar_execute_a_exit(pid);
    }
    else{
        t_pcb* pcb= buscar_en_lista(lista_exec,pid,&(semaforos->mutex_lista_exec));
        
        // Busco pcb de lista espera de io
        t_pcb_espera* pcb_espera = buscar_en_lista(lista_espera_io, pid, &(semaforos->mutex_procesos_espera_io));
        // Saco el pcb de la lista de espera
        list_remove_element(lista_espera_io, pcb_espera);
        // free(pcb_espera);

        pasar_execute_a_blocked(pid);

        if (pcb != NULL){
            log_trace(logger_kernel, "PID de PCB: %d", pcb->pid);
            agregar_a_lista(pcb,io->lista_procesos_bloqueados,&(semaforos->mutex_lista_espera_io));
            log_info(logger_kernel,"## (<%d>)- Bloqueado por IO: <%s>",pid,nombre_io);

            enviar_solicitud_io(pid,tiempo,io->socket);
        }
        // sem_post(&(semaforos->hay_espacio_en_memoria));

        //sem_post(&(semaforos->sem_io_solicitud));
    }
}
*/

void ejecutar_io(char* nombre_io,uint32_t tiempo,uint32_t pid){
    t_io* grupo = buscar_io_grupo_por_nombre(nombre_io);
    log_trace(logger_kernel,"llego a ejecutar_io");
    pthread_mutex_lock(&(semaforos->mutex_lista_io));
    log_trace(logger_kernel,"entra lock ejecutar_io");


    if(grupo == NULL){
        pasar_execute_a_exit(pid);
        return;
    }
    log_trace(logger_kernel,"llego a ejecutar_io x2");
    pasar_execute_a_blocked(pid);

    t_pcb* pcb = buscar_en_lista(lista_procesos_global,pid,&semaforos->mutex_lista_global_procesos);

    pcb->tiempo_io = tiempo;

    sem_wait(&semaforos->mutex_procesos_bloqueados_io);
    list_add(grupo->procesos_bloqueados,pcb);
    sem_post(&semaforos->mutex_procesos_bloqueados_io);
    pthread_mutex_unlock(&(semaforos->mutex_lista_io));

    log_trace(logger_kernel,"llego a ejecutar_io x3");

    t_io_instancia* io_instancia = buscar_io_libre(grupo,pcb->pid);
    
    if(io_instancia != NULL){
        enviar_solicitud_io(pid,tiempo,io_instancia->socket);
    }
    log_trace(logger_kernel,"llego a ejecutar_io x4");
}

void enviar_solicitud_io(uint32_t pid,int tiempo,int socket){
    //log_trace(logger_kernel,"enviar solicitud io (<%d>)",pid);
    t_paquete *paquete=crear_paquete(SOLICITUD_IO);
    agregar_a_paquete(paquete, &pid,sizeof(uint32_t) );
    agregar_a_paquete(paquete,&tiempo,sizeof(int));
    enviar_paquete(paquete,socket);
    eliminar_paquete(paquete);
}

t_io_instancia* buscar_io_libre(t_io* io,uint32_t pid){
    t_io_instancia* io_instancia = NULL;
    sem_wait(&semaforos->mutex_lista_io_instancias);

    
    for(int i=0; i<list_size(io->instancias);i++){
        t_io_instancia* nueva_instancia = list_get(io->instancias,i);
        if(nueva_instancia->libre == true){
            io_instancia = nueva_instancia;
            io_instancia->pid_actual = pid;
            io_instancia->libre = false;
        }
    }
    sem_post(&semaforos->mutex_lista_io_instancias);
    return io_instancia;
}

t_io* buscar_io_grupo_por_nombre( char* nombre_io){
    t_io* io = NULL;
    log_trace(logger_kernel,"esperando lock buscar_io_Grupo");
    pthread_mutex_lock(&(semaforos->mutex_lista_io));
    log_trace(logger_kernel,"entra lock buscar_io");

    
    for(int i=0; i<list_size(lista_io);i++){
        t_io* nueva_io = list_get(lista_io,i);
        if(nueva_io==NULL){
            log_trace(logger_kernel,"nueva io NULL");
            log_trace(logger_kernel, "Tamaño de la lista_io: %d", list_size(lista_io));
        }
        if(strcmp(nueva_io->nombre, nombre_io) == 0){
            io = nueva_io;
        }
    }
    pthread_mutex_unlock(&(semaforos->mutex_lista_io));
    log_trace(logger_kernel,"entra unlock buscar_io");
    return io;
}

t_io_instancia* buscar_io_instancia(int socket_io, t_io* io_grupo){
    t_io_instancia* io_instancia = NULL;
    sem_wait(&semaforos->mutex_lista_io_instancias);
    for(int i=0; i<list_size(io_grupo->instancias);i++){
        t_io_instancia* nueva_instancia = list_get(io_grupo->instancias,i);
        if(nueva_instancia-> socket == socket_io){
            io_instancia = nueva_instancia;
            io_instancia->pid_actual = -1;
            io_instancia->libre = true;
        }
    }
    sem_post(&semaforos->mutex_lista_io_instancias);
    return io_instancia;
}

t_io_instancia* buscar_otra_instancia(t_io* io_grupo, t_io_instancia* io_instancia ){
    t_io_instancia* nueva_instancia = NULL;
    sem_wait(&semaforos->mutex_lista_io_instancias);
    for(int i=0; i<list_size(io_grupo->instancias);i++){
        nueva_instancia = list_get(io_grupo->instancias,i);
        if(nueva_instancia != io_instancia ){
            return nueva_instancia;
        }
    }
    sem_post(&semaforos->mutex_lista_io_instancias);
    return nueva_instancia;
}

void desconectar_io(int socket){

    pthread_mutex_lock(&(semaforos->mutex_lista_io));
    t_io* io_grupo = list_get(lista_io,0);
    pthread_mutex_unlock(&(semaforos->mutex_lista_io));

    t_io_instancia* io_instancia = buscar_io_instancia(socket, io_grupo);

    t_io_instancia* otra_io_instancia = buscar_otra_instancia(io_grupo, io_instancia);

    if(otra_io_instancia != NULL){
        
        if(io_instancia->pid_actual != -1){

            t_pcb* pcb_actual = buscar_en_lista(lista_procesos_global,io_instancia->pid_actual,&(semaforos->mutex_lista_global_procesos));
            if(pcb_actual != NULL){
                if (pcb_actual->estado == BLOCKED) {
                    pasar_blocked_a_exit(pcb_actual->pid);
                } else if (pcb_actual->estado == SUSPBLOCKED) {
                    pasar_suspblocked_a_exit(pcb_actual->pid);
                }
            }
        }

    }else{
        sem_wait(&semaforos->mutex_procesos_bloqueados_io);
        for(int i = 0; i < list_size(io_grupo->procesos_bloqueados); i++){
            t_pcb* pcb = list_remove(io_grupo->procesos_bloqueados,i);
            if(pcb != NULL){
                if (pcb->estado == BLOCKED) {
                    pasar_blocked_a_exit(pcb->pid);
                } else if (pcb->estado == SUSPBLOCKED) {
                    pasar_suspblocked_a_exit(pcb->pid);
                }
            }
        }
        sem_post(&semaforos->mutex_procesos_bloqueados_io);
    }
    sem_wait(&semaforos->mutex_lista_io_instancias);
    list_remove_element(io_grupo->instancias, io_instancia);
    sem_wait(&semaforos->mutex_lista_io_instancias);
    sem_post (&(semaforos->sem_replanificacion));



     // Buscar la IO asociada al socket desconectado

                // if (io_encontrada != NULL) {


                //     // Si no hay otra instancia activa, eliminar todos los procesos encolados
                //     if (!otra_instancia_activa) {
                //         sem_wait(&semaforos->mutex_lista_espera_io);
                //         // log_trace(logger_kernel, "Size de lista procesos bloqueados: %d", list_size(io_encontrada->lista_procesos_bloqueados));
                        
                //         while (!list_is_empty(io_encontrada->lista_procesos_bloqueados)) {
                //             t_pcb* pcb = list_remove(io_encontrada->lista_procesos_bloqueados, 0);

                //             log_trace(logger_kernel, "IO <%s> desconectada. Proceso <%d> finaliza anormalmente", io_encontrada->nombre, pcb->pid);

                //             if (pcb->estado == BLOCKED) {
                //                 pasar_blocked_a_exit(pcb->pid);
                //             } else if (pcb->estado == SUSPBLOCKED) {
                //                 pasar_suspblocked_a_exit(pcb->pid);
                //             }

                //             sem_post(&semaforos->sem_finalizacion_ejecucion_cpu);
                //             sem_post (&(semaforos->sem_replanificacion));
                //             // sem_post(&semaforos->espacio_en_cpu); // ????????
                //         }

                //         sem_post(&semaforos->mutex_lista_espera_io);
                        
                //         // Itero la lista de procesos en espera
                //         sem_wait(&(semaforos->mutex_procesos_espera_io));
                //         t_list_iterator* iterador = list_iterator_create(lista_espera_io);
                //         t_pcb_espera* siguiente;
                //         while (list_iterator_has_next(iterador)){
                //             siguiente = list_iterator_next(iterador);
                //             // Comprobar el nombre de dispositivo
                //             if (strcmp(siguiente->nombre_io, io_encontrada->nombre) == 0) continue;
                //             // Eliminar proceso
                //             t_pcb* pcb= buscar_en_lista(lista_blocked,siguiente->pid,&(semaforos->mutex_lista_blocked));
                //             if (!pcb) {
                //                 log_trace(logger_kernel, "EL PCB es NULL");
                //                 continue;
                //                 };
                //             if (pcb->estado == BLOCKED) {
                //                 pasar_blocked_a_exit(pcb->pid);
                //             } else if (pcb->estado == SUSPBLOCKED) {
                //                 pasar_suspblocked_a_exit(pcb->pid);
                //             }
                //             list_remove_element(lista_espera_io, siguiente);
                //         }
                        
                //         sem_post(&(semaforos->mutex_procesos_espera_io));
                //     } else {
                //         list_add_all(otra_instancia_activa->lista_procesos_bloqueados, io_encontrada->lista_procesos_bloqueados);
                //     }
                    //list_remove_element(lista_io, io_encontrada);
                    // free(io_encontrada->nombre);
                    // free(io_encontrada);
}