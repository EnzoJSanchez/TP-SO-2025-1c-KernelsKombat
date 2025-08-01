#ifndef KERNEL_H_
#define KERNEL_H_
#include "../../utils/src/utils.h"
#include "semaphore.h"
#include <commons/collections/list.h>
#define HILO_MAIN 0
#define SIN_ASIGNAR -1
#define ASIGNADO 1
#include <commons/temporal.h>
#include <stdint.h>
#define PID_NO_ESPECIFICADO UINT32_MAX

typedef struct
{
    /* data */
    char *ip_memoria;
    char *puerto_memoria;
    char *puerto_dispatch;
    char *puerto_interrupt;
    char *puerto_io;
    char *algoritmo_planif; 
    char *algoritmo_planif_largo_plazo;
    int tiempo_suspension; 
    double alfa;
    char *log_level;
    int estimacion_rafaga;
    int conexion_cpu_dispatch;  //NO SE USA
    int conexion_cpu_interrupt;  //NO SE USA

} t_config_kernel;

extern t_config_kernel *config_kernel;
extern t_log *logger_kernel;
extern int contador_pid;//contador de pids de procesos
extern int socket_cpu;
extern char* nombre_cpu;
extern t_list* cpus_conectadas;
extern bool hay_espacio;

typedef enum estado{
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSREADY,
    SUSPBLOCKED,
    SUSPREADY,
    EXITT,
    AUX
} t_estado;

typedef enum {
    EXECUTE,
    FREE
}t_estado_cpu;
typedef struct{
    int socket_dispatch, socket_interrupt;
    char* nombre_cpu;
    uint32_t pid_ejecutando;
    t_estado_cpu estado;
}t_cpu;
extern t_cpu* nueva_cpu;

typedef struct {
    uint32_t pid;
    uint32_t pc;
    t_estado estado;
    t_temporal* cronometro_estado;
    t_list* metricasDeEstado;
    t_list* metricasDeTiempo;
    uint32_t tamanio_proceso;
    char* ruta_pseudocodigo;
    double estimacion_rafaga;
    uint64_t tiempo_restante;
    uint64_t tiempo_cpu;
    uint32_t tiempo_io;
    bool fue_suspendido;                // 🔹 Nuevo campo
    pthread_mutex_t mutex_pcb;          // Mutex para proteger el PCB
} t_pcb;

typedef struct{
    uint32_t pid;
    char* nombre_io;
}t_pcb_espera;

typedef struct {
    t_estado estado;
    int cantidad;
} metrica_estado_t;

typedef struct {
    t_estado estado;
    uint64_t tiempo_ms;
} metrica_tiempo_t;
/*
typedef struct{
    char* nombre;
    t_list* lista_procesos_bloqueados;
    int socket;
}t_io;
*/

typedef struct {
    int socket;
    bool libre;
    uint32_t pid_actual;
} t_io_instancia;

typedef struct {
    char* nombre;
    t_list* instancias;
    t_list* procesos_bloqueados;
} t_io;

//---------------------- HILOS ------------------------------
typedef struct{
    pthread_t hilo_planif_largo_plazo;
    pthread_t hilo_fifo;
    pthread_t hilo_sjf;
    pthread_t hilo_srt;
    pthread_t hilo_finalizacion_procesos_memoria;
    
}t_hilos;

extern t_hilos *hilos;

//---------------------------SEMAFOROS------------------------


