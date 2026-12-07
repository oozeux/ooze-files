# Vista previa, «Abrir con» y miniaturas

## Abrir con

`src/core/OpenWith.{h,cpp}` usa GIO para listar las aplicaciones registradas
para un tipo MIME y lanzarlas con un archivo:

| Función | Qué hace |
|---|---|
| `appsForMime(mime)` | Lista `{id, name, isDefault}` sin duplicados y filtrando las que no deben mostrarse (`NoDisplay`), salvo las `NoDisplay` que declaran el tipo MIME exacto (`isListable`), como `wine.desktop` para `.exe`. Recorre el tipo, sus tipos padre (`QMimeType::allAncestors`, más `text/plain` para cualquier `text/*`) y las aplicaciones de reserva de GIO. La predeterminada va la primera. |
| `otherApps(mime)` | Resto de aplicaciones visibles del sistema que no están en `appsForMime`, ordenadas por nombre. |
| `catalog(mime)` | Unión de las dos anteriores con los datos que necesita el selector: `id`, `desktopId`, `name`, `genericName`, `comment`, `icon`, `groups`, `search`, `isDefault` y `recommended`. Las recomendadas van primero y la predeterminada abre la lista. |
| `launch(appId, mime, urls, &error)` | Busca la aplicación por id entre todas las instaladas y la lanza con `g_app_info_launch_uris`. Devuelve `false` con un mensaje si ya no existe. |
| `setDefaultForMime(mime, appId, &error)` | Fija la aplicación predeterminada de un único tipo MIME (`g_app_info_set_as_default_for_type`), a diferencia de `setDefault`, que cubre todos los tipos de una categoría de Ajustes. |

Campos de `catalog`:

- `icon`: nombre de icono del tema, o una ruta absoluta codificada con
  `FileIcons::absoluteSpec` cuando el `.desktop` declara un archivo. Se pasa tal
  cual a `FileIcon`.
- `groups`: categorías del selector derivadas de `Categories=` del `.desktop`
  (`internet`, `office`, `media`, `graphics`, `development`, `games`,
  `utilities`). Una aplicación puede pertenecer a varias.
- `search`: texto en minúsculas con nombre, nombre genérico, palabras clave,
  ejecutable e id, sobre el que filtra la búsqueda.

Esto exige `gio-unix-2.0` (`gdesktopappinfo.h`), añadido a `pkg_check_modules`.

El controlador lo expone como `App.openWithApps(row)`,
`App.openWithOtherApps(row)`, `App.openWithCatalog(row)`,
`App.openRowWith(row, appId)` y `App.openRowWithApp(row, appId, remember)`. Las
carpetas usan el tipo `inode/directory`. `openWithCatalog` devuelve
`{row, name, mime, mimeName, apps}` y añade a cada aplicación `recentRank`
(posición en `behavior.recentApps`, `-1` si no figura). `openRowWithApp` lanza la
aplicación, la anota como reciente y, con `remember`, la fija como predeterminada
del tipo MIME de la fila.

### Menú contextual

El menú consulta la lista solo cuando se abre sobre un único elemento local
(nunca selecciones múltiples). Muestra hasta cinco aplicaciones recomendadas, con
la predeterminada marcada, y «Otra aplicación…», que abre el selector.

### Selector de aplicaciones

`qml/components/OpenWithDialog.qml` se abre desde «Otra aplicación…» o con la
acción `selection.openWith` de la paleta de comandos. Un editor que no declara el
tipo del archivo (VSCodium, por ejemplo) siempre se puede elegir desde él.

- Búsqueda al abrir, sobre nombre, nombre genérico, palabras clave, ejecutable e
  id. Gana el coincidente al inicio del nombre; a igual puntuación van primero las
  recomendadas.
- Chips de categoría: solo aparecen las que tienen alguna aplicación.
- Sin búsqueda, la lista se divide en «Recomendadas para este archivo»,
  «Usadas recientemente» y «Todas las aplicaciones». Con búsqueda es una lista
  plana ordenada por relevancia.
- Panel de detalle con icono, descripción, id y categorías de la aplicación
  seleccionada (se oculta por debajo de 640 px de ancho).
- «Usar siempre para «tipo»» guarda la elección como predeterminada de ese tipo.

| Tecla | Efecto |
|---|---|
| `↑` `↓` / `AvPág` `RePág` | mover la selección (se saltan los encabezados) |
| `Tab` / `Mayús+Tab` | cambiar de categoría |
| `Intro` | abrir con la aplicación seleccionada |
| `Ctrl+Intro` | abrir y fijarla como predeterminada del tipo |
| `Esc` | cerrar |

