#include "../include/main.h"
int main(int argc, char* argv[]) {
    char* path_config = "config/kernel.config";//argv[1];
    int tamanio_proceso = 1;//argv[2];
    iniciar_modulo(path_config);
    //generar_conexiones_a_cpu();

    // Conexion con IO
    int servidor_kernel = iniciar_servidor(logger_kernel, "Servidor Kernel","127.0.0.1","8003");
    int socket_io = esperar_cliente(logger_kernel,"IO",servidor_kernel);

    t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(socket_io);
		switch (cod_op) {
            case PAQUETE:
                lista = recibir_paquete(socket_io);
                log_info(logger_kernel, "Me llegaron los siguientes valores:\n");
                list_iterate(lista, (void*) iterator);
                break;
            case -1:
                log_error(logger_kernel, "el cliente se desconecto. Terminando servidor");
                return EXIT_FAILURE;
            default:
                log_warning(logger_kernel,"Operacion desconocida. No quieras meter la pata");
                break;
		}
	}


        //    int conexion=conectar_a_memoria();
        //      int soli_hand=HANDSHAKE;
        // send(conexion,&soli_hand, sizeof(uint32_t), MSG_WAITALL);
        // log_trace(logger_kernel,"ENIVADO DESDE MAIN");
    
    //process_create(argv[2],tamanio,HILO_MAIN);//PROCESO KERNEL INICIAL
    log_trace(logger_kernel,"main envio a crear procesos y espera a que se termine el planificador largo plazo(while 1)");
    //  mostrar_pcb(list_get(lista_new,0),logger_kernel);
    //  mostrar_pcb(list_get(lista_new,1),logger_kernel);    
    pthread_join(hilos->hilo_planif_largo_plazo, NULL);
    return 0;
}

void iterator(char* value) {
	log_info(logger_kernel,"%s", value);
}