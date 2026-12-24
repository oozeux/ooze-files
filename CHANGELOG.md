# Novedades por versión

## 0.1.56

- «Extraer aquí» pide contraseña en ZIP y 7z cifrados.
- Compresión en varios archivos (`.zip` y `.7z`).
- Al renombrar o guardar una captura con un nombre existente se puede reemplazar o conservar ambos.
- La tarjeta flotante muestra el progreso al eliminar.
- El control de opacidad del modo Cristal ya no escala su botón al pasar el puntero.
- Los scripts se movieron a `Scripts/`; hay que volver a ejecutar `./Scripts/install-desktop.sh` si se usaba.

## 0.1.55

### Papelera y menús

- Botón «Vaciar papelera» en la vista de Papelera y menú contextual en la barra lateral (Abrir, Abrir en pestaña nueva,
  Abrir como ventana, Restaurar todo, Vaciar la papelera). El menú contextual de la barra lateral funciona ahora en
  todos los lugares y dispositivos.
- «Abrir como ventana» (y «Abrir en pestaña nueva») en el menú de lugares, dispositivos y carpetas.
- Los rótulos de la fila rápida («Renombrar», «Eliminar») ya no se solapan en español.
- Las filas con selector del menú principal (Densidad, Ordenar por…) se apilan cuando no caben, en lugar de cortar el
  rótulo.
- El atajo `Ctrl+,` abre Configuración (la secuencia estaba mal escrita y nunca se activaba).
- Las migas de la ruta actual ya no capturan el clic: pulsar en cualquier punto de la barra edita la ruta. Los
  segmentos del selector de vista ocupan todo el control.

- Los elementos activos dentro de cápsulas (ruta actual, selector de vista, opciones segmentadas de los menús) conservan
  el redondeo completo y quedan concéntricos con su contenedor; antes el estilo los limitaba a 10 px.

- Ruta larga: se muestran tantas migas como caben (siempre la actual) y las anteriores se agrupan en un «…» clicable,
  sin dejar hueco a la izquierda. Antes se fijaba a cuatro migas y el resto desaparecía.

### Comprimir

- La ventana Comprimir tiene un interruptor y un campo (con confirmación) para proteger `.zip` y `.7z` con contraseña
  (AES-256). La contraseña viaja por la entrada estándar de `7z`, no por la línea de comandos.

### Progreso de operaciones

- Tarjeta flotante con porcentaje real al copiar, mover, comprimir y extraer: título, elemento actual, barra, bytes
  procesados y tiempo restante. Comprimir ahora también informa porcentaje. Ver [docs/progreso.md](docs/progreso.md).

### Documentación

- El README pasa de 329 a 80 líneas: contenido, instalación y enlaces. Características, atajos, uso, compilación y
  pruebas, estructura y hoja de ruta tienen documento propio en `docs/`, con un índice en `docs/README.md`.

### Modo Cristal

- La intensidad (Sutil/Media/Intensa) se sustituye por un deslizador y un campo de porcentaje (30–100 %):
  `ui.glassOpacity`. `ui.glassLevel` se convierte al leer. Ver [docs/configuration.md](docs/configuration.md).

## 0.1.54

### Ubicaciones de red (módulo opcional)

- Nuevo módulo para conectar a SMB, NFS, SFTP, WebDAV y FTP mediante GVfs (`gio`), sin dependencias nuevas. Se
  activa en Ajustes → Avanzado → Red y requiere reiniciar; desactivado no carga ni ejecuta nada.
- Sección «RED» en la barra lateral, diálogo «Conectar a servidor…» y menú contextual para conectar, desconectar y
  quitar. Ver [docs/red.md](docs/red.md).
- Nuevos `NetworkService`, `ConnectDialog` y la prueba `tst_network`.

### Ubicaciones de red: usuario, contraseña y búsqueda

- El usuario se guarda con cada ubicación de la barra lateral (`network.locations[].user`) y se rellena al volver a
  conectar o cuando el servidor pide credenciales.
- Nuevo interruptor «Recordar contraseña en el llavero del sistema»: la contraseña se guarda solo en el llavero
  (Secret Service) con `secret-tool`, por la entrada estándar, después de que el servidor la acepte y nunca en
  `config.json`. «Quitar de Red» la borra. Sin `secret-tool` el interruptor no aparece. Ver
  [docs/red.md](docs/red.md) y [docs/security.md](docs/security.md).