typedef struct{
    sem_t mutex_lista_new;
    sem_t mutex_lista_ready;
    sem_t mutex_lista_exit;
    sem_t mutex_lista_aux;
    sem_t mutex_lista_exec;
    sem_t mutex_lista_blocked;
    sem_t mutex_lista_susready;
    sem_t mutex_lista_susblocked;
    sem_t mutex_lista_espera_io;
    pthread_mutex_t mutex_lista_io;
    sem_t mutex_suspension;
    sem_t mutex_procesos_bloqueados_io;
    sem_t mutex_lista_io_instancias;
    sem_t mutex_procesos_espera_io;
    sem_t inicializar_planificador;
    sem_t sem_procesos_new;//contado de procesos en new
    // sem_t sem_procesos_ready;
    // sem_t sem_espacio_liberado_por_proceso;
    sem_t mutex_lista_global_procesos;
    sem_t contador_procesos_en_ready;
    sem_t sem_replanificacion;
    sem_t espacio_en_cpu;
    sem_t espacio_en_io;
    sem_t disponibles_cpu;
    //sem_t mutex_interfaz_io;
    sem_t sem_io_sleep_en_uso;
    sem_t sem_io_solicitud;
    sem_t sem_sleep_io;
    sem_t sem_finalizacion_ejecucion_cpu;
    sem_t sem_interrupcion_srt;
    sem_t creacion_de_estructura_cpu;
    sem_t hay_espacio_en_memoria;
    sem_t mutex_conexion_dispatch;
    sem_t conexion_memoria_dump;
    pthread_mutex_t mutex_lista_cpus;
    pthread_mutex_t mutex_pcb_a_ready;
    pthread_mutex_t mutex_hay_espacio;
}t_semaforos;
extern t_semaforos* semaforos;

//------------------------------LISTAS-------------------------
extern t_list* lista_ready; 
extern t_list* lista_exec;
extern t_list* lista_aux;
extern t_list* lista_blocked;
extern t_list* lista_exit;
extern t_list* lista_new;
extern t_list* lista_suspready;
extern t_list* lista_suspblocked;
extern t_list* lista_procesos_global;
extern t_list* lista_io;
extern t_list* lista_espera_io;
extern t_list* lista_suspready;
extern t_list* lista_suspblocked;
extern t_list* procesos_esperando_io;

char* estado_to_string(t_estado estado);
int conectar_a_memoria();
void* esperar_enter_para_inicio(void* args);
void generar_conexiones_a_cpu();
void generar_conexiones_a_io();
void* procesar_conexion_dispatch(void* arg);
void* procesar_conexion_interrupt(void* arg);
void* generar_conexion_interrupt();
void* generar_conexion_dispatch();
void* procesar_conexion_io(void* arg);
void iniciar_modulo(char *ruta_config);
void cargar_config_kernel(char *ruta_config);
void process_create(char* ruta_instrucciones,int tamanio_proceso);
void enviar_notificacion_cambio_swap_a_memoria(t_pcb* un_pcb,int socket);
t_pcb* crear_pcb(int tam_proceso,char*archivo_instrucciones) ;
void enviar_solicitud_espacio_a_memoria(t_pcb* pcb_solicitante,int socket);
void enviar_notificacion_cambio_swap_a_memoria(t_pcb* un_pcb,int socket);

