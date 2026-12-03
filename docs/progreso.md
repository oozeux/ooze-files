# Progreso de copiar, cortar, pegar y mover

Documenta el porcentaje que se ve en la barra de estado durante las transferencias.
Código implicado: `src/core/FileOperations.cpp` (`TransferTask`), `src/app/ApplicationController.{h,cpp}`
y `qml/panels/StatusBar.qml`.

## Flujo de datos

1. `TransferTask::run` calcula el tamaño total a transferir (`treeSize`, recursivo, solo archivos regulares).
2. Cada bloque escrito por `copyFile` llama a `OperationContext::bytes`, que suma a `m_doneBytes`.
3. `OperationTask::percent` convierte bytes en porcentaje y emite `FileOperations::operationPercent(int)`.
4. `ApplicationController` guarda el valor en `operationPercent` (propiedad de `App`).
5. `StatusBar.qml` muestra la barra y el texto `NN%` mientras el valor sea `>= 0`.

## Bloques

| Bloque | Qué hace |
|---|---|
| `treeSize` | Suma el tamaño de un árbol de archivos. No sigue enlaces simbólicos. |
| `OperationContext::bytes` | Callback que `copyFile` invoca por cada bloque copiado, o con el tamaño completo si el sistema de archivos clona el archivo (`FICLONE`). |
| `TransferTask` (cálculo previo) | Suma los tamaños de las fuentes y guarda el acumulado por fuente en `cumulative`. |
| `OperationTask::percent` | Limita el valor a 0–99, ignora valores repetidos y emite como máximo una vez cada 60 ms. |
| `operationPercent` en `App` | `-1` significa «sin porcentaje». Se reinicia al empezar y al terminar cada operación. |
| Visualizador en `StatusBar` | Barra de 120 px con el color de acento, más el porcentaje alineado a la derecha. |

## Reglas

- **Movimiento en el mismo dispositivo**: es un `rename`, no copia bytes. Su tamaño no se calcula y no se muestra porcentaje.
- **Movimiento entre dispositivos**: se copia y luego se borra el origen; el porcentaje cuenta solo la copia.
- **Fuentes ya presentes en el destino** (omitidas) y **conflictos resueltos sin copiar**: al terminar cada fuente se
  fuerza `m_doneBytes` al acumulado de esa fuente, de modo que el valor nunca retrocede ni se queda corto.
- **Operaciones rápidas**: la primera llamada a `percent` solo arranca el temporizador, así que una copia que dura menos
  de ~60 ms no llega a mostrar la barra.
- **Sin tamaño conocido** (`m_totalBytes == 0`, p. ej. restaurar de la papelera o carpetas vacías): no se emite porcentaje.
- El valor máximo emitido es 99; al terminar, `operationFinished` lo reinicia a `-1` y la barra desaparece.
- No cubre comprimir, extraer, eliminar ni enviar a la papelera.

## Prueba

`tst_fileoperations`: `reportsTransferPercent` copia un archivo de 32 MiB y comprueba que los valores emitidos estén
entre 0 y 99 y no decrezcan.