- Abrir una ubicación guardada usa la contraseña recordada sin volver a preguntar.
- Nuevo botón «Buscar en la red» en «Conectar a un servidor»: lista los equipos de la red local (GVfs `network://`,
  DNS-SD/Avahi) y rellena la dirección al elegir uno.
- «Conectar con otro usuario…» abre los campos vacíos; al fallar el acceso, el usuario guardado viene relleno.
- Nuevos `NetworkSecrets`, `Config::networkLocationUser` y pruebas en `tst_network` y `tst_config`.

### Vista dividida

- El divisor entre los dos paneles se puede arrastrar para cambiar su ancho (mínimo 240 px por panel); doble clic
  para volver al 50/50.

### Correcciones de interfaz

- Migas: la carpeta actual siempre queda visible; las migas que no caben se ocultan por la izquierda en vez de
  recortarse, y hay un margen mínimo con el filtro.
- Pestañas centradas verticalmente en su barra (antes quedaban pegadas arriba) e inactivas con fondo propio, para que no parezcan texto suelto sobre la barra lateral.
- La ventana de ajustes se centra sobre la ventana principal y se declara como hija (`transientParent`).

### Panel de información y propiedades

- Panel de información (`F11`) en tarjetas: vista previa, chips de tipo, tamaño y dimensiones, fechas, ubicación con
  botón para copiarla, permisos plegados y acciones al pie (abrir, copiar ruta, propiedades).
- Con varios elementos, el panel muestra el recuento, el tamaño total, el desglose por tipo, las fechas extremas y las
  acciones copiar, comprimir y eliminar.
- Propiedades con pestañas General, Permisos y Detalles. El tamaño de las carpetas se calcula en segundo plano, con
  progreso y cancelación, e incluye el uso real en disco.
- Los permisos se editan con interruptores y se aplican al momento. «Permitir ejecutar como programa» sustituye al
  cambio manual del modo.
- Nuevos componentes `InfoCard`, `InfoRow`, `Chip`, `PillButton`, `PillTabs` y `ToggleSwitch`; nuevos módulos
  `FilePermissions`, `FolderSize` y `SelectionSummary` con la prueba `tst_properties`. Ver
  [docs/preview.md](docs/preview.md).

### Menús y ajustes con el diseño nuevo

- `MenuPanel` en píldoras con borde fino, atajos en cápsula, color de peligro e iconos también en el menú principal; nuevas filas `quick`, `segmented` y `toggle`. Ver [docs/menus.md](docs/menus.md).
- Menú contextual con fila de acciones rápidas (cortar, copiar, pegar, renombrar, eliminar) y submenú «Más».
- Menú principal con controles segmentados (vista, iconos, densidad, orden, sentido, tema) e interruptores.
- Ajustes con tarjetas nuevas, paletas con muestras, buscador, iconos en la navegación y página «Avanzado» (modo ligero, terminal, dependencias, `config.json`).

### Ejecutar programas y scripts

- Nuevas entradas «Ejecutar», «Ejecutar en terminal» y «Marcar como ejecutable» en el menú contextual de binarios
  ELF (`.x86_64`, `.AppImage` o con permiso de ejecución) y scripts con shebang. Ver [docs/menus.md](docs/menus.md).
- Nuevo módulo `src/core/Executable` y prueba `tst_executable`; `TerminalLauncher::runProgram` ejecuta en el terminal
  configurado.

### Nuevo diseño de la interfaz

- Cabecera con botones circulares, migas en píldora (la carpeta actual resaltada), buscador en cápsula con halo de
  foco y selector de vista segmentado (cuadrícula y lista siempre visibles).
- Barra lateral con filas en píldora y degradado de acento para el lugar actual, rótulos de sección y separadores.
  Se elimina la barra de acento lateral.
- Tarjetas más redondeadas y translúcidas, con botón «…» al pasar el puntero o seleccionar. La selección usa
  degradado y anillo de acento; la lista y las pestañas siguen el mismo estilo.
- Pie con vista previa del elemento seleccionado (miniatura, nombre, tamaño y tipo), contador, espacio libre con
  barra de uso y botón para el panel de información.
- Nuevos componentes `AccentFill` y `SegmentedToggle`, nuevos tokens en `Theme.qml` y propiedad
  `usedSpaceFraction`. Ver [docs/diseno-ui.md](docs/diseno-ui.md).

### Gestor de archivos del sistema

