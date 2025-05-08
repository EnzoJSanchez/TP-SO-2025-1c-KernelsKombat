#include "../include/main.h"

pthread_t hilo_kernel;
int socket_kernel;
int main(int argc, char* argv[]) {

    io_logger = log_create("logs_io","I/O",1,LOG_LEVEL_INFO);
    log_info(io_logger,"Iniciando modulo IO... ");

    argc = 2; // Comentar si se pasa el nombre por parametro
    argv[1] = "impresora"; // Comentar si se pasa el nombre por parametro
    
    if(argc > 1) {
        char* interfaz_io = malloc(strlen(argv[1]));
        strcpy(interfaz_io,argv[1]);
        size_t bytes;
	    int32_t result;
        
        socket_kernel = conectar_a_kernel();

        enviar_io_kernel("impresora");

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

void enviar_io_kernel(char* nombre_io){
    t_paquete* paquete;   
    paquete = crear_paquete(INICIALIZAR_IO); 
    
    agregar_a_paquete(paquete,  &nombre_io,  sizeof(char));   
    enviar_paquete(paquete, socket_kernel); 
    eliminar_paquete(paquete);    
}