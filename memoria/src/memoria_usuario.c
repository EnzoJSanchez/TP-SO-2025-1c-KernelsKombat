#include "../include/memoria_usuario.h"
#include "../include/init_memoria.h"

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

bool levantar_instrucciones(t_m_crear_proceso* valores_proceso) {
    char* base_path = "src/archivos_prueba/";
    char* nombre_archivo = valores_proceso->archivo_pseudocodigo;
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
    while (fgets(line, sizeof(line), file) != NULL) {
        // Creo un nodo instruccion por cada instruccion leida del archivo
        t_instruccion* instruccion = malloc(sizeof(t_instruccion));

        instruccion->pid = valores_proceso->pid;
        instruccion->nro_instruccion = index;

        // Eliminar el salto de línea al final, si existe
        line[strcspn(line, "\n")] = '\0';

        // Dividir la línea en tokens usando espacios como delimitadores
        char *token = strtok(line," ");
        op_code cod_instr = obtener_codigo_instruccion(token);

        instruccion->codigo_instruccion = cod_instr;

        token = strtok(NULL," ");
        int i = 0; // Para recorrer el vector de parametros de la instrucción

        while (token && i < 3) {
            instruccion->parametro[i] = malloc(strlen(token) + 1);

            strcpy(instruccion->parametro[i],token);

            i++;
            token = strtok(NULL," ");
        }

        for(i; i < 3;i++)
            instruccion->parametro[i] = NULL;

        list_add(instrucciones,instruccion);

        loggear_instruccion(instruccion);

        index++;
    }

    fclose(file);

    return 1;
}

int paginas_proceso(int tamanio_proceso) {
    if((tamanio_proceso % cfg_memoria->TAM_PAGINA) == 0)
        return tamanio_proceso / cfg_memoria->TAM_PAGINA;
    else
        return (tamanio_proceso / cfg_memoria->TAM_PAGINA) + 1;
}

