#include <../include/init_kernel.h>

t_config_kernel *config_kernel;
t_log *logger_kernel;
t_hilos *hilos;
t_semaforos *semaforos;
char *ip_cpu;
int contador_pid;
int socket_cpu;
int servidor_kernel;
t_list* lista_io;
int fd_server_interrupt;
int fd_server_dispatch;
t_list* cpus_conectadas;
t_list* procesos_esperando_io;
bool hay_espacio = true;

void iniciar_modulo(char *ruta_config)
{   
    ip_cpu = "127.0.0.1";
    cargar_config_kernel(ruta_config);
    contador_pid = 0;
    hilos = malloc(sizeof(t_hilos));
    semaforos = malloc(sizeof(t_semaforos));
    lista_io = list_create();
    inicializar_listas();
    inicializar_semaforos();
    inicializar_hilos_largo_plazo();
    inicializar_hilos_planificador(); // corto_plazo
    cpus_conectadas = list_create();
    procesos_esperando_io = list_create();

}
void cargar_config_kernel(char *ruta_config)
{
    t_config *config = iniciar_config(ruta_config, logger_kernel);
    config_kernel = malloc(sizeof(t_config_kernel));
    config_kernel->algoritmo_planif = strdup(config_get_string_value(config, "ALGORITMO_CORTO_PLAZO"));
    config_kernel->algoritmo_planif_largo_plazo = strdup(config_get_string_value(config, "ALGORITMO_INGRESO_A_READY"));
    config_kernel->ip_memoria = strdup(config_get_string_value(config, "IP_MEMORIA"));
    config_kernel->puerto_memoria = strdup(config_get_string_value(config, "PUERTO_MEMORIA"));
    char* log_level = strdup(config_get_string_value(config, "LOG_LEVEL"));
    logger_kernel = log_create("logs_kernel.log", "KERNEL", true, log_level_from_string(log_level));
    free(log_level);
    config_kernel->log_level = strdup(config_get_string_value(config, "LOG_LEVEL"));
    config_kernel->puerto_dispatch = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH"));
    config_kernel->puerto_interrupt = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT"));
    config_kernel->puerto_io = strdup(config_get_string_value(config, "PUERTO_ESCUCHA_IO"));
    config_kernel->alfa = config_get_double_value(config, "ALFA");
    config_kernel->tiempo_suspension = config_get_int_value(config, "TIEMPO_SUSPENSION");
    config_kernel->estimacion_rafaga = config_get_int_value(config,"ESTIMACION_INICIAL");
    free(ruta_config);
    config_destroy(config);
}
void inicializar_semaforos()
{
    sem_init(&(semaforos->mutex_lista_new), 0, 1);
    sem_init(&(semaforos->mutex_lista_ready), 0, 1);
    sem_init(&(semaforos->mutex_lista_io_instancias), 0, 1);
    sem_init(&(semaforos->mutex_lista_exit), 0, 1);
    sem_init(&(semaforos->mutex_procesos_bloqueados_io), 0, 1);
    sem_init(&(semaforos->mutex_lista_aux), 0, 1);
    sem_init(&(semaforos->mutex_lista_exec), 0, 1);
    sem_init(&(semaforos->mutex_procesos_espera_io), 0, 1);
    sem_init(&(semaforos->mutex_lista_blocked), 0, 1);
    sem_init(&(semaforos->inicializar_planificador), 0, 0);
    sem_init(&(semaforos->sem_procesos_new), 0, 0);
    sem_init(&(semaforos->mutex_lista_susblocked), 0, 1);
    sem_init(&(semaforos->mutex_lista_susready), 0, 1);
    sem_init(&(semaforos->hay_espacio_en_memoria), 0, 1);
    sem_init(&(semaforos->mutex_lista_global_procesos), 0, 1);
    sem_init(&(semaforos->mutex_suspension), 0, 1);
    sem_init(&(semaforos->espacio_en_cpu), 0, 0);
    sem_init(&(semaforos->espacio_en_io), 0, 0);
    sem_init(&(semaforos->disponibles_cpu), 0, 0);
    sem_init(&(semaforos->contador_procesos_en_ready), 0, 0);
    sem_init(&(semaforos->sem_replanificacion), 0, 0);
    sem_init(&(semaforos->sem_io_sleep_en_uso),0,0); 
    sem_init(&(semaforos->sem_io_solicitud),0,0);
    sem_init(&(semaforos->sem_sleep_io),0,0);
    sem_init(&(semaforos->sem_finalizacion_ejecucion_cpu),0,0);
    sem_init(&(semaforos->sem_interrupcion_srt), 0, 0);
    sem_init(&(semaforos->mutex_lista_espera_io),0,1);
    sem_init(&(semaforos->creacion_de_estructura_cpu),0,0);
    sem_init(&(semaforos->mutex_conexion_dispatch),0,1);
    sem_init(&(semaforos->conexion_memoria_dump),0,0);
    pthread_mutex_init(&(semaforos)->mutex_lista_cpus, NULL);
    pthread_mutex_init(&(semaforos)->mutex_pcb_a_ready, NULL);
    pthread_mutex_init(&(semaforos)->mutex_lista_io,NULL);
    pthread_mutex_init(&(semaforos)->mutex_hay_espacio,NULL);
}

