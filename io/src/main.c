#include "../include/main.h"

pthread_t hilo_kernel;
int main(int argc, char* argv[]) {
    int socket_kernel;

    io_logger = log_create("logs_io","I/O",1,LOG_LEVEL_INFO);
    log_info(io_logger,"Iniciando modulo IO... ");

    argc = 2; // Comentar si se pasa el nombre por parametro
    argv[1] = "Impresora"; // Comentar si se pasa el nombre por parametro
    
    if(argc > 1) {
        char* interfaz_io = malloc(strlen(argv[1]));
        strcpy(interfaz_io,argv[1]);
        size_t bytes;
	    int32_t result;
        
        socket_kernel = conectar_a_kernel();

        // Para el handshake inicial
        t_paquete* paquete = crear_paquete(PAQUETE);
        agregar_a_paquete(paquete,interfaz_io,strlen(interfaz_io)+1);
        enviar_paquete(paquete,socket_kernel);

        free(interfaz_io);

        pthread_create(&(hilo_kernel),NULL,atender_kernel,NULL);
        pthread_join(hilo_kernel,NULL);
    }

    else
        log_info(io_logger,"Falta el nombre del dispositivo. Finaliza la ejecucion del modulo IO. ");

    log_destroy(io_logger);

    return 0;
}

int conectar_a_kernel() {
    int conexion_kernel = crear_conexion(io_logger,"KERNEL","127.0.0.1","8003");
    
    return conexion_kernel;
}

void* atender_kernel(){
    
    while (1) {
        
    }
    return NULL; 
}