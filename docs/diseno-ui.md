# Diseño de la interfaz: píldoras, tarjetas y pie con vista previa

Documenta `qml/components/AccentFill.qml`, `qml/components/SegmentedToggle.qml`,
`qml/components/IconButton.qml`, `qml/components/SearchField.qml`,
`qml/panels/HeaderBar.qml`, `qml/panels/Sidebar.qml`, `qml/panels/StatusBar.qml`,
`qml/panels/TabBar.qml`, `qml/views/FileGridView.qml`, `qml/views/FileListView.qml`
y los tokens añadidos a `qml/theme/Theme.qml`.

Objetivo: alejar Ooze Files del aspecto de Dolphin y otros gestores de KDE:
barra superior plana con línea inferior, lista lateral con barra de acento y
botones cuadrados. La estructura (cabecera, barra lateral, vista, pie) no cambia;
cambia la forma de cada pieza.

## Qué se cambió y por qué

| Antes (aspecto Breeze) | Ahora |
|---|---|
| Barra superior con fondo propio y línea inferior | Sin fondo propio; línea fina inferior que no llega a los bordes |
| Botones cuadrados con esquinas pequeñas | Botones circulares con relleno suave |
| Migas de pan como texto plano | La carpeta actual es una píldora con relleno de acento |
| Un botón que alterna cuadrícula y lista | Selector segmentado con las dos opciones visibles |
| Elemento activo con barra de acento a la izquierda | Píldora con degradado de acento |
| Líneas de borde en todos los paneles | Líneas finas translúcidas (`hairline`) |
| Pie con una línea de texto | Vista previa del elemento seleccionado, contador, espacio con barra y botón de información |

Todos los colores salen de `Theme.accent` y `Theme.fg`; no hay ninguno escrito a
mano, así que Matugen, los temas propios y el modo claro siguen funcionando.

## Tokens nuevos en `Theme.qml`

| Token | Para qué sirve |
|---|---|
| `radiusCard` | Radio de tarjetas y filas de lista: el mayor entre 14 y `radius` + 4 |
| `controlSize` | Alto de botones circulares, buscador y migas (30, 36 o 40 según densidad) |
| `sidebarRowHeight`, `sidebarIconSize` | Fila y tamaño de icono de la barra lateral |
| `hairline` | Línea divisoria translúcida, sustituye a `border` en el marco de la ventana |
| `controlFill`, `controlFillHover` | Relleno de botones circulares, buscador y cápsulas |
| `cardFill`, `cardFillHover` | Relleno translúcido de las tarjetas |
| `sidebarFill` | Velo oscuro (o claro) de la barra lateral |
| `accentFillTop`, `accentFillBottom` | Extremos del degradado de elemento activo |
| `accentRing` | Borde fino del elemento activo |

Valores que cambian: `headerHeight` (58 en densidad normal), `statusHeight`
(46; 40 en compacta) y `sidebarWidth` (228).

## Componentes nuevos

### `AccentFill`

Rectángulo con el degradado `accentFillTop` → `accentFillBottom` y borde
`accentRing`. Es la única definición del aspecto «activo»: la usan la barra
lateral, la miga actual, las pestañas y el selector de vista. Quien la use fija
`radius` (normalmente `height / 2`).

### `SegmentedToggle`

| Propiedad / señal | Función |
|---|---|
| `options` | Lista de `{ icon, value, label }` |
| `current` | `value` del segmento activo |
| `chosen(value)` | Se emite al pulsar un segmento |

Cápsula con `controlFill`; el segmento activo lleva `AccentFill` y su icono teñido
de acento. No guarda estado: el padre decide qué segmento está activo.

### `IconButton` (ampliado)

| Propiedad | Efecto |
|---|---|
| `circle` | Fondo circular y tamaño `Theme.controlSize` |
| `filled` | Relleno permanente (`controlFill`); sin él solo hay relleno al pasar el puntero |
| `active` | Relleno `accentSoft`, borde `accentRing` y icono teñido de acento |

Sin `circle` ni `filled` se comporta como antes (cuadrado y sin relleno).

### `SearchField` (restilizado)

Píldora de `controlSize` de alto. Con foco muestra borde de acento y un halo
`accentGlow`; el icono de lupa se tiñe de acento.

## Cabecera (`HeaderBar.qml`)

```
HeaderBar
├── IconButton ×3        atrás, adelante, subir (circulares con relleno)
├── pathCapsule          migas o campo de ruta; se rellena al pasar el puntero o al editar
│   ├── crumbRow         «…» si hay migas ocultas y una píldora por miga visible; la última usa AccentFill
│   └── pathInput        edición de ruta (clic en el espacio libre)
├── SearchField          filtro de la carpeta
├── SegmentedToggle      cuadrícula / lista
├── IconButton           orden (circular, sin relleno)
└── IconButton           menú (circular, sin relleno)
```