int conectar_a_memoria()
{
    int conexion_memoria = crear_conexion(
    logger_kernel, "MEMORIA", config_kernel->ip_memoria, config_kernel->puerto_memoria);
    
    // Hacer handshake a memoria
    int handshake_kernel = HANDSHAKE_KERNEL;
    if (send(conexion_memoria, &handshake_kernel, sizeof(uint32_t), 0) == -1) {
        log_error(logger_kernel, "Fallo al enviar handshake a Memoria");
        close(conexion_memoria);
        return false;
    }
    
    if (recibir_operacion(conexion_memoria) == HANDSHAKE_OK)
    {
        //log_trace(logger_kernel, "Handshake correcto con Memoria");
    }
    else
    {
        log_trace(logger_kernel, "Error en handshake con Memoria");
        log_trace(logger_kernel, "Cerrando conexión con Memoria");
        close(conexion_memoria);
        return false;
    }

    return conexion_memoria;
}

void iniciar_conexiones(){
    servidor_kernel = iniciar_servidor(logger_kernel, "Servidor Kernel (IO)","",config_kernel->puerto_io);

    pthread_t hilo_esperar_enter;
    pthread_create(&hilo_esperar_enter, NULL, esperar_enter_para_inicio, NULL);
    pthread_detach(hilo_esperar_enter);

    generar_conexiones_a_cpu();
    pthread_t hilo_io_conexiones;
    pthread_create(&hilo_io_conexiones, NULL, (void*) generar_conexiones_a_io, NULL);
    pthread_detach(hilo_io_conexiones);
}
void generar_conexiones_a_cpu()
{
    pthread_t conexion_cpu_dispatch_hilo;
    pthread_t conexion_cpu_interrupt_hilo;
    //log_trace(logger_kernel, "ip cpu:%s",ip_cpu);

    // Incio servidor dispatch
    fd_server_dispatch = iniciar_servidor(
        logger_kernel, "SERVER CPU DISPATCH","",config_kernel->puerto_dispatch);
    if (fd_server_dispatch == 0){
        log_error(logger_kernel, "Fallo al crear el servidor, cerrando conexion dispatch");
        return;
    }
    
    pthread_create(&conexion_cpu_dispatch_hilo, NULL, (void *)generar_conexion_dispatch, NULL);
    pthread_detach(conexion_cpu_dispatch_hilo);

    // Inicio servidor interrupt
    fd_server_interrupt = iniciar_servidor(logger_kernel, "SERVER CPU INTERRUPT","", config_kernel->puerto_interrupt);
    if (fd_server_interrupt == 0){
        log_error(logger_kernel, "Fallo al crear el servidor, cerrando conexion interrupt");
        return;
    }
    pthread_create(&conexion_cpu_interrupt_hilo, NULL, (void*) generar_conexion_interrupt, NULL);
    pthread_detach(conexion_cpu_interrupt_hilo);
}