`OpenWith.cpp` incluye `<gio/gio.h>` antes que cualquier cabecera de Qt: el
macro `signals` de Qt choca con un campo de GIO.

## Vista previa y propiedades

`Espacio` abre una vista previa sobre la fila actual (también desde el menú
contextual o la paleta de comandos, acción `selection.preview`).

`src/core/FilePreview.{h,cpp}` devuelve un `QVariantMap` con el tipo de
contenido (`kind`) y las propiedades:

| `kind` | Cuándo | Contenido |
|---|---|---|
| `image` | `QImageReader` puede leer el archivo y no supera 120 Mpx | se muestra con `Image` (asíncrono, `sourceSize` máx. 2048) |
| `video` | el tipo MIME empieza por `video/` | póster generado con `ffmpeg`/`ffprobe` y botón de reproducción |
| `pdf` | el tipo MIME es `application/pdf` | primera página renderizada con `pdftoppm` (poppler-utils) |
| `markdown` | el tipo MIME es `text/markdown` o la extensión es `.md`/`.markdown` | texto con `Text.MarkdownText` |
| `text` | el tipo MIME hereda de `text/plain`, no está vacío y no contiene bytes nulos | primeros 64 KiB y 400 líneas |
| `directory` | carpetas | número de elementos (tope 5000, se muestra «5000+») |
| `none` | todo lo demás, archivos remotos y errores | icono grande y propiedades |

Propiedades: tipo, tamaño, dimensiones (solo cabecera de la imagen), fechas,
permisos `rwxr-xr--`, propietario y grupo, destino del enlace y ubicación. Los
elementos remotos no se inspeccionan.

La lectura de texto e imagen es local y acotada, así que se hace en el hilo de
la interfaz sin bloquearla. Los pósteres de vídeo y las páginas PDF se generan
en hilos de trabajo (`ThumbnailProvider` y `PdfPreviewProvider`) y se guardan en
la caché de miniaturas XDG.

`qml/components/PreviewOverlay.qml`:

- `←`/`↑` y `→`/`↓` cambian de elemento y la selección de la vista los sigue;
- `Espacio` o `Esc` cierran, `Intro` abre el elemento;
- el panel de propiedades se oculta si la tarjeta mide menos de 620 px, para que
  funcione en ventanas pequeñas de un compositor con mosaico;
- mientras está abierta se desactivan los atajos de edición (`F2`, `Supr`,
  `Ctrl+A`…).

Si falta `ffmpeg`/`ffprobe`, la vista de vídeo lo explica en lugar de quedarse en
blanco. Lo mismo ocurre con `pdftoppm` y los PDF. La pestaña «Comportamiento» de
Configuración lista las dependencias opcionales y si están instaladas.

## Panel de información y propiedades

### Panel de información (F11)

`F11` (o el menú principal) muestra `InfoPanel.qml` a la derecha. Se actualiza con
un retardo de 120 ms para no leer archivos mientras se arrastra una selección, y
se oculta si la ventana es demasiado estrecha para dejar sitio a la vista.

Con un elemento (o la carpeta actual si no hay selección) agrupa los datos en
tarjetas:

- vista previa en una tarjeta de 180 px (imagen, póster de vídeo, primera página
  de PDF, Markdown, primeras líneas de texto o icono);
- nombre y chips con tipo, tamaño y dimensiones (o número de elementos en una
  carpeta);
- tarjeta «Fechas» (modificado y creado) y «Ubicación» (carpeta contenedora, con
  botón para copiarla y destino del enlace simbólico si lo hay);
- «Permisos y propietario» plegado: un clic lo despliega;
- acciones al pie: «Abrir», «Copiar ruta» y un botón que abre las propiedades. No
  aparecen en ubicaciones virtuales (papelera, recientes, dentro de un archivo).

Con varios elementos muestra una pila con el número seleccionado, chips de archivos,
carpetas y tamaño total, una tarjeta «Contenido» con el desglose por tipo y otra
con las fechas más reciente y más antigua, y las acciones «Copiar», «Comprimir» y
«Eliminar» (papelera). Los datos salen de `App.selectionSummary()`, que usa
`SelectionSummary`. Las carpetas no suman su contenido, solo los archivos
seleccionados; si algún tamaño aún no se conoce, el total lleva el prefijo «≥».
El desglose agrupa por tipo MIME en imágenes, documentos, audio, vídeo, comprimidos
y otros.

