# Menús emergentes

Documenta `qml/components/MenuPanel.qml`, `qml/components/PopupMenu.qml` y su uso
en `qml/Main.qml`.

## Problema que resuelve

Un menú dibujado a su altura natural se corta cuando la ventana es más pequeña
que el menú. Pasa sobre todo en compositores con mosaico (Hyprland en modo
`dwindle`, Niri, Sway), donde el tamaño de la ventana lo decide el compositor y
puede quedar por debajo de `minimumWidth`/`minimumHeight`.

Con la corrección, un menú nunca sale del área de la ventana: se encoge, se
recoloca y, si aún no cabe, se desplaza con la rueda.

## Dos tipos: `PopupMenu` y `MenuPanel`

QML no permite que un tipo se instancie a sí mismo, ni siquiera dentro de un
`Component`. Por eso el panel y el menú público son archivos distintos:

| Tipo | Papel |
|---|---|
| `MenuPanel` | Todo el comportamiento: filas, scroll, límites, hover y submenús. Su propiedad `submenuComponent` dice qué componente usar para un submenú. |
| `PopupMenu` | `MenuPanel` con `submenuComponent` apuntando a un `Component` interno que es otro `MenuPanel` que se referencia a sí mismo por `id`. Es el que se usa en `Main.qml`. |

Una referencia por `id` no es una instanciación recursiva, así que los submenús
pueden anidarse a cualquier profundidad.

## Submenús

Una entrada con `submenu: [ ... ]` (lista de entradas con el mismo formato) se
dibuja con un «›» y no ejecuta nada por sí misma:

- el submenú se abre al pasar el puntero por la fila o al hacer clic en ella, y
  se cierra al pasar a otra fila, al desplazar el menú o al cerrarlo;
- se coloca a la derecha de la fila, alineado con ella; si no cabe en la ventana
  se abre a la izquierda, y siempre se ajusta a los límites verticales (con
  scroll si hace falta);
- solo emite `triggeredItem(item)` (no `triggered(index)`), y la señal sube por
  la cadena de menús hasta el consumidor, que además recibe `closed()`;
- `parentMenu` enlaza cada submenú con su padre; `windowX`/`windowY` dan su
  posición en coordenadas de ventana para aplicar los mismos límites.

Las entradas de submenú de «Abrir con» llevan `appId` en lugar de `id`; la
entrada «Otra aplicación…» usa el `id` `openWithDialog`.

## Tipos de fila

Cada entrada de `items` es una de estas:

| Forma | Resultado |
|---|---|
| `{ id, label, hint, enabled, checked, danger, icon, submenu }` | Fila en píldora; `hint` se dibuja en cápsula y `danger` usa `Theme.danger`. |
| `{ separator: true }` | Línea fina. |
| `{ kind: "quick", buttons: [...] }` | Botones circulares con rótulo, que se reduce o se recorta para no solaparse; cierra el menú al pulsar. |
| `{ kind: "segmented", label, options: [...] }` | Cápsula con opciones; la marcada (`checked`) lleva `AccentFill`. No cierra el menú. Si el rótulo y la cápsula no caben en una línea, la fila se apila (rótulo arriba, cápsula debajo). |
| `{ ..., toggle: true }` | Fila con interruptor según `checked`. No cierra el menú. |

El icono sale de `icon` o del mapa `actionIcons` por `id`; `optionIcons` da icono a opciones segmentadas.

## Cabecera

`MenuPanel` acepta `header: { icon, title, subtitle }`. Solo el menú contextual la
usa (propiedad `contextHeader` de `Main.qml`). Detalles y estilo en
[identidad-visual.md](identidad-visual.md).

## Estructura de `MenuPanel.qml`

```
PopupMenu (Rectangle)
├── MouseArea            absorbe hover, clics y rueda en huecos y bordes
├── Flickable            área desplazable con el contenido
│   └── Column
│       └── Repeater     una fila por entrada de `items`
│           └── delegate Item
│               ├── separador (línea de 1 px)
│               ├── fondo con resalte al pasar el puntero
│               ├── marca de check (FileIcon)
│               ├── etiqueta (Text, se recorta con «…»)
│               ├── atajo o «›» si tiene submenú (Text)
│               ├── HoverHandler
│               └── MouseArea de la fila
├── Loader               submenú activo (otro MenuPanel)
└── ScrollIndicator      barra fina, solo visible si hay desbordamiento
```

## Propiedades

