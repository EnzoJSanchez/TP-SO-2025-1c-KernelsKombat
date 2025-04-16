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
        un_pcb=list_get(lista_new,0);
        sem_post(&(semaforos->mutex_lista_new));

        if (un_pcb == NULL) {
            
            continue;
        }
    }
    return NULL; 
}
