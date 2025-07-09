#include "../include/memoria_usuario.h"
#include "../include/init_memoria.h"
#include "../include/swap.h"

#define LONGITUD_MAX_LINEA 256

op_code obtener_codigo_instruccion(char* codigo) {
	if(string_equals_ignore_case(codigo, "NOOP") == 1) 			return NOOP;
	if(string_equals_ignore_case(codigo, "WRITE") == 1) 		return WRITE;
	if(string_equals_ignore_case(codigo, "READ") == 1) 		    return READ;
	if(string_equals_ignore_case(codigo, "GOTO") == 1) 			return GOTO;
	if(string_equals_ignore_case(codigo, "INIT_PROC") == 1) 	return INIT_PROC;
	if(string_equals_ignore_case(codigo, "EXIT") == 1) 		    return EXIT;
	if(string_equals_ignore_case(codigo, "DUMP_MEMORY") == 1)   return DUMP_MEMORY;
	if(string_equals_ignore_case(codigo, "IO") == 1) 		    return IO;
	else									 			        return EXIT;
}

bool levantar_instrucciones(t_m_crear_proceso *valores_proceso)
{
    char *base_path = "src/archivos_prueba/";
    char *nombre_archivo = valores_proceso->archivo_pseudocodigo;
    char ruta_completa[512];
    snprintf(ruta_completa, sizeof(ruta_completa), "%s%s", base_path, nombre_archivo);

    char* path = malloc(strlen(ruta_completa) + 1); // +1 para el terminador nulo
    if (path == NULL) {
        perror("Error al definir path de instrucciones.");
        return 1;
    }
    strcpy(path, ruta_completa);

    FILE *file = fopen(path, "r");
    int index = 0;

    if (file == NULL) {
        log_error(logger_memoria,"Error al abrir el archivo de instrucciones.");
        return 0;
    }

    char line[LONGITUD_MAX_LINEA];

    // Leo archivo línea por línea
    while (fgets(line, sizeof(line), file) != NULL)
    {
        // Creo un nodo instruccion por cada instruccion leida del archivo
        t_instruccion *instruccion = malloc(sizeof(t_instruccion));

        instruccion->pid = valores_proceso->pid;
        instruccion->nro_instruccion = index;

        // Eliminar el salto de línea al final, si existe
        line[strcspn(line, "\n")] = '\0';

        // Dividir la línea en tokens usando espacios como delimitadores
        char *token = strtok(line, " ");
        op_code cod_instr = obtener_codigo_instruccion(token);

        instruccion->codigo_instruccion = cod_instr;

        token = strtok(NULL, " ");
        int i = 0; // Para recorrer el vector de parametros de la instrucción

        while (token && i < 2) {
            instruccion->parametro[i] = malloc(strlen(token) + 1);

            strcpy(instruccion->parametro[i], token);

            i++;
            token = strtok(NULL, " ");
        }

        for (i; i < 2; i++)
            instruccion->parametro[i] = NULL;

        list_add(instrucciones, instruccion);

        loggear_instruccion(instruccion);

        index++;
    }

    fclose(file);

    return 1;
}

int paginas_proceso(int tamanio_proceso)
{
    if ((tamanio_proceso % cfg_memoria->TAM_PAGINA) == 0)
        return tamanio_proceso / cfg_memoria->TAM_PAGINA;
    else
        return (tamanio_proceso / cfg_memoria->TAM_PAGINA) + 1;
}

int paginas_tabla_paginas(int paginas_para_proceso)
{
    int paginas_necesarias = 0;
    int paginas_por_nivel = 0; // Cuando actualizo cuántas páginas necesito por tabla, lo necesito POR nivel y NO por el acumulado de niveles

    for (int i = cfg_memoria->CANTIDAD_NIVELES; i >= 1; i--)
    {
        // Empiezo por el nivel n hasta llegar al 1
        if ((paginas_para_proceso % cfg_memoria->ENTRADAS_POR_TABLA) == 0)
        {
            paginas_necesarias += paginas_para_proceso / cfg_memoria->ENTRADAS_POR_TABLA;
            paginas_por_nivel = paginas_para_proceso / cfg_memoria->ENTRADAS_POR_TABLA;
        }
        else
        {
            paginas_necesarias += (paginas_necesarias / cfg_memoria->ENTRADAS_POR_TABLA) + 1;
            paginas_por_nivel = (paginas_necesarias / cfg_memoria->ENTRADAS_POR_TABLA) + 1;
        }

        // Luego de la primera iteración, necesito calcular cuántas páginas necesito para almacenar cada nivel de cada tabla de páginas
        paginas_para_proceso = paginas_por_nivel;
    }

    return paginas_necesarias;
}