| Propiedad | Tipo | Para qué sirve |
|---|---|---|
| `items` | `var` | Lista de entradas. Cada una admite `label`, `hint`, `enabled`, `checked`, `separator` e `id`. |
| `menuWidth` | `int` | Ancho preferido (236 por defecto). |
| `boundsWidth` | `real` | Ancho del área disponible. `0` desactiva el límite. |
| `boundsHeight` | `real` | Alto del área disponible. `0` desactiva el límite. |
| `edgeMargin` | `int` | Margen mínimo contra el borde de la ventana (8). |
| `maxWidth` | solo lectura | `boundsWidth - 2 * edgeMargin`, con mínimo de 120. |
| `parentMenu` | `var` | Menú padre; `null` en los menús raíz. |
| `submenuComponent` | `Component` | Componente usado para abrir submenús. |
| `openSubIndex` | `int` | Fila con submenú abierto; `-1` si ninguno. |
| `maxHeight` | solo lectura | `boundsHeight - 2 * edgeMargin`, con mínimo de una fila. |
| `fullHeight` | solo lectura | Alto que necesitaría el contenido completo. |
| `scrollable` | solo lectura | `true` cuando `fullHeight` supera el alto real. |

Señales: `triggered(index)`, `triggeredItem(item)` y `closed()`.

## Menús de Main.qml

| Menú | Identificación de entradas |
|---|---|
| `mainMenu` | `id` de acción, vía `triggeredItem`; la estructura sale de `ActionRegistry` (`menuLayout()`). |
| `contextMenu` | Campo `id` propio de cada entrada (`handleMenuItem`), `appId` para «Abrir con» y `format` para «Comprimir». Se construye como binding, así `enabled` sigue al estado de `App`. |
| `placeMenu` | Menú de la barra lateral, disponible en todos los lugares. Lugares: «Abrir», «Abrir en pestaña nueva», «Abrir como ventana»; en Papelera además «Restaurar todo» y «Vaciar la papelera»; en Lugares y Mis Lugares, «Subir», «Bajar» y «Quitar de Lugares» (propios). Dispositivos montados: «Abrir», «Abrir en pestaña nueva», «Abrir como ventana», «Desmontar» y «Expulsar»; sin montar, «Montar y abrir» (`handlePlaceMenu`). |
| `tabMenu` | Menú contextual de una pestaña: nueva, duplicar, cerrar, cerrar las demás, cerrar las de la derecha, reabrir y copiar ruta (`handleTabMenu`). Guarda el índice en `tabMenuIndex`. |
| `sortMenu`, `dropMenu` | Índice (`triggered`), sin submenús. |

## Menú principal

Se dibuja desde `menuLayout()` en `src/app/ActionRegistry.cpp`. Orden de las
secciones:

1. Fila rápida: Ventana, Pestaña, Deshacer, Rehacer
2. Controles segmentados: Vista, Iconos, Densidad, Orden, Sentido, Tema
3. Interruptores: Mostrar ocultos, Abrir con un clic, Miniaturas, Panel de información
4. Abrir terminal aquí (`Shift+F4`), Herramientas ▸ (Nueva carpeta, Nuevo archivo, Pegar, Seleccionar todo, búsqueda, renombrado en lote, copiar ruta, recargar, paleta de comandos, carpeta de paletas)
5. Configuración

Los controles segmentados y los interruptores no cierran el menú: el cambio se ve al instante.

«Abrir terminal aquí» es la acción `tools.terminal`: abre el emulador
configurado en la carpeta de la pestaña activa (`ApplicationController::openCurrentInTerminal`).
Su atajo se declara en la tabla de acciones, que es lo que muestra el menú y la
paleta, y se activa con un `Shortcut` en `Main.qml` que queda deshabilitado
mientras haya un diálogo, una superposición, un menú abierto o un campo de texto
con foco.

## Menú contextual de un elemento

Orden de las entradas (las marcadas con * solo aparecen si procede):

1. Fila rápida: Cortar, Copiar, Pegar, Renombrar, Eliminar (en color de peligro)
2. Abrir, Ejecutar *, Ejecutar en terminal *, Marcar como ejecutable *, Abrir con ▸ *, Abrir en pestaña nueva *, Abrir como ventana *, Abrir en terminal *, Vista previa
3. Mostrar carpeta contenedora *, Comprimir ▸ *, Extraer aquí *, Copiar ruta
4. Más ▸: Renombrar en lote, Nueva carpeta, Nuevo archivo, Añadir a Lugares *, Eliminar permanentemente
5. Propiedades

Las entradas de ejecución salen de `App.executableInfo(row)` (`src/core/Executable.cpp`) y solo se calculan con un
único elemento local:

| Archivo | Entradas |
|---|---|
| Binario ELF con permiso de ejecución, o con extensión `.x86_64` / `.AppImage` | «Ejecutar» |
| Script con shebang (`#!`) | «Ejecutar» y «Ejecutar en terminal» |
| Cualquiera de los anteriores sin permiso de ejecución | «Marcar como ejecutable» (añade `u+x`) |

