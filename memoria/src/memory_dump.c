#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_usuario.h"
#include <time.h>
#include <unistd.h>

/* -------------------------------------------------------------------------
 *  Utilidades internas
 * -------------------------------------------------------------------------*/

//vuelvo el contenido de una pagina un archivo
bool dump_pagina(FILE *archivo, uint32_t marco) {
    uint32_t offset = marco * cfg_memoria->TAM_PAGINA;
    void *contenido = malloc(cfg_memoria->TAM_PAGINA);
    if (!contenido) return false;

    pthread_mutex_lock(&mutex_memoria);
    memcpy(contenido, memoria_usuario + offset, cfg_memoria->TAM_PAGINA);
    pthread_mutex_unlock(&mutex_memoria);

    fwrite(contenido, cfg_memoria->TAM_PAGINA, 1, archivo);
    free(contenido);
    return true;
}

//recorre recursivamente las tablas de paginas de un proceso y realiza el dump de las paginas en un archivo
bool recorrer_tablas_y_dump(t_tabla_paginas *tabla, FILE *archivo) {
    for (int i = 0; i < cfg_memoria->ENTRADAS_POR_TABLA; i++) {
        if (!tabla->entrada[i]) continue;

        if (tabla->nivel == cfg_memoria->CANTIDAD_NIVELES) {
            t_pagina *pagina = (t_pagina *)tabla->entrada[i];
            if (pagina->presencia && pagina->marco != -1) {
                if (!dump_pagina(archivo, pagina->marco)) return false;
            }
        } else {
            if (!recorrer_tablas_y_dump((t_tabla_paginas *)tabla->entrada[i], archivo)) return false;
        }
    }
    return true;
}

// genera un archivo dump de un proceso dado su PID.
bool realizar_memory_dump(uint32_t pid) {
    t_tabla_paginas *tabla_raiz = obtener_tabla_raiz(pid);
    if (!tabla_raiz) {
        log_warning(logger_memoria, "No se encontró la tabla de páginas del PID %d para dump", pid);
        return false;
    }

    time_t timestamp = time(NULL);
    char nombre_archivo[256];
    snprintf(nombre_archivo, sizeof(nombre_archivo), "%s/%d-%ld.dmp", cfg_memoria->DUMP_PATH, pid, timestamp);

    FILE *archivo = fopen(nombre_archivo, "wb");
    if (!archivo) {
        log_error(logger_memoria, "No se pudo crear el archivo dump para el PID %d", pid);
        return false;
    }

    log_info(logger_memoria, "Generando dump de memoria para PID %d en archivo %s", pid, nombre_archivo);

    bool dumpOK = recorrer_tablas_y_dump(tabla_raiz, archivo);
    fclose(archivo);

    if (!dumpOK) {
        log_error(logger_memoria, "Falló al recorrer la memoria del PID %d", pid);
        remove(nombre_archivo); 
        return false;
    }

    log_info(logger_memoria, "Dump de memoria para PID %d generado con éxito", pid);
    return true;
}