### Propiedades (Alt+Intro)

`Alt+Intro` o «Propiedades» (menú contextual, menú del fondo o botón del panel)
abren `PropertiesDialog.qml`, con tres pestañas:

| Pestaña | Contenido |
|---|---|
| General | Tamaño, fechas (incluido el último acceso) y ubicación. |
| Permisos | Interruptores de lectura, escritura y ejecución para propietario, grupo y otros; «Permitir ejecutar como programa» (archivos); modo simbólico y octal; usuario y grupo. |
| Detalles | Tipo MIME, descripción, dimensiones, destino del enlace, ruta completa y metadatos de texto de la imagen. |

Detalles de comportamiento:

- el tamaño de una carpeta lo calcula `FolderSizeService` en un hilo propio al
  abrir el diálogo. Muestra el total parcial (con «≥») y el número de archivos
  mientras avanza, y se puede cancelar. Cerrar el diálogo cancela el cálculo.
  Recorre subcarpetas sin seguir enlaces simbólicos y cuenta una sola vez los
  archivos con enlaces duros. «En disco» usa los bloques asignados (`st_blocks`);
- cada interruptor de permisos se aplica al momento con `App.setFileMode()`, que
  conserva los bits especiales (setuid, setgid y *sticky*). Si falla, el
  interruptor no cambia y el motivo sale en la barra de estado. Solo el
  propietario (o root) puede cambiarlos; para los demás la pestaña es de solo
  lectura;
- «Permitir ejecutar como programa» activa el bit de ejecución del propietario y,
  al desactivarlo, quita el de los tres grupos;
- la pestaña «Permisos» no aparece en elementos que no son archivos locales
  (por ejemplo, dentro de un archivo comprimido);
- los metadatos son los campos de texto que expone `QImageReader` (por ejemplo,
  los de un PNG). No se interpreta EXIF.

El panel y el diálogo comparten `InfoCard`, `InfoRow` y `Chip`. `DetailsList.qml`
solo lo usa ya la vista previa rápida (`Espacio`).

## Miniaturas

En la cuadrícula, las imágenes se dibujan con una `Image` sobre el icono:

- solo si `ui.thumbnails` está activo, el tipo MIME empieza por `image/` y el
  archivo pesa entre 1 byte y 30 MiB;
- `asynchronous: true` y `sourceSize` al doble del tamaño del icono, de modo que
  Qt decodifica ya reducido y el pixmap en memoria es pequeño;
- el delegado solo existe para las filas visibles (más el búfer de la vista), así
  que no se decodifica nada fuera de pantalla;
- si la carga falla o aún no ha terminado, se ve el icono normal;
- la lista no usa miniaturas: con 16-32 px no aportan y costarían más.

Los vídeos usan `image://thumbnails/<url>`:

- `ffprobe` obtiene la duración y `ffmpeg` extrae un fotograma al ~10 % (con
  reserva al segundo 1 y luego al 0), que evita los fundidos a negro iniciales;
- el trabajo se ejecuta en un `QThreadPool` propio con cancelación segura: la
  respuesta de QML y el `QRunnable` no comparten el mismo objeto, así que el
  pool nunca borra la respuesta mientras el lector de pixmaps la usa;
- los pósteres de PDF usan `pdftoppm` y un proveedor `image://previews`.

### Caché XDG compartida

`src/core/ThumbnailCache.{h,cpp}` implementa el estándar freedesktop:

- `~/.cache/thumbnails/{normal,large,x-large,xx-large}/<md5(uri)>.png`;
- solo se reutiliza una miniatura si `Thumb::MTime` coincide con la fecha del
  archivo de origen;
- se escribe con `QSaveFile` y se etiqueta con `Thumb::URI`, `Thumb::MTime` y
  `Software`, de modo que Dolphin, Nautilus y otros gestores comparten la caché.

La generación es perezosa: solo se pide para delegados visibles o para la vista
previa abierta. No hay sondeos ni regeneración periódica.

## Portada en carpetas

En la cuadrícula, una carpeta local muestra sobre su icono la portada del primer
elemento que se pueda previsualizar, por prioridad: imagen, vídeo, PDF y
AppImage (por orden alfabético, hasta 400 entradas y 3 intentos por tipo).
`FolderCoverProvider` (`image://foldercover/<url>`) la genera en 2 hilos; reutiliza
la caché de miniaturas de vídeo y PDF y se activa con la opción de miniaturas. El
vídeo necesita `ffmpeg` y el PDF `pdftoppm`; sin ellos esos tipos se omiten.