int recibir_resp_de_memoria_a_solicitud(int socket_memoria);
bool algoritmo_SJF(t_pcb* proceso1, t_pcb* proceso2);
void agregar_a_lista(t_pcb *pcb,t_list* lista,sem_t* sem);
void enviar_a_memoria_memory_dump(int pid,int socket_conexion_memoria);
void inicializar_hilos_largo_plazo();
void inicializar_hilos_planificador();
void crear_hilo_planificador_fifo();
void crear_hilo_planificador_sjf();
void crear_hilo_planificador_srt();
void *planificar_fifo();
void *planificar_sjf();
void *planificar_srt(); 
void *planificar_srt2(); 
void pasar_new_a_ready();
void pasar_ready_a_exit();
void pasar_new_a_exit();
void inicializar_semaforos();
uint64_t get_tiempo_actual();
void pasar_ready_a_execute(uint32_t);
void pasar_execute_a_ready(uint32_t);
void pasar_blocked_a_suspblocked(uint32_t);
void pasar_blocked_a_suspready();
void pasar_blocked_a_exit(uint32_t);
void pasar_suspblocked_a_exit(uint32_t);
void pasar_blocked_a_ready(uint32_t);
void pasar_execute_a_exit(uint32_t pid);
void pasar_aux_a_exit();
void pasar_suspready_a_ready();
void pasar_suspblocked_a_suspready(uint32_t);
void pasar_execute_a_blocked(uint32_t);
void* planificar_procesos();
void inicializar_listas();
void mostrar_pcb(t_pcb* pcb, t_log* logger);
void enviar_thread_a_cpu(t_pcb* pcb_a_ejetucar);
void ejecutar_io(char* dispositivo,uint32_t tiempo,uint32_t pid, bool ejecutando);
t_io_instancia* buscar_io_libre(t_io* io,uint32_t pid);
bool comparar_por_tamanio(void* pcb1, void* pcb2);
void proceso_mas_chico(t_list* procesos);
void actualizar_metrica_tiempo(t_list* lista, t_estado estado, uint64_t tiempo_ms);
void actualizar_metrica_estado(t_list* lista, t_estado estado);
char* estado_to_string(t_estado estado);
void *manejar_bloqueados();
bool handshake_cpu(int socket, char** nombre_cpu);
void enviar_solicitud_io(uint32_t pid,int tiempo,int socket);
void desbloquear_pcb_io(uint32_t pid, int socket_io);
bool intentar_admitir_proceso(t_list* lista, sem_t* mutex, char* nombre_lista, void (*mover_funcion)(), bool estaSuspendido);
void agregar_io(char* nombre_io, int socket_io);

void mutex_lock(char* recurso);
void mutex_create(char* nombre_mutex,int pid_mutex);
void* evaluar_suspension(void*);
void enviar_interrumpir_cpu(t_pcb* pcb, int motivo_interrrupt);
void interfaz_io();
void hilo_sleep_io();
int buscar_indice_de_mayor_prioridad();
void memory_dump(uint32_t pid);
void* atender_dump_memory(void* arg);
void manejar_interrupcion_fin_quantum();
t_pcb* buscar_en_lista_y_cancelar(t_list* lista,int pid,sem_t* sem);
t_pcb* buscar_en_lista(t_list* lista,int pid,sem_t* sem);
void enviar_respuesta_syscall_a_cpu(int respuesta);
void cancelar_hilos_asociados(int pid);
void inicializar_hilo_verificacion_fin_de_ejecucion();
void verificar_fin_ejecucion_prev_quantum();
void* enviar_a_memoria_proceso_saliente(void* t);
void agregar_socket_interrupt_a_estructura_cpu(const char* nombre_buscado, int* fd_interrupt);
t_cpu* crear_estructura_cpu(char* nombre_cpu_dispatch, int* conexion_cpu);
bool es_cpu_libre(void* cpu_sin_cast);
void asignar_proceso_a_cpu(t_cpu* cpu_a_actualizar, uint32_t* pid);
void actualizar_pc(uint32_t , uint32_t);
void* conseguir_cpu_libre(void);
void liberar_cpu(uint32_t* pid_param);
void ajustar_estimacion(uint32_t pid);
void ordenar_cola_ready_sjf();
void mover_procesos(t_list* lista_origen, t_list* lista_destino, sem_t* sem_origen, sem_t* sem_destino, t_estado nuevo_estado, uint32_t pid);
void* tiene_mayor_tiempo_estimado(void* ptr1, void* ptr2);
bool tiene_rafaga_mas_larga(void* ptr);
int obtener_socket_interrupt_cpu_por_pid(uint32_t pid) ;
t_io_instancia* buscar_io_instancia(int socket_io, t_io* io_grupo);
t_io* buscar_io_grupo_por_nombre( char* nombre_io);
void desconectar_io(int socket);
t_io* buscar_io_grupo_por_socket(int socket);
t_pcb* hay_procesos_pendientes_en_bloqueados(t_io* grupo, t_io_instancia* esta_instancia);
#endif /* KERNEL_H_ */