void* esperar_enter_para_inicio(void* args) {
    getchar(); // espera que el usuario presione Enter
    sem_post(&(semaforos->inicializar_planificador));
    return NULL;
}

void generar_conexiones_a_io(){
    while (1)
    {
        int socket_aux;
        int *nuevo_socket = malloc(sizeof(int));

        socket_aux = esperar_cliente(logger_kernel, "IO", servidor_kernel);
        pthread_t hilo_io;
        *nuevo_socket = socket_aux;
        pthread_create(&hilo_io, NULL, (void *)procesar_conexion_io, nuevo_socket);
        pthread_detach(hilo_io);
        log_info(logger_kernel, "## IO conectado - FD del socket:  %d", socket_aux);
    }
}

// void iniciar_interfaz_io()
// {
//     t_io *interfaz_io = malloc(sizeof(t_io));
//     interfaz_io->en_ejecucion = false;
//     interfaz_io->thread_en_io = NULL;
//     interfaz_io->threads_en_espera = list_create();
// }
void enviar_respuesta_syscall_a_cpu(int respuesta){
    //log_trace(logger_kernel,"enviada respuesta de syscall");
    t_paquete *paquete=crear_paquete(RESPUESTA_SYSCALL);
    agregar_a_paquete(paquete, &respuesta,sizeof(int) );
    enviar_paquete(paquete,config_kernel->conexion_cpu_interrupt);
    eliminar_paquete(paquete);
}
void* generar_conexion_dispatch()
{
    while(1){
        int* conexion_cpu = malloc(sizeof(int));
        *conexion_cpu = esperar_cliente(logger_kernel, "SERVER CPU DISPATCH", fd_server_dispatch);
        pthread_t thread_cpu_dispatch;
        pthread_create(&thread_cpu_dispatch, NULL, (void*) procesar_conexion_dispatch, conexion_cpu);
        pthread_detach(thread_cpu_dispatch);
    }
}

