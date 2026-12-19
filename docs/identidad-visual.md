# Identidad visual de la cuadrícula, scroll y menú contextual

Documenta `qml/components/SmoothScroll.qml`, `qml/components/ScrollIndicator.qml`,
`qml/views/FileGridView.qml` (celda de carpeta), `qml/components/MenuPanel.qml`
(cabecera) y los tokens nuevos de `qml/theme/Theme.qml`.

Objetivo: que Ooze Files se distinga de otros gestores sin depender de miniaturas
dentro de las carpetas. Se conserva el icono de carpeta tradicional y se le da
personalidad con color de acento, estados y metadatos.

## Compatibilidad con OozeShell y Matugen

Ningún color nuevo está escrito a mano. Todo sale de `Theme.accent`, que ya viene
de la paleta activa (`system:ooze`, qt6ct, KDE o un tema propio). Cuando Matugen
regenera los colores del fondo de pantalla, el acento, el brillo de selección y los
colores de las carpetas cambian con él, sin tocar C++ ni el formato de temas.

## Tokens nuevos en `Theme.qml`

| Token | Para qué sirve |
|---|---|
| `accentSoft` | Relleno suave de selección y de la fila resaltada de un menú |
| `accentGlow` | Halo exterior de la selección |
| `accentHairline` | Borde fino de los menús |
| `trackColor` | Carril de la barra de scroll al pasar el puntero |
| `scrollStep`, `scrollDuration`, `scrollFadeDelay` | Paso de la rueda, duración de la animación y retardo para ocultar la barra |
| `gridFolderSize` | Tamaño del icono de carpeta: 1,25 × `gridIconSize` |
| `gridCellWidth`, `gridCellHeight`, `gridTextTop` | Medidas de la celda, ahora calculadas desde `gridFolderSize` |
| `gridCaptionHeight` | Alto de la línea de nombre; la línea inferior (elementos o acciones) cuelga de ella |
| `folderAccent(nombre)` | Color de acento de una carpeta |

## Scroll suave (`SmoothScroll.qml`)

Un `WheelHandler` sobre la vista anima `contentY` en lugar de saltar:

- Rueda con pasos (`angleDelta`): cada muesca suma `step` píxeles y la animación
  (`OutCubic`, `scrollDuration`) apunta al destino acumulado, así que girar rápido
  encadena el movimiento en lugar de reiniciarlo.
- Touchpad (`pixelDelta`): se aplica directo, sin animar; el propio touchpad ya
  trae inercia.
- Siempre se limita a los bordes del contenido.
- Si la vista empieza a moverse por otra causa (arrastre, barra, marquesina), la
  animación se detiene para no pelearse con ella.
- Con Ctrl, Shift o Alt pulsados no actúa y el evento sigue su camino normal.

Se instancia con `anchors.fill` sobre la vista; no captura clics, solo la rueda.
`step` se ajusta por vista: 55 % del alto de celda en la cuadrícula, 2,5 filas en
la lista.

## Barra de scroll (`ScrollIndicator.qml`)

- `autoHide`: la barra aparece al moverse el contenido o al acercar el puntero y se
  oculta tras `scrollFadeDelay`. Está activo en la cuadrícula y la lista; en menús y
  diálogos queda `false`, así que sigue siempre visible.
- Al pasar el puntero aparece un carril y el pulgar se ensancha y toma el color de
  acento.
- Pulgar mínimo de 36 px, para que sea fácil de agarrar en carpetas enormes.

## Celda de carpeta (`FileGridView.qml`)

```
card (borde de acento si está seleccionada)
├── halo           borde exterior translúcido, solo seleccionada
├── icono          carpeta a gridFolderSize; archivo a gridIconSize, centrado
├── Row nombre     punto de color (solo carpetas) + nombre
├── Text elementos «N elementos», al pasar el puntero o seleccionar
└── Row acciones   →  ↗  ⋯  (solo carpeta seleccionada y única)
```

- **Color por carpeta**: `Theme.folderAccent(nombre)` toma el tono del acento activo
  y le suma un desplazamiento pequeño (como máximo ±72° alrededor del acento) de una
  paleta de 8 pasos, con saturación contenida. Así las carpetas se distinguen sin
  salirse de la paleta. El color no pinta fondos: se aplica como un tinte del propio
  icono (`Theme.folderTintStrength`, 34 %) y en el punto junto al nombre. Los nombres de uso común
  (Documents, Downloads, Pictures, Music, Videos, Desktop, Projects…, también en
  español) tienen paso fijo; el resto usa un hash estable del nombre, así que una
  carpeta mantiene siempre su color.
- **Conteo de elementos**: se pide a `App.previewRow(fila)` solo cuando la carpeta
  se señala o selecciona, tras 140 ms, y se guarda en la celda hasta que cambia su
  URL. Nunca se cuenta toda la carpeta de golpe.
- **Acciones rápidas**: Abrir, Abrir en pestaña nueva y Más acciones (abre el menú
  contextual sobre la celda). Reutilizan las señales `activated`,
  `newTabRequested` y `contextRequested`, así que no hay lógica nueva.
- **Selección**: borde de acento de 2 px, relleno `accentSoft` y halo `accentGlow`.
  La lista usa `accentSoft` y una barra de acento a la izquierda.

