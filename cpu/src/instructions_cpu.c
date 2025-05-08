#include "../include/instructions_cpu.h"

t_proceso *proceso_deserializar(t_list*  lista_paquete_proceso ) {
    t_proceso *proceso_nuevo = malloc(sizeof(t_proceso));
   
    proceso_nuevo->pid = *((uint32_t*)list_get(lista_paquete_proceso, 0));
    log_trace(logger_cpu, "recibi el pid:%u",proceso_nuevo->pid);

    proceso_nuevo->tid = *((uint32_t*)list_get(lista_paquete_proceso, 1));
    log_trace(logger_cpu, "recibi el tid:%u",proceso_nuevo->tid);

    proceso_nuevo->registros_cpu.PC = 0;
    proceso_nuevo->registros_cpu.AX = 0;
    proceso_nuevo->registros_cpu.BX = 0;
    proceso_nuevo->registros_cpu.CX = 0;
    proceso_nuevo->registros_cpu.DX = 0;
    proceso_nuevo->registros_cpu.EX = 0;
    proceso_nuevo->registros_cpu.FX = 0;
    proceso_nuevo->registros_cpu.GX = 0;
    proceso_nuevo->registros_cpu.HX = 0;
    proceso_nuevo->registros_cpu.base = 0;
    proceso_nuevo->registros_cpu.limite = 0;
	return proceso_nuevo;
}



instr_t* instruccion_deserializar(t_list* lista_paquete_inst){
    instr_t *instruccion_nueva = malloc(sizeof(instr_t));
    log_trace(logger_cpu, "Paquete recibido Entro en instruccion deserealizar");
    char* instruccion = list_get(lista_paquete_inst, 0);
    log_trace(logger_cpu,"instruccioiin recibida: %s", instruccion);
    armar_instr(instruccion_nueva,instruccion);
  
	return instruccion_nueva;
}



void armar_instr(instr_t *instr, const char *input) {
    // Copia la cadena de entrada para no modificar el original
    char *input_copy = strdup(input);
    char *token = strtok(input_copy, " ");

    if (token == NULL) {
        free(input_copy);
        return;
    }

    log_trace(logger_cpu, "El primer token es: %s", token);

    // Inicialización completa de la estructura
    instr->id = -1;
    instr->idLength = 0;
    instr->param1 = NULL;
    instr->param1Length = 0;
    instr->param2 = NULL;
    instr->param2Length = 0;
    instr->param3 = NULL;
    instr->param3Length = 0;
    instr->param4 = NULL; 
    instr->param4Length = 0;
    instr->param5 = NULL;
    instr->param5Length = 0;

    // Asignamos el ID de la instrucción
    instr->id = str_to_tipo_instruccion(token);
    instr->idLength = strlen(token);

    int param_count = 0;
    while ((token = strtok(NULL, " ")) != NULL) {
        log_trace(logger_cpu, "Parámetro %d: %s", param_count + 1, token);
        switch (param_count) {
            case 0:
                instr->param1 = strdup(token);
                instr->param1Length = strlen(token);
                break;
            case 1:
                instr->param2 = strdup(token);
                instr->param2Length = strlen(token);
                break;
            case 2:
                instr->param3 = strdup(token);
                instr->param3Length = strlen(token);
                break;
            case 3:
                instr->param4 = strdup(token);
                instr->param4Length = strlen(token);
                break;
            case 4:
                instr->param5 = strdup(token);
                instr->param5Length = strlen(token);
                break;
            default:
                log_trace(logger_cpu, "Parámetro extra ignorado: %s", token);
                break;
        }
        param_count++;
    }

    free(input_copy);
}



void free_instr(instr_t *instr) {
    if (instr == NULL) return;

    log_trace(logger_cpu, "Liberando memoria de instr_t...");
    if (instr->param1) { free(instr->param1); instr->param1 = NULL; }
    if (instr->param2) { free(instr->param2); instr->param2 = NULL; }
    if (instr->param3) { free(instr->param3); instr->param3 = NULL; }
    if (instr->param4) { free(instr->param4); instr->param4 = NULL; }
    if (instr->param5) { free(instr->param5); instr->param5 = NULL; }

    free(instr);
    log_trace(logger_cpu, "instr_t liberado correctamente.");
}