#include "../include/utils_memoria.h"


pthread_mutex_t mutex_swap;


void inicializar_swapfile(char* path_swapfile, uint32_t cant_frames_swap, uint32_t tam_pagina);
void guardar_pagina_en_swap(uint32_t pid, uint32_t nro_pagina, void* contenido);
void* cargar_pagina_desde_swap(uint32_t pid, uint32_t nro_pagina);
void liberar_paginas_swap(uint32_t pid);
void close_swap();