- Nuevo servicio `org.freedesktop.FileManager1` (`ShowFolders`, `ShowItems`, `ShowItemProperties`) en el bus de
  sesión. Las aplicaciones que ofrecen «Mostrar en carpeta» o «Abrir ubicación» (navegadores, Electron, Telegram,
  Steam, el portal de Flatpak) ahora llegan a Ooze Files. Se abre una pestaña por carpeta, se reutiliza la que ya
  esté en esa carpeta y se selecciona el elemento. Ver [docs/filemanager1.md](docs/filemanager1.md).
- El nombre se pide sin permitir reemplazo: si otro gestor ya lo tiene, Ooze Files no lo desplaza.
- Activación por D-Bus: con Ooze Files cerrado, la llamada lo arranca (`--dbus-activated`, opción interna).
- `install-desktop.sh --set-default` instala también el servicio D-Bus en `~/.local/share/dbus-1/services`;
  `--uninstall` lo elimina.
- Nueva opción de CMake `OOZE_FILES_INSTALL_DBUS_SERVICE` (`OFF` por defecto; activa en el paquete de Nix).
- Nueva clase `FileManagerService` (`src/core`), `ApplicationController::openLocation` y prueba `tst_filemanagerservice`.

## 0.1.53 Prebuild Fix & Test

### Archivos comprimidos y barra lateral

- Se puede navegar dentro de `.zip`, `.rar`, `.7z`, `.tar` y `.tar.*` como si fueran carpetas (solo lectura),
  sin Ark. Nuevo backend `archive://` con libarchive (RAR y RAR5 incluidos). Ver
  [docs/archives.md](docs/archives.md).
- Abrir un archivo interno lo extrae a la caché y lo abre con la aplicación predeterminada.
- Nuevas acciones «Extraer aquí» (selección) y «Extraer todo aquí» dentro de un archivo.
- Nueva opción `behavior.openArchivesInside` (activa por defecto).
- Migas de pan con icono para el archivo y último elemento resaltado; la barra de estado indica «solo lectura».
- Barra lateral: elemento activo con barra de acento y fondo suave, cabeceras más legibles.
- Discos: insignia de desmontado (hueca con guion) y de montado (punto de acento).
- Contraseñas en ZIP: diálogo al abrir o extraer elementos cifrados; la clave solo vive en memoria.
- Portada en las carpetas de la cuadrícula (imagen, vídeo, PDF o AppImage). Ver [docs/preview.md](docs/preview.md).
- Nueva dependencia de compilación y ejecución: `libarchive` ≥ 3.4. Prueba nueva: `tst_archivevfs`.

- Los iconos de AppImage ya no requieren `unsquashfs`: si falta, se extraen con `7zz`/`7z`/`7za` (paquete `7zip`,
  habitual en Arch). La detección de dependencias opcionales los trata como equivalentes.
- «Reutilizar la ventana abierta» (`behavior.singleInstance`) pasa a estar desactivado por defecto.

- Copiar, cortar, pegar, mover y arrastrar muestran un porcentaje de avance en la barra de estado
  (barra fina más «NN%»), calculado por bytes. Las operaciones instantáneas no lo muestran.
  Nueva señal `FileOperations::operationPercent(int)` y propiedad `App.operationPercent`
  (`-1` cuando no hay porcentaje). Ver [docs/progreso.md](docs/progreso.md).
- `run.sh` ya no depende del `QML_IMPORT_PATH` de la sesión en NixOS; evita mezclar plugins de Qt 6.12 con un binario
  compilado contra Qt 6.11 («usa una biblioteca Qt incompatible»).
- `build.sh` guarda el entorno de Qt en `build/<modo>/runtime-env.sh` y `run.sh` lo reutiliza, por lo que el arranque
  no pasa por `nix-shell`.
- `build.sh` borra `build/<modo>` si la cache de CMake apunta a un Qt distinto del de la shell actual.

## 0.1.52

### Selector de aplicaciones de «Abrir con»

- «Abrir con» deja de volcar todas las aplicaciones del sistema en un submenú. El
  menú contextual muestra hasta cinco recomendadas y «Otra aplicación…».
- Nuevo diálogo `OpenWithDialog`: búsqueda inmediata por nombre, palabras clave y
  ejecutable; chips de categoría; secciones «Recomendadas», «Usadas
  recientemente» y «Todas las aplicaciones»; panel de detalle con icono y
  descripción; navegación completa con teclado.