Vigilar: los glifos `→ ↗ ⋯` dependen de que la fuente de la interfaz los tenga; son
caracteres muy comunes, pero si faltaran se pueden cambiar por iconos del tema.

## Menú contextual (`MenuPanel.qml`)

- Cada acción con icono lo muestra a la izquierda, teñido con el color de acento. La
  tabla `actionIcons` asocia el `id` de la acción con un nombre de icono estándar;
  las acciones sin entrada no llevan icono, pero su texto queda alineado con el resto.
  Los alias de `IconProvider` cubren los temas que no traen todos los nombres.

- Propiedad `header` (`{ icon, title, subtitle }`, o `null` sin cabecera). `Main.qml`
  la rellena en `contextHeader`: una carpeta muestra nombre y número de elementos; un
  archivo, tipo y tamaño; una selección múltiple, cuántos elementos hay. Los
  submenús no llevan cabecera.
- `fullHeight` suma la cabecera, de modo que los límites de ventana, el encogido y el
  scroll del menú siguen funcionando igual.
- Fila resaltada con `accentSoft` y una barra de acento a la izquierda; borde del
  panel con `accentHairline`; fundido de 120 ms al abrirse.

## Tinte de iconos (`IconProvider`)

`image://icons/<nombre>` acepta dos parámetros más: `tint=RRGGBB` (o `AARRGGBB`) y
`ts=0..100`, la fuerza del tinte. `IconProvider::withTint` pinta el color encima del
icono con modo `SourceAtop`, de modo que la transparencia y los detalles se
conservan y solo cambia el tono. Se hace por CPU sobre el pixmap, así que funciona
también en el modo ligero (render por software), a diferencia de un efecto de
shader. `FileIcon` lo expone con `tint` y `tintStrength`; el tinte forma parte de la
clave de caché.

Usos: carpetas de la cuadrícula (tinte suave), iconos de acción del menú contextual
(casi plano, color de acento) e iconos de la barra lateral.

## Estilo de tarjetas (`ui.gridStyle`)

Con `cards` (por defecto) cada elemento de la cuadrícula es una tarjeta en lugar de
un icono con el nombre centrado debajo. Es lo que más separa la vista de otros
gestores. Con `classic` se vuelve a la disposición anterior.

```
tarjeta (fondo surfaceAlt, borde fino)
├── vista previa    caja redondeada de fondo neutro; el icono de carpeta lleva un
│                   tinte suave de su color y los archivos, la miniatura ajustada
├── nombre          a la izquierda, con punto de color en carpetas
├── datos           elementos (carpetas) o tamaño (archivos)
└── acciones        →  ↗  ⋯  flotando sobre la vista previa, solo carpeta seleccionada
```

Las medidas salen de `Theme.cards`, `cardPreviewHeight`, `gridCellWidth`,
`gridTextTop` y `gridCellHeight`, que cambian según el estilo. En tarjetas el
conteo de elementos se pide a todas las carpetas visibles (con el mismo retardo de
140 ms) porque la línea de datos siempre se muestra.

## Estilo cristal (`ui.glass`, `ui.glassOpacity`)

Ajustes → Apariencia → Cristal. El efecto tiene tres piezas:

- **Ventana con canal alfa**: `main.cpp` llama a `QQuickWindow::setDefaultAlphaBuffer(true)`
  antes de crear la aplicación. Siempre está activo; con el cristal apagado todos los
  colores son opacos y no se nota diferencia.
- **Colores con transparencia**: `Theme.bg`, `Theme.surface` y `Theme.surfaceAlt`
  aplican `glassAlpha` a la paleta activa. Menús y diálogos usan `Theme.popup`, con
  `popupAlpha`, más opaco que el fondo para que el texto se lea bien.
- **Opacidad**: `glassOpacity` (30–100 %) fija `glassAlpha`; `popupAlpha` es ese
  valor más 0,12, con tope en 1 (detalles en [configuration.md](configuration.md)).
  En Ajustes se cambia con un deslizador o un campo de porcentaje.

El desenfoque de lo que hay detrás no lo hace Ooze Files: lo aplica el compositor.
En Hyprland hace falta `decoration:blur` activo y, si se quiere solo para esta
aplicación, una regla de ventana para la clase `ooze-files`. Las muestras de color de
Ajustes usan `Palette.*` para enseñar siempre el color real, sin transparencia.

## Barra lateral (`Sidebar.qml`)

- El lugar o dispositivo actual es una píldora con el degradado de `AccentFill`; el
  texto conserva `Theme.fg`, que se lee con cualquier paleta porque el relleno es
  translúcido. El detalle de las piezas está en [diseno-ui.md](diseno-ui.md).
- Los demás iconos llevan un tinte suave de acento (50 %); al pasar el puntero, el
  fondo es `controlFill`.
- `Theme.textOnAccent` sigue disponible para texto sobre relleno de acento sólido
  (selección de texto, por ejemplo).

## Pendiente

- Personalizar el color de una carpeta de forma manual y recordarlo.
- Panel de información con vista previa de carpeta (ya existe `InfoPanel`; faltaría
  alinear su diseño con la celda nueva).
- Barra superior rediseñada: hecho, ver [diseno-ui.md](diseno-ui.md).