int paginas_tabla_paginas(int paginas_para_proceso) {
    int paginas_necesarias = 0;
    int paginas_por_nivel = 0; // Cuando actualizo cuántas páginas necesito por tabla, lo necesito POR nivel y NO por el acumulado de niveles
    
    for(int i=cfg_memoria->CANTIDAD_NIVELES;i>=1;i--) {
        // Empiezo por el nivel n hasta llegar al 1
        if((paginas_para_proceso % cfg_memoria->ENTRADAS_POR_TABLA) == 0) {
            paginas_necesarias += paginas_para_proceso / cfg_memoria->ENTRADAS_POR_TABLA;
            paginas_por_nivel = paginas_para_proceso / cfg_memoria->ENTRADAS_POR_TABLA;
        } else {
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

int marcos_disponibles() {
    t_list_iterator *i_marcos = list_iterator_create(bitmap_marcos);
    t_marco* marco;
    int marcos_disponibles = 0;

    while (list_iterator_has_next(i_marcos)) {
        marco = list_iterator_next(i_marcos);

        if (marco->libre == 1) 
            marcos_disponibles++;
    }

    list_iterator_destroy(i_marcos);

    return marcos_disponibles;
}

bool hay_espacio_disponible(t_m_crear_proceso* valores_proceso) {
    if(cant_paginas_necesarias(valores_proceso->tamanio_proceso) <= marcos_disponibles())
        return true;
    else 
        return false;
}

uint32_t asignar_marco(t_pagina* pagina) {
    t_list_iterator *i_marcos = list_iterator_create(bitmap_marcos);
    t_marco* marco;
    uint32_t nro_marco = -1;

    while (list_iterator_has_next(i_marcos)) {
        marco = list_iterator_next(i_marcos);

        if (marco->libre == 1) {
            marco->pid = pagina->pid;
	        marco->libre = 0;
	        nro_marco = marco->numero;
            
            break;
        } 
    }

    list_iterator_destroy(i_marcos);

    return nro_marco;
}

t_tabla_paginas* crear_tabla_de_paginas(uint32_t pid, int tamanio_proceso) {
    int contador_paginas = 0;
    return crear_tabla_paginas_recursiva(pid, 1, &contador_paginas, tamanio_proceso);
}

// Por recursividad necesito recorrer n niveles de tablas de páginas
t_tabla_paginas* crear_tabla_paginas_recursiva(uint32_t pid, int nivel_actual, int* contador_paginas, int tamanio_proceso) {
    t_tabla_paginas* tabla = malloc(sizeof(t_tabla_paginas));
    tabla->nivel = nivel_actual;

    int entradas = cfg_memoria->ENTRADAS_POR_TABLA;
    tabla->entrada = malloc(sizeof(void*) * entradas);

    for (int i = 0; i < entradas; i++) {
        if (nivel_actual == cfg_memoria->CANTIDAD_NIVELES) {
            // Último nivel: apunta a una página real
            t_pagina* pagina = malloc(sizeof(t_pagina));
            pagina->pid = pid;
            pagina->numero_pagina = (*contador_paginas)++;
            pagina->marco = -1;
            pagina->presencia = 0;
            pagina->uso = 0;
            pagina->modificado = 0;

            tabla->entrada[i] = pagina;

            if (*contador_paginas >= paginas_proceso(tamanio_proceso)) 
                break;
        } else {
            tabla->entrada[i] = crear_tabla_paginas_recursiva(pid, nivel_actual + 1, contador_paginas, tamanio_proceso);
        }
    }

    return tabla;
}

bool inicializar_proceso(t_m_crear_proceso* valores_proceso) {
    int cant_paginas = cant_paginas_necesarias(valores_proceso->tamanio_proceso);

    bool lee_instrucciones = levantar_instrucciones(valores_proceso);
    if (!lee_instrucciones)
        return false;

    // Dado el proceso, creo su tabla de paginas raiz
    t_tabla_paginas* tabla_raiz = crear_tabla_de_paginas(valores_proceso->pid, valores_proceso->tamanio_proceso);

    // Ahora que tengo la tabla de páginas raiz, la agrego a la lista de procesos con tablas, para saber cuales procesos tienen tablas de páginas en memoria
    t_proceso_memoria_tabla* entrada = malloc(sizeof(t_proceso_memoria_tabla));
    entrada->pid = valores_proceso->pid;
    entrada->tabla_raiz = tabla_raiz;
    list_add(procesos_con_tablas, entrada);

    for (int i = 0; i < cant_paginas; i++) {
        t_pagina* pagina = malloc(sizeof(t_pagina));
        pagina->pid = valores_proceso->pid;
        pagina->numero_pagina = i;
        pagina->uso = 0;
        pagina->modificado = 0;
        pagina->presencia = 1;
        pagina->marco = asignar_marco(pagina);


    }

    if (cant_paginas == 1)
        log_info(logger_memoria, "Se creó %d página para el proceso %d", cant_paginas, valores_proceso->pid);
    else
        log_info(logger_memoria, "Se crearon %d páginas para el proceso %d", cant_paginas, valores_proceso->pid);

    return true;
}

void finalizar_proceso(t_m_crear_proceso* valores_proceso) {

}

uint32_t leer_contenido_memoria(uint32_t dir_fisica) {
    uint32_t contenido_leido;

    pthread_mutex_lock(&mutex_memoria);
	memcpy(&contenido_leido,memoria_usuario + dir_fisica, sizeof(uint32_t));
	pthread_mutex_unlock(&mutex_memoria);

    return contenido_leido;
}

void escribir_contenido_memoria(t_mem_escritura* t_escritura) {

    pthread_mutex_lock(&mutex_memoria);
	memcpy(memoria_usuario + t_escritura->dir_fisica,t_escritura->contenido, sizeof(uint32_t));
	pthread_mutex_unlock(&mutex_memoria);

   return;
}