«Ejecutar» lanza el programa desvinculado y con la carpeta del archivo como directorio de trabajo. «Ejecutar en
terminal» usa el emulador configurado y deja la ventana abierta al terminar. Las bibliotecas (`.so`) se ignoran.

«Abrir con» solo se calcula con un único elemento local seleccionado (archivo o carpeta).
El submenú muestra como máximo cinco aplicaciones recomendadas para el tipo
(la predeterminada primera) y la entrada «Otra aplicación…», que abre
`OpenWithDialog`. El resto de aplicaciones del sistema ya no se vuelca en el
menú: solo se consulta al abrir el diálogo.
«Comprimir» lista únicamente los formatos cuya herramienta está instalada.
«Extraer aquí» aparece con un único archivo comprimido; «Añadir a Lugares»,
«Abrir en pestaña nueva» y «Abrir como ventana» con una única carpeta. El menú del fondo ofrece «Añadir esta carpeta a
Lugares» y «Propiedades» de la carpeta actual.

## Menú contextual de una pestaña

La barra de pestañas (`qml/panels/TabBar.qml`) emite `tabContextRequested` con
el índice y la posición. `Main.qml` la convierte a coordenadas de ventana y
abre `tabMenu`:

1. Nueva pestaña, Duplicar pestaña
2. Cerrar pestaña, Cerrar las demás, Cerrar las de la derecha
3. Reabrir pestaña cerrada, Copiar ruta de la pestaña

«Cerrar las demás» solo se habilita con más de una pestaña y «Cerrar las de la
derecha» solo si hay pestañas a la derecha. El clic central sobre una pestaña
la cierra sin abrir el menú.

## Cómo se calcula el tamaño

```
width  = min(menuWidth, maxWidth)
height = min(fullHeight, maxHeight)
```

Cuando `scrollable` es `true`, el `Flickable` activa `clip` e `interactive`, de
modo que la rueda y el arrastre táctil desplazan las filas. Si el menú cabe, el
`Flickable` no recorta ni captura la rueda. El contenido vuelve arriba cada vez
que el menú se abre o cambia `items`.

## Cómo se posiciona (en `Main.qml`)

Cada instancia recibe `boundsWidth: root.width` y `boundsHeight: root.height`, y
calcula `x`/`y` con el mismo patrón, que se evalúa después de conocer
`width`/`height`:

```
x = max(edgeMargin, min(root.width  - width  - edgeMargin, xPreferida))
y = max(edgeMargin, min(root.height - height - edgeMargin, yPreferida))
```

| Menú | Posición preferida |
|---|---|
| `mainMenu` | Esquina superior derecha, bajo la cabecera. |
| `sortMenu` | A la izquierda del botón del menú principal, bajo la cabecera. |
| `contextMenu` | Donde se hizo clic o donde está el elemento con foco. |
| `tabMenu` | Donde se hizo clic derecho sobre una pestaña. |
| `dropMenu` | Donde se soltó el arrastre. |

Como el tamaño no depende de la posición, no hay bucles de enlace.

## Bloqueo de entrada hacia el fondo

Mientras hay un menú abierto, nada de lo que hay detrás debe reaccionar al
puntero. Hay dos capas que lo garantizan, y las dos necesitan `hoverEnabled`
porque un `MouseArea` sin él deja pasar el hover aunque absorba los clics:

| Capa | Dónde | Qué bloquea |
|---|---|---|
| Capa transparente | `MouseArea` con `z: 150` en `Main.qml` | Hover, clics (izquierdo, derecho y central) y rueda en toda la ventana; un clic cierra el menú. |
| Fondo del menú | `MouseArea` dentro de `PopupMenu.qml` | Hover, clics y rueda en los huecos entre filas, separadores y bordes del menú. |

El `Flickable` del menú queda por encima del fondo, así que la rueda sigue
desplazando el menú cuando `scrollable` es `true`.

## Coste

Sin animaciones, temporizadores ni consultas al sistema. Los enlaces se
reevalúan solo cuando cambia el tamaño de la ventana o el contenido del menú.
`ScrollIndicator` es un único `Rectangle` y no existe mientras el menú cabe
entero (`visible: false`).

## Añadir un menú nuevo

1. Declarar una instancia de `PopupMenu` en `Main.qml` con `z: 151`.
2. Pasar `boundsWidth` y `boundsHeight`.
3. Calcular `x` e `y` con el patrón anterior.
4. Para agrupar entradas, añadir `submenu: [...]` a una entrada.
5. Activarlo con `visible: root.openMenu === "nombre"` y cerrarlo con
   `onClosed: root.openMenu = ""`.
