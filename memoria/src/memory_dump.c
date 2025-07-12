#include "../include/init_memoria.h"
#include "../include/utils_memoria.h"
#include "../include/memoria_usuario.h"
#include "../include/swap.h"
#include <time.h>
#include <unistd.h>

/* -------------------------------------------------------------------------
 *  Utilidades internas
 * -------------------------------------------------------------------------*/

/* Copia el contenido de una página –esté en RAM o en SWAP– en el buffer dst.
 * Si la página no existe aún (espacio no usado), rellena con 0 x00.          */
static void leer_pagina_completa(uint32_t pid,
                                 t_pagina *pag,
                                 void *dst /* ya reservado TAM_PAG bytes */)
{
    if (pag && pag->presencia && pag->marco != (uint32_t)-1) {
        /* Está residente: leemos del espacio de usuario.  */
        uint32_t offset = pag->marco * cfg_memoria->TAM_PAGINA;
        pthread_mutex_lock(&mutex_memoria);
        memcpy(dst, memoria_usuario + offset, cfg_memoria->TAM_PAGINA);
        pthread_mutex_unlock(&mutex_memoria);
    }
    else if (pag) {
        /* Está en SWAP: lo traemos desde el swap-file. */
        void *tmp = cargar_pagina_desde_swap(pid, pag->numero_pagina);
        if (tmp) {
            memcpy(dst, tmp, cfg_memoria->TAM_PAGINA);
            free(tmp);
        } else {
            /* No debería pasar, pero por las dudas … */
            memset(dst, 0, cfg_memoria->TAM_PAGINA);
        }
    } else {
        /* Página todavía no creada (hueco al final del address-space). */
        memset(dst, 0, cfg_memoria->TAM_PAGINA);
    }
}

/* Devuelve el puntero a la página N (0-index) recorriendo la tabla multinivel.
 * Si la entrada no existe, devuelve NULL.                                    */
static t_pagina *buscar_pagina(uint32_t pid, uint32_t numero_pag)
{
    t_tabla_paginas *tabla = obtener_tabla_raiz(pid);
    if (!tabla) return NULL;

    /* caminamos los niveles */
    for (uint32_t nivel = 1; nivel <= cfg_memoria->CANTIDAD_NIVELES; nivel++) {
        uint32_t idx = ( numero_pag /
                        (uint32_t)pow(cfg_memoria->ENTRADAS_POR_TABLA,
                                       cfg_memoria->CANTIDAD_NIVELES - nivel) )
                       % cfg_memoria->ENTRADAS_POR_TABLA;

        void *entrada = tabla->entrada[idx];
        if (!entrada) return NULL;                 /* aún sin asignar */

        if (nivel == cfg_memoria->CANTIDAD_NIVELES)
            return (t_pagina *)entrada;            /* último nivel */
        tabla = (t_tabla_paginas *)entrada;
    }
    return NULL; /* nunca llega */
}

/* -------------------------------------------------------------------------
 *  API visible: dump
 * -------------------------------------------------------------------------*/
bool realizar_memory_dump(uint32_t pid)
{
    t_tabla_paginas *tabla_raiz = obtener_tabla_raiz(pid);
    if (!tabla_raiz) {
        log_error(logger_memoria,
                  "No se encontró la tabla de páginas del PID %d", pid);
        return false;
    }

    /* nombre = <PID>-<timestamp>.dmp   */
    time_t ts = time(NULL);
    char ruta[256];
    snprintf(ruta, sizeof(ruta), "%s/%d-%ld.dmp",
             cfg_memoria->DUMP_PATH, pid, ts);

    FILE *dmp = fopen(ruta, "wb");
    if (!dmp) {
        log_error(logger_memoria,
                  "No se pudo crear el archivo dump para PID %d", pid);
        return false;
    }

    log_info(logger_memoria,
             "## PID: %d - Memory Dump solicitado (archivo: %s)", pid, ruta);

    /* cantidad total de páginas que el proceso *podría* ocupar */
    uint32_t cant_pag = paginas_proceso(obtener_tamanio_proceso(pid));

    void *buffer_pagina = malloc(cfg_memoria->TAM_PAGINA);

    for (uint32_t n = 0; n < cant_pag; n++) {
        t_pagina *pag = buscar_pagina(pid, n);
        leer_pagina_completa(pid, pag, buffer_pagina);
        fwrite(buffer_pagina, cfg_memoria->TAM_PAGINA, 1, dmp);
    }

    free(buffer_pagina);
    fclose(dmp);

    log_info(logger_memoria,
             "Dump de memoria para PID %d generado con éxito", pid);
    return true;
}