void *procesar_conexion_dispatch(void* arg){
    int conexion_cpu = *(int *)arg;
    char* nombre_cpu_dispatch = NULL;
    // Inicio handshake 
    if (!handshake_cpu(conexion_cpu, &nombre_cpu_dispatch)){
        log_trace(logger_kernel, "Error handshake en conexión dispatch");
        return NULL;
    }
    log_trace(logger_kernel, "CPU %s realizó handshake correctamente en conexión dispatch", nombre_cpu_dispatch);

    // Asigno datos a estructura de cpu
    t_cpu* cpu = crear_estructura_cpu(nombre_cpu_dispatch, &conexion_cpu);

    // Agrego estructura cpu a la lista
    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    list_add(cpus_conectadas, cpu);
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);

    // Dejo que ejecute interrupt
    sem_post(&(semaforos->creacion_de_estructura_cpu));
    // sem_post(&(semaforos->disponibles_cpu));
    free(arg);
    // TODO: operaciones a ejecutar
    while (1)
    {

        int fd_conexion_cpu = conexion_cpu;
        int operacion = recibir_operacion(fd_conexion_cpu);
        //log_trace(logger_kernel, "se recibio el codigo de operacion: %d", operacion);
        switch (operacion)
        {

        case PROCESO_CREAR:

            t_list *param_creacion = recibir_paquete(fd_conexion_cpu);
            char *ruta_codigo = list_get(param_creacion, 0);
            uint32_t tamanio_proceso = *((uint32_t *)list_get(param_creacion, 1));
            uint32_t pid_proceso_ejecutando = *((uint32_t *)list_get(param_creacion, 2));

            process_create(ruta_codigo, tamanio_proceso);

            //enviar_respuesta_syscall_a_cpu(CONTINUA_EJECUTANDO_HILO);
            list_destroy_and_destroy_elements(param_creacion, free);
            log_info(logger_kernel,"## (%d) - Solicitó syscall: INIT_PROC", pid_proceso_ejecutando);

            break;
        case PROCESO_SALIR:
            t_list *params_proceso_salir = recibir_paquete(fd_conexion_cpu);
            uint32_t pid_proceso_salir= *((uint32_t*) list_get(params_proceso_salir, 0));
            log_info(logger_kernel, "## (<%d>) - Solicitó syscall: EXIT:", pid_proceso_salir);
            
            pasar_execute_a_exit(pid_proceso_salir);
            sem_post(&(semaforos->sem_replanificacion));
            sem_post (&(semaforos->sem_finalizacion_ejecucion_cpu));
            liberar_cpu(&pid_proceso_salir);
            //enviar_respuesta_syscall_a_cpu(REPLANIFICACION);
            // sem_post(&(semaforos->espacio_en_cpu));
            list_destroy_and_destroy_elements(params_proceso_salir, free);
        break;
        case PROCESO_DEVUELTO:
            t_list* datos = recibir_paquete(fd_conexion_cpu);
            uint32_t pid_proceso_devuelto = *((uint32_t*) list_get(datos, 0));
            uint32_t nuevo_pc = *((uint32_t*) list_get(datos, 1));

            actualizar_pc(pid_proceso_devuelto,nuevo_pc);
            ajustar_estimacion(pid_proceso_devuelto);
            pasar_execute_a_ready(pid_proceso_devuelto);
            sem_post(&(semaforos->contador_procesos_en_ready));
            sem_post (&(semaforos->sem_replanificacion));

            //sem_post(&(semaforos->sem_interrupcion_srt));
            // Libero cpu
            liberar_cpu(&pid_proceso_devuelto);
            
            list_destroy_and_destroy_elements(datos, free);
        break;
        case PEDIDO_MEMORY_DUMP:
            t_list* dump_args=recibir_paquete(fd_conexion_cpu);
            uint32_t pid_dump_args = *((uint32_t*) list_get(dump_args, 0));
            uint32_t pc_dump_args = *((uint32_t*) list_get(dump_args, 1));

            log_info(logger_kernel, "## (<%d>:) - Solicitó syscall: MEMORY_DUMP",pid_dump_args);

            actualizar_pc(pid_dump_args,pc_dump_args);
            ajustar_estimacion(pid_dump_args);

            sem_post (&(semaforos->sem_finalizacion_ejecucion_cpu));
            memory_dump(pid_dump_args);
            sem_wait(&(semaforos->conexion_memoria_dump));
    
            sem_post (&(semaforos->sem_replanificacion));
            // Libero cpu
            liberar_cpu(&pid_dump_args);

            //enviar_respuesta_syscall_a_cpu(REPLANIFICACION);
            // sem_post(&(semaforos->espacio_en_cpu));
            list_destroy_and_destroy_elements(dump_args,free);
            break;
        case IO_EJECUTAR:
            sem_post (&(semaforos->sem_finalizacion_ejecucion_cpu));
           
            t_list *params_io = recibir_paquete(fd_conexion_cpu);
            uint32_t tiempo_io = *((uint32_t *)list_get(params_io, 1));
            uint32_t pid = *((uint32_t *)list_get(params_io, 0));
            char* dispositivo = strdup((char*) list_get(params_io, 2));
            uint32_t pc = *((uint32_t *)list_get(params_io, 3));

            log_info(logger_kernel, "## (<%d>) - Solicitó syscall: IO", pid);

            actualizar_pc(pid,pc);
            ajustar_estimacion(pid);
            
            ejecutar_io(dispositivo,tiempo_io,pid, true);
            
            sem_post (&(semaforos->sem_replanificacion));

            // Libero cpu
            liberar_cpu(&pid);

            // Libero memoria de dispositivo
            free(dispositivo);

            //enviar_respuesta_syscall_a_cpu(REPLANIFICACION);
            list_destroy_and_destroy_elements(params_io,free);
 
            break;
            
        
        default:
            log_trace(logger_kernel," OPERACION INVALIDA RECIBIDA DE CPU ");
            free(nombre_cpu_dispatch); // agregue esto
            
            return EXIT_FAILURE;
         break;
        }
    }
}