unsigned int cant_paginas_necesarias(int tamanio_proceso) {
    // Calculo las páginas que necesita el proceso
    int paginas_para_proceso = paginas_proceso(tamanio_proceso);

    // Calculo las páginas que necesito para almacenar las tablas de páginas del proceso
    // int paginas_para_tablas_de_paginas = paginas_tabla_paginas(paginas_para_proceso);

    return paginas_para_proceso; // + paginas_para_tablas_de_paginas; Comento esto suponiendo que las tablas de páginas no deben ir en los frames sino aparte
}

int marcos_disponibles()
{
    t_list_iterator *i_marcos = list_iterator_create(bitmap_marcos);
    t_marco *marco;
    int marcos_disponibles = 0;

    while (list_iterator_has_next(i_marcos))
    {
        marco = list_iterator_next(i_marcos);

        if (marco->libre == 1)
            marcos_disponibles++;
    }

    list_iterator_destroy(i_marcos);

    return marcos_disponibles;
}

bool hay_espacio_disponible(t_m_crear_proceso *valores_proceso)
{
    if (cant_paginas_necesarias(valores_proceso->tamanio_proceso) <= marcos_disponibles())
        return true;
    else
        return false;
}

uint32_t asignar_marco(t_pagina *pagina)
{
    t_list_iterator *i_marcos = list_iterator_create(bitmap_marcos);
    t_marco *marco;
    uint32_t nro_marco = -1;

    while (list_iterator_has_next(i_marcos))
    {
        marco = list_iterator_next(i_marcos);

        if (marco->libre == 1)
        {
            marco->pid = pagina->pid;
            marco->libre = 0;
            nro_marco = marco->numero;

            break;
        }
    }

    list_iterator_destroy(i_marcos);

    return nro_marco;
}

t_tabla_paginas *crear_tabla_de_paginas(uint32_t pid, int tamanio_proceso)
{
    int contador_paginas = 0;
    return crear_tabla_paginas_recursiva(pid, 1, &contador_paginas, tamanio_proceso);
}

// Por recursividad necesito recorrer n niveles de tablas de páginas
t_tabla_paginas *crear_tabla_paginas_recursiva(uint32_t pid, int nivel_actual, int *contador_paginas, int tamanio_proceso)
{
    t_tabla_paginas *tabla = malloc(sizeof(t_tabla_paginas));
    tabla->nivel = nivel_actual;

    int entradas = cfg_memoria->ENTRADAS_POR_TABLA;
    tabla->entrada = malloc(sizeof(void *) * entradas);

    for (int i = 0; i < entradas; i++)
    {
        if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES)
        {
            // Último nivel: apunta a una página real
            t_pagina *pagina = malloc(sizeof(t_pagina));
            pagina->pid = pid;
            pagina->numero_pagina = (*contador_paginas)++;
            pagina->marco = -1;
            pagina->presencia = 0;
            pagina->uso = 0;
            pagina->modificado = 0;

            tabla->entrada[i] = pagina;

            if (*contador_paginas >= paginas_proceso(tamanio_proceso))
                break;
        }
        else
        {
            tabla->entrada[i] = crear_tabla_paginas_recursiva(pid, nivel_actual + 1, contador_paginas, tamanio_proceso);
        }
    }

    return tabla;
}

void liberar_tabla_paginas_recursiva(t_tabla_paginas *tabla)
{
    if (!tabla)
        return;

    for (int i = 0; i < cfg_memoria->ENTRADAS_POR_TABLA; i++)
    {
        if (tabla->entrada[i] == NULL)
            continue;

        if (tabla->nivel == cfg_memoria->CANTIDAD_NIVELES)
        {
            // Si es el último nivel, libero la página
            t_pagina *pagina = (t_pagina *)tabla->entrada[i];

            // Liberar marco si corresponde
            if (pagina->presencia && pagina->marco != -1)
            {
                t_marco *marco = list_get(bitmap_marcos, pagina->marco);
                marco->libre = 1;
                marco->pid = 0;
            }

            free(pagina);
        }
        else
        {
            // SI no es el ultimo nivel, libero la tabla de paginas intermedia
            liberar_tabla_paginas_recursiva((t_tabla_paginas *)tabla->entrada[i]);
        }
    }

    free(tabla->entrada);
    free(tabla);
}

