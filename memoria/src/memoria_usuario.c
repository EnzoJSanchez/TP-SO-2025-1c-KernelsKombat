#include "../include/memoria_usuario.h"

#define LONGITUD_MAX_LINEA 256

op_code obtener_codigo_instruccion(char* codigo) {
	if(string_equals_ignore_case(codigo, "NOOP")) 			return NOOP;
	if(string_equals_ignore_case(codigo, "WRITE")) 		    return WRITE;
	if(string_equals_ignore_case(codigo, "READ")) 		    return READ;
	if(string_equals_ignore_case(codigo, "GOTO")) 			return GOTO;
	if(string_equals_ignore_case(codigo, "INIT_PROC")) 		return INIT_PROC;
	if(string_equals_ignore_case(codigo, "EXIT")) 		    return EXIT;
	if(string_equals_ignore_case(codigo, "DUMP_MEMORY"))    return DUMP_MEMORY;
	if(string_equals_ignore_case(codigo, "IO")) 		    return IO;
	else									 			    return EXIT;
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

unsigned int cant_paginas_necesarias(tamanio_proceso) {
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

void crear_tabla_de_paginas() {
    log_info(logger_memoria,"Simulo creacion de tablas de paginas. Falta implementar.");
    return;
}

bool inicializar_proceso(t_m_crear_proceso* valores_proceso) {
    //int cant_niveles = config_get_int_value(cfg_memoria,"CANTIDAD_NIVELES");
    int cant_paginas = cant_paginas_necesarias(valores_proceso->tamanio_proceso);
    bool lee_instrucciones = levantar_instrucciones(valores_proceso);

    if(!lee_instrucciones)
        return 0;

    crear_tabla_de_paginas();

    for(int i = 0; i < cant_paginas; i++) {
        t_pagina* pagina = malloc(sizeof(t_pagina));

        pagina->pid = valores_proceso->pid;
	    pagina->uso = 0;
	    pagina->modificado = 0;
	    pagina->numero_pagina = i;
        pagina->marco = asignar_marco(pagina);
        pagina->presencia = 1;
    }

    if(cant_paginas == 1)
        log_info(logger_memoria,"Se creo %d pagina",cant_paginas);
    else
        log_info(logger_memoria,"Se crearon %d paginas",cant_paginas);

    return 1;
}

void finalizar_proceso(t_m_crear_proceso* valores_proceso) {

}