bool handshake_cpu(int socket, char** nombre_cpu){

    int cod = recibir_operacion(socket);
    if (cod != HANDSHAKE){
        log_trace(logger_kernel, "EL código no corresponde a handshake");
        return false;
    }
    t_list *params_para_creacion = recibir_paquete(socket);
    *nombre_cpu = (char*) list_get(params_para_creacion, 0);

    // list_destroy_and_destroy_elements(params_para_creacion, free);
    // log_trace(logger_kernel, "------>>> El nombre de la CPU es: %s", *nombre_cpu);

    // Devolver respuesta de handshake
    int respuestaOk = HANDSHAKE_OK;
    send(socket, &respuestaOk, sizeof(uint32_t), 0);
    list_destroy(params_para_creacion);

    return true;
}

void* generar_conexion_interrupt(){

    
    log_trace(logger_kernel, "EL valor de server interrupt es: %d", fd_server_interrupt);
    while(1){
        int* conexion_cpu = malloc(sizeof(int));
        *conexion_cpu = esperar_cliente(logger_kernel, "SERVER CPU INTERRUPT", fd_server_interrupt);
        pthread_t thread_cpu_interrupt;
        pthread_create(&thread_cpu_interrupt, NULL, (void*) procesar_conexion_interrupt, conexion_cpu);
        pthread_detach(thread_cpu_interrupt);
    }
}

void* procesar_conexion_interrupt(void* arg){
    int conexion_cpu = *(int *)arg;
    char* nombre_cpu_interrupt = NULL;

    free(arg);
    // Inicio handshake
    if (!handshake_cpu(conexion_cpu, &nombre_cpu_interrupt)){
         log_trace(logger_kernel, "Error handshake en conexión interrupt");
        return NULL;
    }

    // Espero que este lista la estructura cpu
    sem_wait(&(semaforos->creacion_de_estructura_cpu));

    agregar_socket_interrupt_a_estructura_cpu(nombre_cpu_interrupt, &conexion_cpu);
    
    // Aviso que hay una cpu nueva para utilizarce
    sem_post(&(semaforos->espacio_en_cpu));

    log_trace(logger_kernel, "CPU %s realizó handshake correctamente en conexión interrupt", nombre_cpu_interrupt);
    free(nombre_cpu_interrupt); // agregue esto
}

