# Progreso de copiar, mover, comprimir y eliminar

Documenta el porcentaje que se ve en la tarjeta flotante y en la barra de estado durante las transferencias.
Código implicado: `src/core/FileOperations.cpp` (`TransferTask`, `ArchiveTask`), `src/app/ApplicationController.{h,cpp}`,
`qml/components/OperationCard.qml` y `qml/panels/StatusBar.qml`.

## Flujo de datos

1. `TransferTask::run` calcula el tamaño total a transferir (`treeSize`, recursivo, solo archivos regulares).
2. Cada bloque escrito por `copyFile` llama a `OperationContext::bytes`, que suma a `m_doneBytes`.
3. `OperationTask::percent` convierte bytes en porcentaje y emite `FileOperations::operationPercent(int)`.
4. `ApplicationController` guarda el valor en `operationPercent` (propiedad de `App`).
5. `FileOperations::operationBytes(done, total)` se emite junto con cada porcentaje; el controlador lo expone como
   `operationDoneBytes` y `operationTotalBytes`, y guarda `operationTitle` (de `operationStarted`) y `operationItem`
   (de `operationProgress`).
6. `OperationCard.qml` (esquina inferior derecha de la ventana) y `StatusBar.qml` muestran la barra y el texto `NN%`
   mientras el valor sea `>= 0`.

## Bloques

| Bloque | Qué hace |
|---|---|
| `treeSize` | Suma el tamaño de un árbol de archivos. No sigue enlaces simbólicos. |
| `OperationContext::bytes` | Callback que `copyFile` invoca por cada bloque copiado, o con el tamaño completo si el sistema de archivos clona el archivo (`FICLONE`). |
| `TransferTask` (cálculo previo) | Suma los tamaños de las fuentes y guarda el acumulado por fuente en `cumulative`. |
| `OperationTask::percent` | Limita el valor a 0–99, ignora valores repetidos y emite como máximo una vez cada 60 ms. |
| `operationPercent` en `App` | `-1` significa «sin porcentaje». Se reinicia al empezar y al terminar cada operación. |
| `OperationCard` | Tarjeta flotante de 360 px: título, elemento actual, barra con porcentaje, «X de Y» y tiempo restante estimado (aparece tras 2 s). Se desvanece al terminar y no recibe clics. |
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
- **Comprimir**: las herramientas externas (`zip`, `tar`, `7z`) no informan su avance de forma uniforme, así que
  `ArchiveTask::execute` consulta cada 150 ms `/proc/<pid>/io` (`rchar`) del proceso y sus hijos, toma el mayor valor y lo
  compara con el tamaño total de las fuentes (`treeSize`). Si `/proc` no es legible, no se muestra porcentaje.
- Extraer muestra porcentaje solo cuando lo hace libarchive en el proceso (miembros sueltos); con herramientas externas no.
- **Eliminar**: se cuentan las entradas (archivos y carpetas) antes de borrar y se emite `operationItems` en lugar de
  `operationBytes`; la tarjeta muestra «X de Y elementos». Incluye borrar desde la papelera y vaciarla. El conteo previo
  añade un recorrido del árbol.
- **Enviar a la papelera**: cuenta solo los elementos seleccionados.
- No se puede cancelar desde la tarjeta.

## Prueba

`tst_fileoperations`: `reportsTransferPercent` copia un archivo de 32 MiB y comprueba que los valores emitidos estén
entre 0 y 99, no decrezcan y que `operationBytes` informe el total correcto.

`tst_archive`: `compressionReportsPercent` comprime 96 MiB aleatorios a `tar.gz` y comprueba lo mismo para comprimir.
