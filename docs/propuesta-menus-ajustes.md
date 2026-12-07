# Propuesta: menús, menú principal y ajustes

Estado: implementada, salvo «Restablecer» y la sombra de los menús. Pendiente compilar y probar.

Estado actual: cabecera, barra lateral, tarjetas y pie ya usan el diseño nuevo ([diseno-ui.md](diseno-ui.md)).
Quedan con el aspecto anterior: el menú contextual, el menú principal (⋮) y la ventana de ajustes. El diálogo
«Abrir con» se mantiene.

## 1. Menús (`MenuPanel`)

`MenuPanel` lo comparten el menú contextual, el principal, el de pestañas, el de lugares, el de orden y el de
soltar: un cambio aquí actualiza los seis.

| Cambio | Detalle |
|---|---|
| Fila en píldora | Quitar la barra de acento de 3 px (el diseño nuevo ya la eliminó). Hover con `controlFillHover`, fila con submenú abierto con `AccentFill`, radio `height / 2`. |
| Marco | `radiusCard`, borde `hairline` en lugar de `accentHairline`, sombra suave. |
| Atajos | Texto atenuado en cápsula pequeña (`controlFill`) en vez de texto suelto. |
| Acción destructiva | «Eliminar permanentemente» con `Theme.danger`. |
| Iconos | Mapa de iconos también para los ids del menú principal (hoy no tiene ninguno porque usa ids tipo `tools.terminal`). |

### Menú contextual

- Fila superior de acciones rápidas, en botones circulares: Cortar, Copiar, Pegar, Renombrar, Eliminar.
- Debajo: Abrir, Ejecutar (nuevo), Abrir con ▸, Vista previa, y Comprimir ▸ / Extraer.
- Al final: Añadir a Lugares, Copiar ruta, Propiedades.
- «Renombrar en lote», «Nueva carpeta» y «Nuevo archivo» pasan a un submenú «Más» o al menú del fondo.
- Resultado: de unas 18 filas a unas 10, con las mismas funciones.

### Menú principal (⋮)

- Sustituir los submenús Vista, Tamaño de iconos, Densidad, Ordenar por y Tema por filas con `SegmentedToggle`
  dentro del propio menú: un clic en lugar de dos.
- Fila superior: Nueva ventana, Nueva pestaña, Deshacer, Rehacer, como botones circulares.
- Interruptores (ocultos, un clic, miniaturas, panel de información) con el mismo toggle que los ajustes.
- Pie: Configuración y versión.

## 2. Ajustes (`SettingsWindow.qml`)

| Cambio | Detalle |
|---|---|
| Tarjetas | `Section` pasa de `Theme.border` y radio `radius` a `cardFill`, `hairline` y `radiusCard`. |
| Paletas | Cuadrícula de tarjetas con tres puntos de color por paleta en lugar de botones de texto. |
| Tipografía | Campo «Familia» con marcador «Sistema» y una línea de muestra con la fuente elegida. |
| Navegación | Iconos en la lista lateral y buscador «Buscar ajuste» arriba. |
| Página «Avanzado» | Reúne Rendimiento (modo ligero), Terminal, Dependencias opcionales, abrir `config.json` y la carpeta de paletas, y «Restablecer». «Comportamiento» queda con idioma, archivos, pestañas y ventanas. |
| Pie | «Cerrar» como botón circular con `Esc`, sin barra propia. |

## 3. «Abrir con»

Sin cambios de diseño. Solo se añade «Ejecutar» en el menú contextual (ya hecho, ver [menus.md](menus.md)).

## Orden sugerido

1. `MenuPanel`: píldoras, marco, atajos, iconos (bajo riesgo, afecta a todo).
2. Menú contextual con acciones rápidas.
3. Menú principal con controles segmentados.
4. Ajustes: tarjetas y paletas, después «Avanzado» y buscador.