// Libero todas las tablas de páginas y páginas asociadas a un proceso dado su PID
void liberar_tablas_proceso(uint32_t pid)
{
    for (int i = 0; i < list_size(procesos_con_tablas); i++)
    {
        t_proceso_memoria_tabla *entrada = list_get(procesos_con_tablas, i);
        if (entrada->pid == pid)
        {
            liberar_tabla_paginas_recursiva(entrada->tabla_raiz);
            list_remove(procesos_con_tablas, i);
            free(entrada);
            log_info(logger_memoria, "Se liberaron las estructuras de memoria para PID %d", pid);
            return;
        }
    }

    log_warning(logger_memoria, "No se encontraron estructuras de memoria para liberar del PID %d", pid);
}

// Libero los marcos fisicos asignados a un proceso dado su PID
void liberar_marcos_proceso(uint32_t pid)
{
    t_list_iterator *it = list_iterator_create(bitmap_marcos);

    while (list_iterator_has_next(it))
    {
        t_marco *marco = list_iterator_next(it);
        if (marco->pid == pid)
        {
            marco->pid = 0;
            marco->libre = 1;
        }
    }

    list_iterator_destroy(it);
}

t_tabla_paginas *obtener_tabla_raiz(uint32_t pid)
{
    for (int i = 0; i < list_size(procesos_con_tablas); i++)
    {
        t_proceso_memoria_tabla *entrada = list_get(procesos_con_tablas, i);
        if (entrada->pid == pid)
            return entrada->tabla_raiz;
    }

    log_error(logger_memoria, "No se encontró tabla de páginas raíz para PID %d", pid);
    return NULL;
}

// Devuelve el marco o puntero a siguiente tabla
uint32_t responder_entrada_tp(uint32_t pid, uint32_t entrada_nivel, uint32_t nivel_actual)
{
    log_trace(logger_memoria, "Solicitud de entrada TP: PID %d - Nivel %d - Entrada %d", pid, nivel_actual, entrada_nivel);

    // Obtengo la tabla raíz
    t_tabla_paginas *tabla_actual = obtener_tabla_raiz(pid);
    if (!tabla_actual)
    {
        log_error(logger_memoria, "No se encontró tabla raíz del PID %d", pid);
        return UINT32_MAX;
    }

    for (int nivel = 1; nivel < nivel_actual; nivel++)
    {
       
        log_error(logger_memoria, "Tabla intermedia nula en nivel %d para PID %d", nivel, pid);
        return UINT32_MAX;
    }

    void *entrada = tabla_actual->entrada[entrada_nivel];
    if (!entrada)
    {
        log_error(logger_memoria, "Entrada vacía en nivel %d, entrada %d", nivel_actual, entrada_nivel);
        return UINT32_MAX;
    }

    // Devuelvo el marco si es última tabla, sino, devuelvo el puntero a la siguiente tabla
    if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES)
    {
        t_pagina *pagina = (t_pagina *)entrada;
        log_trace(logger_memoria, "PID %d: Página encontrada en marco %d", pid, pagina->marco);
        return pagina->marco;
    }
    else
    {
        uint32_t dir_logica = (uint32_t)(uintptr_t)entrada;
        log_trace(logger_memoria, "PID %d: Tabla de nivel %d enviada (dir %u)", pid, nivel_actual + 1, dir_logica);
        return dir_logica;
    }
}

void recorrer_y_guardar_paginas_en_swap(t_tabla_paginas* tabla, int nivel_actual, uint32_t pid) {
    if (!tabla) return;

    for (int i = 0; i < cfg_memoria->ENTRADAS_POR_TABLA; i++) {
        if (!tabla->entrada[i]) continue;

        if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES) {
            // si es el ultimo nivel, es una pagina
            t_pagina* pagina = (t_pagina*) tabla->entrada[i];

            if (pagina->presencia && pagina->marco != -1) {
                uint32_t offset = pagina->marco * cfg_memoria->TAM_PAGINA;
                void* contenido = malloc(cfg_memoria->TAM_PAGINA);

                pthread_mutex_lock(&mutex_memoria);
                memcpy(contenido, memoria_usuario + offset, cfg_memoria->TAM_PAGINA);
                pthread_mutex_unlock(&mutex_memoria);

                guardar_pagina_en_swap(pid, pagina->numero_pagina, contenido);

                // libero marco
                t_marco* marco = list_get(bitmap_marcos, pagina->marco);
                marco->libre = 1;
                marco->pid = 0;

                pagina->presencia = 0;
                pagina->marco = -1;

                free(contenido);

                log_trace(logger_memoria, "Página %d del PID %d movida a swap", pagina->numero_pagina, pid);
            }

        } else {
            // Sino, es una tabla de páginas intermedia, llamo recursivamente
            recorrer_y_guardar_paginas_en_swap((t_tabla_paginas*)tabla->entrada[i], nivel_actual + 1, pid);
        }
    }
}