void* procesar_conexion_io(void* arg)
{
    // TODO: operaciones a ejecutar
    int fd_conexion_io =*((int*)arg);
    free(arg);
    while (1)
    {
        
        int operacion = recibir_operacion(fd_conexion_io);
        if(operacion <= 0){
            log_trace(logger_kernel, "IO DESCONECTADA");
            desconectar_io(fd_conexion_io);
            close(fd_conexion_io);
            pthread_exit(NULL);
            return;
        }
        switch (operacion)
        {
            case HANDSHAKE:
                t_list *params_para_creacion = recibir_paquete(fd_conexion_io);
                char *nombre_io = list_get(params_para_creacion, 0);
                agregar_io(nombre_io,fd_conexion_io);
                sem_post(&(semaforos->espacio_en_io));
                list_destroy_and_destroy_elements(params_para_creacion, free);
            break;
            case IO_FINALIZADA:
                t_list *params = recibir_paquete(fd_conexion_io);
                if (!params || list_size(params) < 1) {
                    log_error(logger_kernel, "Error: paquete vacío o nulo en IO_FINALIZADA");
                    break;
                }

                uint32_t pid = *(uint32_t*) list_get(params, 0);

                //log_trace(logger_kernel, "PID recibido desde IO_FINALIZADA: %u", pid);
                desbloquear_pcb_io(pid, fd_conexion_io);
                sem_post(&(semaforos->espacio_en_io));
                sem_post (&(semaforos->sem_replanificacion));
                list_destroy_and_destroy_elements(params, free);

            // list_destroy_and_destroy_
            // TODO: agregar IO_Desconexion 

            break;
            default:
                log_trace(logger_kernel, "IO DESCONECTADA");
                desconectar_io(fd_conexion_io);
                log_trace(logger_kernel, "FIN IO DESCONECTADA");

                // Buscar la IO asociada al socket desconectado
                // t_io* io_encontrada = NULL;
                // sem_wait(&semaforos->mutex_lista_io);
                // t_io* io;
                // for (int i = 0; i < list_size(lista_io); i++) {
                //     io = list_get(lista_io, i);
                //     if (io->socket == fd_conexion_io) {
                //         io_encontrada = io;
                //         break;
                //     }
                // }
                // sem_post(&semaforos->mutex_lista_io);

                // if (io_encontrada != NULL) {
                //     // Validar si hay otra instancia activa con el mismo nombre
                //     t_io* otra_instancia_activa = NULL;
                //     t_io* otra_io;
                //     sem_wait(&semaforos->mutex_lista_io);
                //     for (int i = 0; i < list_size(lista_io); i++) {
                //         otra_io = list_get(lista_io, i);
                //         if (otra_io != io_encontrada &&
                //             strcmp(otra_io->nombre, io_encontrada->nombre) == 0) {
                //             otra_instancia_activa = otra_io;
                //             break;
                //         }
                //     }
                //     sem_post(&semaforos->mutex_lista_io);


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
                     close(fd_conexion_io);
                    pthread_exit(NULL);
                break;
        }
    }
    return NULL;
}

/*
void agregar_io(char* nombre_io, int socket_io){
    //SEMAFOROS
    t_io *io = malloc(sizeof(t_io));
    io -> nombre = nombre_io;
    io->lista_procesos_bloqueados = list_create();
    io->socket = socket_io;
    list_add(lista_io, io);
}
*/

void agregar_io(char* nombre_io, int socket_io) {
    t_io* grupo = buscar_io_grupo_por_nombre(nombre_io);
    
    pthread_mutex_lock(&(semaforos->mutex_lista_io));

    // Si no existe el grupo lo creo
    if (grupo == NULL) {
        grupo = malloc(sizeof(t_io));
        grupo->nombre = strdup(nombre_io);
        grupo->instancias = list_create();
        grupo->procesos_bloqueados = list_create();
        list_add(lista_io, grupo);
    }

    t_io_instancia* instancia = malloc(sizeof(t_io_instancia));
    instancia->socket = socket_io;
    instancia->libre = true;
    instancia->pid_actual = -1;
    list_add(grupo->instancias, instancia);

    pthread_mutex_unlock(&(semaforos->mutex_lista_io));
}