- «Usar siempre para este tipo» fija la aplicación elegida como predeterminada de
  ese tipo MIME (`Ctrl+Intro` en el teclado).
- Nueva acción `selection.openWith` en la paleta de comandos.
- Nueva clave `behavior.recentApps` en `config.json` (máximo 8 entradas).
- El menú contextual ya no consulta la lista completa de aplicaciones al abrirse.
- Nueva dependencia de compilación: `gio-unix-2.0` (parte de glib).
- Pruebas nuevas en `tst_openwith` y `tst_config`.
- «Abrir con» detecta Wine: lista también las aplicaciones con `NoDisplay=true` que
  declaran explícitamente el tipo MIME del archivo (p. ej. `wine.desktop` y
  `protontricks-launch.desktop` para `.exe`), de modo que un `.exe` se puede abrir
  con Wine desde el menú contextual o el selector sin buscarlo a mano.
- Las aplicaciones `NoDisplay` solo aparecen como recomendadas del tipo exacto; no
  se añaden a «Todas las aplicaciones» ni a las de reserva.

## 0.1.51

### Pegar capturas de pantalla

- `Ctrl+V` (y «Pegar» en menús y paleta) con una imagen en el portapapeles, por
  ejemplo una captura, abre un diálogo para nombrarla y la guarda en la carpeta
  actual. Si el nombre no lleva extensión de imagen (`png`, `jpg`, `jpeg`, `webp`,
  `bmp`) se añade `.png`.
- El nombre propuesto es «Captura» con la fecha y la hora, y evita colisiones.
- Si el portapapeles trae archivos además de la imagen, se pegan los archivos como
  hasta ahora.
- La imagen guardada se puede deshacer (`Ctrl+Z`) como cualquier archivo creado.
- Pruebas nuevas en `tst_controller` y traducción al inglés.

## 0.1.50

Reúne el trabajo de 0.1.49, cuyas compilaciones no se publicaron (ver más abajo), y
corrige la instalación en Arch Linux.

### Instalación y empaquetado

- Nuevo `install.sh`: compila e instala en `~/.local` (o en `/usr/local` con
  `--system`) con un solo comando. Con `--deps` instala las dependencias en Arch,
  Debian y derivadas, Fedora y openSUSE; `--print-deps` las lista sin instalar.
- La instalación ya no depende de las pruebas: se compila con las pruebas
  desactivadas y solo se ejecutan con `--check` (y detienen la instalación solo
  con `--strict`).
- `packaging/arch/PKGBUILD`: paquete de pacman que compila el árbol del repositorio
  (`makepkg -si`); las pruebas se activan con `OOZE_CHECK=1`.
- `packaging/arch/PKGBUILD-git`: paquete `ooze-files-git` que clona y compila `main`
  desde GitHub (`makepkg -p PKGBUILD-git -si`).
- La dirección del proyecto (`https://github.com/oozeux/ooze-files`) sustituye al
  marcador en `CMakeLists.txt`, el paquete de Nix y los `PKGBUILD`.
- El flake de Nix añade `apps.default` (`nix run`), `packages.ooze-files` y
  `overlays.default`.
- `CMakeLists.txt` incluye `GNUInstallDirs` de forma explícita para que las rutas de
  instalación sean las estándar en cualquier distribución.
- `install.sh` escribe la ruta absoluta del binario en el lanzador cuando se instala
  fuera de `/usr`, y se puede desinstalar con `--uninstall`.
- `build.sh` apunta a `install.sh --deps` cuando faltan herramientas.

### Correcciones

- `Theme.onAccent` devolvía siempre negro: QML interpreta un nombre que empieza por
  `on` y una mayúscula como manejador de señal, y la propiedad nunca se evaluaba.
  Se renombró a `Theme.textOnAccent`; afectaba al texto de la barra lateral y de la
  ventana de ajustes sobre el acento.
- El interruptor «Modo ligero» (y el campo del terminal) no se actualizaba en la
  interfaz: el controlador no reenviaba `lightweightChanged` ni
  `terminalCommandChanged` desde la configuración, así que el valor se guardaba pero
  el interruptor seguía apagado y un segundo clic lo desactivaba otra vez.
- Prueba nueva que comprueba que los ajustes de la ventana de configuración avisan a
  la interfaz al cambiar.

### Temas