void recorrer_y_cargar_paginas_de_swap(t_tabla_paginas* tabla, int nivel_actual, uint32_t pid) {
    if (!tabla) return;

    for (int i = 0; i < cfg_memoria->ENTRADAS_POR_TABLA; i++) {
        if (!tabla->entrada[i]) continue;

        if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES) {
            t_pagina* pagina = (t_pagina*) tabla->entrada[i];

            if (!pagina->presencia) {
                void* contenido = cargar_pagina_desde_swap(pid, pagina->numero_pagina);
                if (!contenido) {
                    log_error(logger_memoria, "No se encontró la página %d del PID %d en swap", pagina->numero_pagina, pid);
                    continue;
                }

                uint32_t marco = asignar_marco(pagina);

                if (marco == (uint32_t)-1) {
                    log_error(logger_memoria, "No hay marcos disponibles para cargar la página %d del PID %d", pagina->numero_pagina, pid);
                    free(contenido);
                    continue;
                }

                pthread_mutex_lock(&mutex_memoria);
                memcpy(memoria_usuario + marco * cfg_memoria->TAM_PAGINA, contenido, cfg_memoria->TAM_PAGINA);
                pthread_mutex_unlock(&mutex_memoria);

                pagina->marco = marco;
                pagina->presencia = 1;

                free(contenido);
                log_trace(logger_memoria, "PID %d: Página %d cargada desde SWAP al marco %d", pid, pagina->numero_pagina, marco);
            }

        } else {
            recorrer_y_cargar_paginas_de_swap((t_tabla_paginas*)tabla->entrada[i], nivel_actual + 1, pid);
        }
    }
}


void crear_metricas_al_proceso(uint32_t pid) {
    t_metricas* metricas = malloc(sizeof(t_metricas));

    metricas->pid = 0;
    metricas->accesos_tablas = 0;
    metricas->bajadas_a_swap = 0;
    metricas->escrituras = 0;
    metricas->lecturas = 0;
    metricas->instrucciones_solicitadas = 0;
    metricas->subidas_a_memoria = 0;

    return;
}

bool inicializar_proceso(t_m_crear_proceso *valores_proceso)
{
    int cant_paginas = cant_paginas_necesarias(valores_proceso->tamanio_proceso);

    bool lee_instrucciones = levantar_instrucciones(valores_proceso);
    if (!lee_instrucciones)
        return false;

    // Dado el proceso, creo su tabla de paginas raiz
    t_tabla_paginas *tabla_raiz = crear_tabla_de_paginas(valores_proceso->pid, valores_proceso->tamanio_proceso);

    // Ahora que tengo la tabla de páginas raiz, la agrego a la lista de procesos con tablas, para saber cuales procesos tienen tablas de páginas en memoria
    t_proceso_memoria_tabla *entrada = malloc(sizeof(t_proceso_memoria_tabla));
    entrada->pid = valores_proceso->pid;
    entrada->tabla_raiz = tabla_raiz;
    list_add(procesos_con_tablas, entrada);

    for (int i = 0; i < cant_paginas; i++)
    {
        t_pagina *pagina = malloc(sizeof(t_pagina));
        pagina->pid = valores_proceso->pid;
        pagina->numero_pagina = i;
        pagina->uso = 0;
        pagina->modificado = 0;
        pagina->presencia = 1;
        pagina->marco = asignar_marco(pagina);
    }

    crear_metricas_al_proceso(valores_proceso->pid);

    if (cant_paginas == 1)
        log_info(logger_memoria, "Se creó %d página para el proceso %d", cant_paginas, valores_proceso->pid);
    else
        log_info(logger_memoria, "Se crearon %d páginas para el proceso %d", cant_paginas, valores_proceso->pid);

    return true;
}