Las migas que no caben se sustituyen por un «…» clicable (lleva a la carpeta anterior a la primera visible), edición de ruta, sincronización del
filtro y las señales `sortRequested`, `menuRequested` y `focusContentRequested`.

## Barra lateral (`Sidebar.qml`)

- `SectionLabel` y `SectionBreak` son componentes en línea: el rótulo en
  mayúsculas con espaciado y la línea que separa cada sección. Sustituyen al texto
  y al hueco que se repetían cuatro veces.
- Cada fila (lugar o dispositivo) tiene tres capas: fondo de pasar el puntero o de
  soltar, `AccentFill` si es la actual, e icono y texto. El icono activo se tiñe
  al 75 %, para no perder detalle.
- Se elimina la barra de acento de 3 px a la izquierda.
- Reordenar por arrastre, expulsar dispositivos y soltar archivos funcionan igual;
  solo cambian las medidas de la línea de inserción y del fantasma de arrastre.

## Cuadrícula (`FileGridView.qml`)

```
tarjeta
├── halo                 borde translúcido, solo seleccionada
├── card                 radiusCard; cardFill; borde hairline; degradado si está seleccionada
├── caja de vista previa radio radiusCard - 4
├── icono / miniatura
├── nombre + datos
├── quickActions         → ↗ (solo carpeta seleccionada y única)
└── moreButton           «…» arriba a la derecha, al pasar el puntero o seleccionar
```

- `moreButton` abre el menú contextual con `runAction("menu")`. Los tres puntos se
  dibujan con rectángulos, sin depender de que la fuente tenga el glifo.
- En estilo `cards` el menú sale de `moreButton` y se quita de `quickActions`; en
  estilo `classic` se conserva el glifo ⋯ en `quickActions`.

## Lista (`FileListView.qml`) y pestañas (`TabBar.qml`)

- La fila seleccionada usa el mismo degradado de acento y borde; se elimina la barra
  lateral. El radio es `radiusCard - 2`, limitado a la mitad del alto.
- Las pestañas son píldoras: la activa usa `AccentFill`, la inactiva solo muestra
  relleno al pasar el puntero. El botón «+» es un círculo.

## Pie (`StatusBar.qml`)

```
StatusBar
├── chip de selección    solo con un elemento seleccionado
│   ├── miniatura        imagen, o icono si no hay miniatura
│   └── nombre + «tamaño · tipo» (o «N elementos · Carpeta»)
├── «N seleccionados»    con varios elementos
├── resumen              «N elementos», sin selección
├── mensaje de estado    ocupa el espacio libre
├── progreso de operación y aviso de archivo comprimido
├── resumen              «N elementos», con selección
├── espacio libre        texto, barra de espacio usado
└── botón de información alterna el panel de información
```

- Los datos del chip salen de `App.previewRow` con la fila seleccionada, tras 120 ms
  de espera, igual que `InfoPanel`.
- La miniatura solo se carga si `App.thumbnails` está activo y el tipo es imagen; se
  decodifica a dos veces el tamaño mostrado.
- El alto del pie es fijo (`Theme.statusHeight`): no cambia al seleccionar, así la
  vista no se mueve.
- El id raíz es `bar`, no `status`, para no chocar con `Image.status`.

### Barra de espacio usado

`App.usedSpaceFraction` (0 a 1, o -1 si se desconoce) lo calcula
`TabController::usedSpaceFraction` con `QStorageInfo`, igual que `freeSpaceText`, y
se actualiza con `currentUrlChanged`. Es -1 en ubicaciones no locales; la barra se
oculta.

## Limitaciones conocidas

- Los iconos siguen viniendo del tema de iconos del sistema. El aspecto de las
  carpetas y de los iconos de la barra lateral depende de ese tema.
- Las miniaturas de la cuadrícula y del pie conservan las esquinas rectas: Qt Quick
  no recorta imágenes con esquinas redondeadas sin sombreadores, que no funcionan en
  el modo ligero (render por software).
- Con iconos «pequeños», el botón «…» y las acciones rápidas tapan parte del icono
  de la carpeta seleccionada.
- El desenfoque de fondo sigue siendo del compositor (ver `identidad-visual.md`).

## Cómo se verificó

Los paneles se renderizaron fuera de pantalla con datos simulados, en tema oscuro con
cristal, tema claro sin cristal y densidad compacta con iconos pequeños, y se pasó
`qmllint` por todos los QML modificados. La aplicación completa no se compiló, porque
requiere Qt 6.5 o superior; conviene compilarla y revisar a mano el arrastre, el menú
contextual y el tema real antes de publicar.
