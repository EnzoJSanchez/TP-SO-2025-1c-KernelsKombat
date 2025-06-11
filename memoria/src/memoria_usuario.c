#include "../include/memoria_usuario.h"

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
}

unsigned int cant_paginas_necesarias(tamanio_proceso) {
    // Calculo las páginas que necesita el proceso
    int paginas_para_proceso = paginas_proceso(tamanio_proceso);

    // Calculo las páginas que necesito para almacenar las tablas de páginas del proceso
    int paginas_para_tablas_de_paginas = paginas_tabla_paginas(paginas_para_proceso);


    return paginas_para_proceso + paginas_para_tablas_de_paginas;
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

void inicializar_proceso(t_m_crear_proceso* valores_proceso) {
    //int cant_niveles = config_get_int_value(cfg_memoria,"CANTIDAD_NIVELES");



    return;
}