/*
void desbloquear_pcb_io(uint32_t pid, int socket_io) {

    // Buscar la IO por su socket
    t_io* io_encontrada = NULL;
    sem_wait(&semaforos->mutex_lista_io);
    for (int i = 0; i < list_size(lista_io); i++) {
        t_io* io = list_get(lista_io, i);
        if (io->socket == socket_io) {
            io_encontrada = io;
            break;
        }
    }
    sem_post(&semaforos->mutex_lista_io);

    if (io_encontrada == NULL) {
        log_info(logger_kernel, "No se encontró una IO con socket %d", socket_io);
        return;
    }
    log_trace(logger_kernel, "se encontró una IO con socket %d", socket_io);
    // Buscar y remover el proceso por PID en la lista de bloqueados
    sem_wait(&semaforos->mutex_lista_espera_io);
    for (int i = 0; i < list_size(io_encontrada->lista_procesos_bloqueados); i++) {
        t_pcb* pcb = list_get(io_encontrada->lista_procesos_bloqueados, i);
        if (pcb->pid == pid) {
            list_remove(io_encontrada->lista_procesos_bloqueados, i);
            log_info(logger_kernel, "## (<%d>) finalizó IO y pasa a READY", pid);
            sem_post(&semaforos->mutex_lista_espera_io);
            if(pcb->estado ==BLOCKED){
                pasar_blocked_a_ready(pcb->pid);
                sem_post(&(semaforos->contador_procesos_en_ready));
                sem_post (&(semaforos->sem_replanificacion));
               // sem_post(&(semaforos->espacio_en_cpu));
                
            }
            else if(pcb->estado == SUSPBLOCKED){
                pasar_suspblocked_a_suspready(pcb->pid);
                sem_post(&(semaforos->hay_espacio_en_memoria));
                // sem_post(&(semaforos->sem_procesos_new)); // ???????
            }
            
            return;
        }
    }

    log_info(logger_kernel, "No se encontró el PID %d en la cola de IO '%s'", pid, io_encontrada->nombre);
    sem_post(&semaforos->mutex_lista_espera_io);
}
*/

void desbloquear_pcb_io(uint32_t pid,int socket_io){
    t_pcb* pcb = buscar_en_lista(lista_procesos_global,pid,&(semaforos->mutex_lista_global_procesos));
    log_info(logger_kernel, "IO FINALIZADA para PID %d", pcb->pid);
    if(pcb->estado == BLOCKED){
        pasar_blocked_a_ready(pid);
        sem_post(&(semaforos->contador_procesos_en_ready));
    }
    else if(pcb->estado == SUSPBLOCKED){
        pasar_suspblocked_a_suspready(pid);
        sem_post(&(semaforos->hay_espacio_en_memoria)); 
        pthread_mutex_lock(&(semaforos->mutex_hay_espacio));
        hay_espacio = true;
        pthread_mutex_unlock(&(semaforos->mutex_hay_espacio));
    }
    //TODO: SIN MULTIPLES GRUPOS

    pthread_mutex_lock(&(semaforos->mutex_lista_io));
    t_io* io_grupo = list_get(lista_io,0);
    pthread_mutex_unlock(&(semaforos->mutex_lista_io));

    t_io_instancia* io_instancia = buscar_io_instancia(socket_io,io_grupo);
    
    bool tiene_pid(void* elemento) {
        t_pcb* pcb = (t_pcb*)elemento;
        return pcb->pid == pid;
    }

    sem_wait(&semaforos->mutex_procesos_bloqueados_io);
    
    log_info(logger_kernel, "ANTES de sacar el proceso:");
    log_lista_bloqueados(io_grupo->procesos_bloqueados);
        list_remove_by_condition(io_grupo->procesos_bloqueados, tiene_pid);
    log_info(logger_kernel, "DESPUÉS de sacar el proceso:");
    log_lista_bloqueados(io_grupo->procesos_bloqueados);
    sem_post(&semaforos->mutex_procesos_bloqueados_io);

    t_pcb* hay_pendiente = hay_procesos_pendientes_en_bloqueados(io_grupo,io_instancia);

    if(hay_pendiente!=NULL){

        bool tiene_pid_bloqueado(void* elemento) {
        t_pcb* pcb = (t_pcb*)elemento;
        return pcb->pid == hay_pendiente->pid;
        }

        sem_wait(&semaforos->mutex_procesos_bloqueados_io);
        list_remove_by_condition(io_grupo->procesos_bloqueados, tiene_pid_bloqueado);
        sem_post(&semaforos->mutex_procesos_bloqueados_io);
        
        ejecutar_io(io_grupo->nombre,hay_pendiente->tiempo_io,hay_pendiente->pid, false);

        return;
    }
    
}
void log_lista_bloqueados(t_list* lista) {
    log_info(logger_kernel, "Procesos bloqueados (%d):", list_size(lista));
    for (int i = 0; i < list_size(lista); i++) {
        t_pcb* pcb = list_get(lista, i);
        // log_info(logger_kernel, "PCB BLOQUEADO CON - PID: %d", pcb->pid);
    }
}

