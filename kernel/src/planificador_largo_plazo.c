#include "../include/init_kernel.h"

//No se si esto esta bien aca
t_list* lista_new;
t_list* lista_ready;
t_list* lista_exec;
t_list* lista_blocked;
t_list* lista_exit;
t_list* lista_procesos_global;
t_list* lista_espera_io;
t_list* lista_mutex;

void inicializar_listas() {
    lista_new = list_create();
    lista_ready = list_create();
    lista_exec = list_create();
    lista_exit = list_create();
    lista_blocked = list_create();
    lista_procesos_global=list_create();
    lista_espera_io = list_create();
    lista_mutex = list_create();
}
void inicializar_hilos_largo_plazo(){
    pthread_create(&(hilos->hilo_planif_largo_plazo),NULL,planificar_procesos,NULL);
}

void* planificar_procesos(){
    
    while (1) {
        sem_wait(&(semaforos->sem_procesos_new));//se ingreso un proceso
      

        sem_wait(&(semaforos->mutex_lista_new));
        t_pcb* un_pcb=NULL;
        
        bool algoritmo_fifo = config_kernel->algoritmo_planif_largo_plazo == "FIFO";

        if(algoritmo_fifo){
            un_pcb=list_get(lista_new,0);
            sem_post(&(semaforos->mutex_lista_new));
        }
        else{
            //TODO: un_pcb = proceso_mas_chico(lista_new);
            un_pcb=list_get(lista_new,0);
            sem_post(&(semaforos->mutex_lista_new));
        }

        if (un_pcb == NULL) {
            
            continue;
        }else{
            int socket_memoria=conectar_a_memoria();
            enviar_solicitud_espacio_a_memoria(un_pcb,socket_memoria);
            //TODO: copiar esta funcion
            int respuesta=recibir_resp_de_memoria_a_solicitud(socket_memoria);
            close(socket_memoria);
            if(respuesta==INICIAR_PROCESO_RTA_OK){
                log_trace(logger_kernel,"recibi ok para crear proceso");
              

                // pasar_new_a_ready();  TODO: no se puede usar por que en NEW hay procesos y en READY hay hilos
                //FIXME: REMUEVO el pcb de new por fifo, el pcb aun esta en lista_global_procesos
                //remover_de_lista(lista_new,0,&(semaforos->mutex_lista_new));
                //agregar_a_lista(tcb,lista_ready,&(semaforos->mutex_lista_ready));
                //log_trace(logger_kernel, "nuevo proceso con pid %d y tid %d",tcb->pid,tcb->tid);
                //t_tcb* prueba_tcb=(t_tcb*)list_get(lista_ready,0);

                //Le avisamos a planif_corto_plazo que tiene un thread en ready
                sem_post(&(semaforos->contador_threads_en_ready));
            }else{
                log_trace(logger_kernel, "No hay espacio en memoria para proc PCB:%d, se esperara liberacion por parte de otro proceso \n", un_pcb->pid);
                
                //el proceso continua en new hasta que se elimine otro proceso(EXIT)
            }
                 
        }
    }
    return NULL; 
}