- 14 temas de colores en `themes/`: Nord, Dracula, Gruvbox, Gruvbox Material,
  Catppuccin, Solarized, Tokyo Night, Rosé Pine, Neon Punk, Pastel Dream, Retro
  Terminal, Scarlett, Void Minimal y Manga. Los ocho primeros traen modo oscuro y
  claro con las variantes oficiales de cada paleta.
- `install-themes.sh` copia, enlaza, lista o quita los temas, y `install.sh --themes`
  los instala junto con la aplicación.
- El texto sobre el acento (`Theme.textOnAccent`) se elige por contraste real, no por
  brillo, y los textos que seguían en blanco fijo sobre el acento lo usan también.

### Ventana de configuración

- Rediseñada con una jerarquía clara: título y subtítulo de página, secciones con
  su propio título y descripción, y las filas dentro de una tarjeta. Márgenes
  laterales y verticales más amplios y más espacio entre secciones.
- La pestaña activa de la barra izquierda es una píldora de acento, como en la barra
  lateral del gestor.
- Nuevo ajuste «Tamaño del texto» (`ui.fontSize`, 9–24 px) independiente de la
  densidad: la densidad solo cambia espacios y alturas. Antes el texto era 12, 13 o
  14 px según la densidad; ahora es 13 en las tres.
- Nueva categoría «Acerca de» con la versión, la licencia y el enlace al repositorio
  (`https://github.com/oozeux/ooze-files`).
- La versión sale del final del menú principal y pasa a «Acerca de». La versión y la
  dirección del proyecto se leen de `CMakeLists.txt`.

### Características nuevas

- Color de carpetas más sutil: sin fondos teñidos; el color va como un tinte suave
  del icono y un punto junto al nombre, con tonos cercanos al acento activo.
- Tinte de iconos en `IconProvider` (`tint` y `ts`), compatible con el modo ligero.
- Menú contextual con iconos de acción en color de acento.
- Barra lateral con el elemento actual en píldora de acento.

### Pruebas y documentación

- Prueba `bundledThemesLoadAndAreReadable`: carga cada tema incluido en los dos modos
  y comprueba nombre, colores base y contraste.
- Pruebas de `ui.fontSize` (valor por omisión, límites y persistencia), de que la
  densidad no cambia el tamaño del texto y de los datos de «Acerca de».
- `docs/settings-window.md` describe la estructura de las páginas, el tamaño del texto
  y «Acerca de»; `docs/configuration.md` documenta `ui.fontSize`.
- Nuevo `docs/instalacion.md` y sección de instalación en el README.
- `docs/identidad-visual.md`: secciones de tinte de iconos, menú y barra lateral.

## 0.1.49

Compilaciones no publicadas: las pruebas fallaron en Arch Linux y la versión se
descartó. Sus cambios llegan en 0.1.50.

### Características nuevas

- Carpetas más grandes en la cuadrícula (1,25 × el tamaño de icono) con un punto de
  color de acento por categoría o nombre, y el número de elementos al señalarlas.
- Selección destacada con borde y halo de acento, y acciones rápidas (abrir, abrir
  en pestaña nueva, más) en la carpeta seleccionada.
- Menú contextual con cabecera (icono, nombre y metadatos), resaltado de acento y
  fundido de entrada.
- Estilo de tarjetas para la cuadrícula (vista previa arriba, nombre y datos a la
  izquierda), con opción `ui.gridStyle` para volver al estilo clásico.
- Estilo cristal: fondo, menús y diálogos translúcidos (`ui.glass`), con tres
  intensidades (`ui.glassLevel`) y ajustes en Apariencia. El desenfoque lo aplica el
  compositor.
- La ventana se crea siempre con canal alfa; con el cristal apagado todo sigue
  opaco.
- Todos los colores salen de `Theme.accent`, así que siguen la paleta de OozeShell y
  Matugen.

### Pruebas y documentación

- Prueba de configuración para `glass`, `glassLevel` y `gridStyle`.
- Nuevo `docs/identidad-visual.md`; `docs/menus.md` y `docs/configuration.md`
  actualizados.

## 0.1.48

### Correcciones

- Desplazamiento con la rueda del ratón más fluido en la cuadrícula y la lista
  (`SmoothScroll`): cada giro anima el movimiento hacia un destino acumulado y se
  detiene si la vista empieza a moverse por otra causa. El touchpad se sigue
  moviendo directo.
- La barra de scroll se oculta sola cuando no se usa y muestra un carril y el color
  de acento al acercar el puntero; el pulgar tiene un tamaño mínimo de 36 px.

### Pruebas y documentación