void suspender_proceso(uint32_t pid) {
    t_tabla_paginas* tabla_raiz = obtener_tabla_raiz(pid);
    if (!tabla_raiz) {
        log_error(logger_memoria, "No se encontró tabla de páginas para suspender el PID %d", pid);
        return;
    }

    recorrer_y_guardar_paginas_en_swap(tabla_raiz, 1, pid);

    log_info(logger_memoria, "PID %d: Se suspendieron las páginas y se movieron a SWAP", pid);
}

void desuspender_proceso(uint32_t pid) {
    t_tabla_paginas* tabla_raiz = obtener_tabla_raiz(pid);
    if (!tabla_raiz) {
        log_error(logger_memoria, "No se encontró tabla de páginas para desuspender el PID %d", pid);
        return;
    }

    recorrer_y_cargar_paginas_de_swap(tabla_raiz, 1, pid);

    

    log_info(logger_memoria, "PID %d: Se cargaron las páginas desde SWAP", pid);

    liberar_paginas_swap(pid);

}

void finalizar_proceso(uint32_t pid) {

    liberar_marcos_proceso(pid);
    //liberar_tablas_proceso(pid); Rompe al finalizar un proceso. Arreglar.
    liberar_paginas_swap(pid);

    return;
}

void actualizar_metricas(int op,t_metricas* metricas) {
    switch(op) {
        case 0: // Cantidad accesos a T página
            metricas->accesos_tablas++;
            break;
        case 1: // Cantidad de instrucciones solicitadas
            metricas->instrucciones_solicitadas++;
            break;
        case 2: // Cantidad de bajadas a SWAP
            metricas->bajadas_a_swap++;
            break;
        case 3: // Cantidad de subidas a Memoria Principal o al espacio contiguo de memoria
            metricas->subidas_a_memoria++;
            break;
        case 4: // Cantidad de lecturas de memoria
            metricas->lecturas++;
            break;
        case 5: // Cantidad de escrituras de memoria
            metricas->escrituras++;
            break;
        default:
            break;
    }

    return;
}

void actualizar_metricas_proceso(uint32_t pid,int operacion) {
    t_list_iterator *i_metricas = list_iterator_create(metricas_procesos);

    while (list_iterator_has_next(i_metricas)) {
        t_metricas *metricas = list_iterator_next(i_metricas);

        if (metricas->pid == pid) {
            actualizar_metricas(operacion,metricas);
            break;
        }
    }

    list_iterator_destroy(i_metricas);
    
    return;
}

void informar_metricas_proceso(uint32_t pid) {
    t_list_iterator *i_metricas = list_iterator_create(metricas_procesos);

    while (list_iterator_has_next(i_metricas)) {
        t_metricas *metricas = list_iterator_next(i_metricas);

        if (metricas->pid == pid) {
            log_info(logger_memoria,"## PID: %u - Proceso Destruido - Métricas - Acc.T.Pag: <%u>; Inst.Sol.: <%u>; SWAP: <%u>; Mem.Prin.: <%u>; Lec.Mem.: <%u>; Esc.Mem.: <%u>",metricas->pid,metricas->accesos_tablas,metricas->instrucciones_solicitadas,metricas->bajadas_a_swap,metricas->subidas_a_memoria,metricas->lecturas,metricas->escrituras);
            list_iterator_remove(metricas);
            free(metricas);
            break;
        }
    }

    list_iterator_destroy(i_metricas);

    return;
}

char* leer_contenido_memoria(uint32_t dir_fisica,uint32_t tamanio) {

    if((dir_fisica + tamanio) > cfg_memoria->TAM_MEMORIA)
        return NULL;

    char* contenido_leido = malloc(tamanio);

    pthread_mutex_lock(&mutex_memoria);
	memcpy(contenido_leido,memoria_usuario + dir_fisica, tamanio);
	pthread_mutex_unlock(&mutex_memoria);

    return contenido_leido;
}

bool escribir_contenido_memoria(t_mem_escritura* t_escritura) {

    if((t_escritura->dir_fisica + t_escritura->tamanio) > cfg_memoria->TAM_MEMORIA) {
        log_error(logger_memoria,"Se trato de escribir en una dirección inválida.");
        return 0;
    }
    
    pthread_mutex_lock(&mutex_memoria);
	memcpy(memoria_usuario + t_escritura->dir_fisica,t_escritura->contenido, t_escritura->tamanio);
    pthread_mutex_unlock(&mutex_memoria);

    return 1;
}