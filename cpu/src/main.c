#include "../include/main.h"

char *path_config;
// char *ip_cpu;
// bool fin_ciclo=false;

bool interrupcion_kernel;
instr_t *prox_inst;
int conexion_kernel_dispatch = -1;
int conexion_kernel_interrupt = -1;

int socket_memoria;
// int rta_resize;
char* cpu_nombre;

int main(int argc, char *argv[])
{
    printf("Llega aca 1");
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <nombre_cpu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    path_config = "config/cpu.config";
    cpu_nombre = argv[1];

    
    if (!init(path_config) || !cargar_configuracion(path_config))
    {
        // cerrar_programa();
        log_error(logger_cpu, "No se pudo inicializar configuración módulo cpu");
        liberar_memoria();
        return EXIT_FAILURE;
    }

    log_trace(logger_cpu, "Iniciando %s", cpu_nombre);
    path_config = "config/cpu.config";
    cpu_nombre = argv[1];

    //////////////////////////// CONEXIÓN CON MEMORIA ////////////////////////////
    log_trace(logger_cpu, "Crea la conexion con memoria");
    socket_memoria = crear_conexion(logger_cpu, "MEMORIA", cfg_cpu->IP_MEMORIA, cfg_cpu->PUERTO_MEMORIA);

    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, atender_memoria, &socket_memoria);
    // log_trace(logger_cpu,"Conexión memoria: %d",socket_memoria);
    // Obtener tamaño de página


    //////////////////////////// CONEXIONES CON KERNEL ////////////////////////////
    pthread_t hilo_cliente_dispatch;
    pthread_create(&hilo_cliente_dispatch, NULL, atender_cliente_dispatch, cfg_cpu->IP_KERNEL);
    // pthread_detach(cliente_dispatch);

    pthread_t hilo_cliente_interrupt;
    pthread_create(&hilo_cliente_interrupt, NULL, atender_cliente_interrupt, cfg_cpu->IP_KERNEL);
    // pthread_detach(cliente_interrupt);
    

    //////////////////////////// CICLO DE INSTRUCCIÓN ////////////////////////////
    pthread_t hilo_ciclo_de_instruccion;
    pthread_create(&hilo_ciclo_de_instruccion, NULL, ejecutar_ciclo_de_instrucciones, NULL);


    pthread_join(hilo_cliente_dispatch, NULL);
    pthread_join(hilo_cliente_interrupt, NULL);
    pthread_join(hilo_ciclo_de_instruccion, NULL);
    pthread_detach(hilo_memoria);
}