t_cpu* crear_estructura_cpu(char* nombre_cpu_dispatch, int* conexion_cpu){
    t_cpu* nueva_cpu = malloc(sizeof(t_cpu));
    nueva_cpu->nombre_cpu = nombre_cpu_dispatch;
    nueva_cpu->estado = FREE;
    nueva_cpu->socket_dispatch = *conexion_cpu;
    nueva_cpu->pid_ejecutando = -1;

    return nueva_cpu;
}

void agregar_socket_interrupt_a_estructura_cpu(const char* nombre_buscado, int* fd_interrupt) {
    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    t_list_iterator* list_iterator = list_iterator_create(cpus_conectadas);

    while (list_iterator_has_next(list_iterator)) {
        t_cpu* cpu = (t_cpu*) list_iterator_next(list_iterator);

        if (strcmp(cpu->nombre_cpu, nombre_buscado) == 0) {
            cpu->socket_interrupt = *fd_interrupt;
            break;
        }
    }
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);

    list_iterator_destroy(list_iterator);
}

void* conseguir_cpu_libre(void){
    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    void* resultado = list_find(cpus_conectadas, es_cpu_libre);
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);

    return resultado;
}

bool es_cpu_libre(void* cpu_sin_cast){
    t_cpu* cpu = (t_cpu*) cpu_sin_cast;

    return cpu->estado == FREE;
}

void asignar_proceso_a_cpu(t_cpu* cpu_a_actualizar, uint32_t* pid){
    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    t_list_iterator* list_iterator = list_iterator_create(cpus_conectadas);

    while (list_iterator_has_next(list_iterator)) {
        t_cpu* cpu = (t_cpu*) list_iterator_next(list_iterator);

        if (strcmp(cpu->nombre_cpu, cpu_a_actualizar->nombre_cpu) == 0) {
            cpu->pid_ejecutando = *pid;
            cpu->estado = EXECUTE;
            break;
        }
    }
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);

    list_iterator_destroy(list_iterator);
}

void liberar_cpu(uint32_t* pid_param){
    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    t_list_iterator* list_iterator = list_iterator_create(cpus_conectadas);

    while (list_iterator_has_next(list_iterator)) {
        t_cpu* cpu = (t_cpu*) list_iterator_next(list_iterator);

        if (cpu->pid_ejecutando == *pid_param) {
            cpu->estado = FREE;
            cpu->pid_ejecutando = -1;
            break;
        }
    }
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);
    // sem_post(&(semaforos->disponibles_cpu));
    sem_post(&(semaforos->espacio_en_cpu));

    list_iterator_destroy(list_iterator);
}

void actualizar_pc(uint32_t pid, uint32_t nuevo_pc){
    t_pcb *pcb = buscar_en_lista(lista_procesos_global, pid, &(semaforos->mutex_lista_global_procesos));
    if(pcb != NULL){
        pcb->pc = nuevo_pc + 1;
    }
}

int obtener_socket_interrupt_cpu_por_pid(uint32_t pid) {
    int socket_interrupt = -1;

    pthread_mutex_lock(&(semaforos)->mutex_lista_cpus);
    t_list_iterator* list_iterator = list_iterator_create(cpus_conectadas);
    t_cpu* cpu;

    while (list_iterator_has_next(list_iterator)) {
        cpu = (t_cpu*) list_iterator_next(list_iterator);

        if (cpu->pid_ejecutando == pid) {
            socket_interrupt = cpu->socket_interrupt;
            break;
        }
    }

    list_iterator_destroy(list_iterator);
    pthread_mutex_unlock(&(semaforos)->mutex_lista_cpus);



    return socket_interrupt;
}