- `docs/identidad-visual.md` describe el scroll (la sección crece en 0.1.49).

## 0.1.47

### Correcciones

- «Extraer aquí» conserva el nombre de la carpeta original cuando el archivo
  contiene una sola carpeta en la raíz, aunque el `.zip` o `.tar` se haya
  renombrado. Con varios elementos o un solo archivo se mantiene la carpeta
  con el nombre del comprimido.
- La extracción se hace en una carpeta temporal oculta y solo se mueve al
  destino final al terminar; si falla no queda nada en la carpeta actual.
- `build.sh` borra el directorio de compilación cuando su `CMakeCache.txt` viene de
  otra ruta (por ejemplo, tras mover o copiar la carpeta del proyecto).

### Pruebas y documentación

- Actualizada la prueba `tarGzipRoundTrip` y añadidas pruebas de extracción:
  carpeta única, archivo renombrado, sin pisar carpetas existentes, varios
  elementos y sin temporales sobrantes.
- `docs/archives.md` describe la extracción por carpeta temporal.

## 0.1.46

### Características nuevas

- Marca visual del portapapeles en las vistas de cuadrícula y lista: lo copiado
  se resalta con un borde de acento y lo cortado se atenúa.
- `App.clipboardMark(url)` y `Theme.cutOpacity` para consultar y estilar esas
  marcas.

### Correcciones

- Cortar o copiar ya no se pierde al borrar un archivo. Solo el pegado de «cortar»
  vacía el portapapeles; borrar, mover por arrastre o renombrar no lo afectan.

### Pruebas y documentación

- Pruebas de supervivencia del portapapeles y de las marcas de copiado/cortado.
- Documentación y README actualizados.

## Hasta 0.1.45 (acumulado)

### Navegación y vistas

- Listado asíncrono en dos fases (nombres primero, metadatos después) con
  cancelación por generaciones y vigilancia de directorios con `inotify`.
- Vista de cuadrícula y de lista; densidad, tamaño de iconos y miniaturas de
  imagen y vídeo configurables.
- Ordenación por nombre, tamaño, fecha o tipo con carpetas primero; filtro
  instantáneo; archivos ocultos conmutables.
- Migas de pan editables, historial atrás/adelante y subir de carpeta.
- Barra lateral con lugares XDG, lugares propios reordenables y dispositivos
  (montar, desmontar, expulsar vía UDisks2).
- Panel de información (`F11`) y diálogo de propiedades (`Alt+Intro`).

### Pestañas y ventanas

- Pestañas con estado independiente, reapertura, límite configurable, clic
  central y `Ctrl+Enter`.
- Restauración de sesión, instancia única por D-Bus y opciones `--new-tab`,
  `--new-window` y `--select`.

### Operaciones de archivos

- Copiar, mover y renombrar con `FICLONE` cuando es posible y renombrado atómico.
- Diálogo de conflictos con combinar carpetas y «Aplicar a todos».
- Deshacer y rehacer para mover, copiar, renombrar, crear, comprimir y papelera.
- Papelera de freedesktop (ver, restaurar, eliminar, vaciar) y vista de Recientes.
- Renombrado en lote (`Mayús+F2`) con vista previa y detección de conflictos.
- Comprimir (zip, tar.gz, tar.xz, tar.zst, 7z) y extraer con las herramientas del
  sistema.
- Portapapeles interoperable con Nautilus y Dolphin.

### Arrastrar y soltar

- Salida como `text/uri-list`, tira flotante con icono y nombre, y menú al soltar
  para mover, copiar o enlazar.
- Selección por marco con modos reemplazar, añadir y alternar, y desplazamiento
  automático en los bordes.

### Búsqueda, vista previa y comandos

- Búsqueda recursiva con filtros por tipo (`Ctrl+Mayús+F`).
- Vista previa rápida con `Espacio` (imagen, texto, Markdown, vídeo, PDF y
  carpetas) y «Abrir con» basado en GIO.
- Paleta de comandos (`Ctrl+K`) y registro único de acciones compartido con el
  menú principal.

### Apariencia y configuración

- Temas claro, oscuro y automático; paletas JSON externas e importación de
  OozeShell/Matugen, qt6ct y KDE; acento del sistema por el portal.
- Tema de iconos, escala y tipografía configurables; modo ligero.
- Ventana de configuración con pestañas y aplicaciones predeterminadas por tipo.
- Interfaz en español e inglés.
