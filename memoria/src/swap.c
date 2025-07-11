#include "../include/swap.h"

static FILE *swap_file;           // Archivo de swap, que usa funciones de archivos.
static bool *bitmap_swap;         // Bitmap para controlar frames ocupados en swap
static t_list *paginas_en_swap;   // Lista de páginas en swap, para llevar un registro de qué PID y página están en qué frame
static uint32_t tam_pagina;       // Tamaño de cada página en bytes
static uint32_t cant_frames_swap; // Cantidad de frames disponibles en swap
pthread_mutex_t mutex_swap;

void inicializar_swapfile(char *path_swapfile, uint32_t cant_frames, uint32_t tam_pag)
{
    tam_pagina = tam_pag;
    cant_frames_swap = cant_frames;
    // Creo el archivo
    swap_file = fopen(path_swapfile, "wb+");
    if (!swap_file)
    {
        log_error(logger_memoria, "No se pudo abrir o crear el archivo de swap: %s", path_swapfile);
        exit(EXIT_FAILURE);
    }

    char *buffer_vacio = malloc(tam_pagina);
    memset(buffer_vacio, 0, tam_pagina);
    // Reservo espacio en disco (swap)
    for (uint32_t i = 0; i < cant_frames; i++)
    {
        fwrite(buffer_vacio, tam_pagina, 1, swap_file);
    }
    fflush(swap_file);
    free(buffer_vacio);
    // Inicializo estructuras administrativas
    bitmap_swap = malloc(cant_frames * sizeof(bool));
    memset(bitmap_swap, 0, cant_frames * sizeof(bool));
    paginas_en_swap = list_create();
}

delay_swap(){
    usleep(cfg_memoria->RETARDO_SWAP * 1000);
}

void guardar_pagina_en_swap(uint32_t pid, uint32_t nro_pagina, void *contenido)
{
    pthread_mutex_lock(&mutex_swap);

    for (uint32_t i = 0; i < cant_frames_swap; i++)
    {
        if (!bitmap_swap[i])
        {
            bitmap_swap[i] = true;
            // Guardar contenido en el archivo
            fseek(swap_file, i * tam_pagina, SEEK_SET);
            delay_swap();
            fwrite(contenido, tam_pagina, 1, swap_file);
            fflush(swap_file);
            // Registrar el pid en la lista de páginas en swap
            t_pagina_swap *pagina = malloc(sizeof(t_pagina_swap));
            pagina->pid = pid;
            pagina->nro_pagina = nro_pagina;
            pagina->frame_swap = i;

            list_add(paginas_en_swap, pagina);

            pthread_mutex_unlock(&mutex_swap);  
            return;
        }
    }

    pthread_mutex_unlock(&mutex_swap);  
    log_error(logger_memoria, "No hay espacio en swap para guardar la pagina del PID %d\n", pid);
}

void *cargar_pagina_desde_swap(uint32_t pid, uint32_t nro_pagina)
{
    pthread_mutex_lock(&mutex_swap);

    for (int i = 0; i < list_size(paginas_en_swap); i++)
    {
        t_pagina_swap *pag = list_get(paginas_en_swap, i);
        if (pag->pid == pid && pag->nro_pagina == nro_pagina)
        {
            void *contenido = malloc(tam_pagina);
            // Leer contenido del archivo de swap, utilizando el offset para obtener la dirección fisica.
            fseek(swap_file, pag->frame_swap * tam_pagina, SEEK_SET);
            delay_swap();
            fread(contenido, tam_pagina, 1, swap_file);
            pthread_mutex_unlock(&mutex_swap);  
            return contenido;
        }
    }

    pthread_mutex_unlock(&mutex_swap);
    return NULL;
}

void liberar_paginas_swap(uint32_t pid)
{
    pthread_mutex_lock(&mutex_swap);

    for (int i = 0; i < list_size(paginas_en_swap);)
    {
        t_pagina_swap *pag = list_get(paginas_en_swap, i);
        if (pag->pid == pid)
        {
            bitmap_swap[pag->frame_swap] = false;
            list_remove(paginas_en_swap, i);
            free(pag);
        }
        else
        {
            i++;
        }
    }

    pthread_mutex_unlock(&mutex_swap);
}

void close_swap()
{
    pthread_mutex_lock(&mutex_swap);

    fclose(swap_file);
    free(bitmap_swap);
    list_destroy_and_destroy_elements(paginas_en_swap, free);

    pthread_mutex_unlock(&mutex_swap);
    sem_destroy(&mutex_swap);
}