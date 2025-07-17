#!/bin/bash

# Compilar el proyecto
make 

# Verificar que la compilación fue exitosa
if [ $? -ne 0 ]; then
  echo "La compilación falló. Abortando ejecución."
  exit 1
fi

# Ejecutar el binario con los parámetros
./bin/memoria ./config/memoria_estabilidad_general.config

