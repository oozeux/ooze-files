# Comprimir y extraer

Documenta `src/core/Archive.{h,cpp}` y `ArchiveTask` en `FileOperations`.

Comprimir y extraer completo usan las herramientas del sistema; los formatos sin
herramienta instalada no se ofrecen. La navegación por dentro usa libarchive (ver
más abajo).

## Navegar dentro de un archivo

Doble clic en un `.zip`, `.rar`, `.7z`, `.tar`, `.tar.gz/xz/zst/bz2` abre su
contenido como una carpeta de solo lectura (ya no se delega en Ark). Se puede
desactivar en Configuración › «Abrir archivos comprimidos dentro de Ooze».

- URL: `archive:///ruta/al/archivo.zip?p=/carpeta/interna`. Sin `p` es la raíz.
  Subir desde la raíz sale a la carpeta que contiene el archivo.
  También se puede escribir `/ruta/archivo.zip/carpeta` en la barra de ruta.
- Backend `ArchiveVfs` + `ArchiveReader` (libarchive ≥ 3.4, incluye RAR y RAR5).
  La primera carga lee todo el archivo y guarda un índice en memoria (4 archivos
  como máximo, invalidado por tamaño y fecha); entrar en carpetas es inmediato.
- `ArchiveIndex` crea las carpetas implícitas y descarta rutas con `..`.
- Abrir un archivo interno lo extrae a `~/.cache/ooze-files/archive-open/` (solo
  lectura, sin bit de ejecución) y lo abre con la aplicación predeterminada. Se
  limpia lo no usado en 3 días.
- Menú contextual: «Extraer aquí» (selección, junto al archivo) y «Extraer todo
  aquí». Lo extraído se puede deshacer.
- Los enlaces simbólicos se crean al final y solo si su carpeta es normal; no se
  abren enlaces internos.

## Contraseñas (solo ZIP)

Los nombres de un ZIP cifrado son legibles, así que se navega sin contraseña. Al
abrir o extraer un elemento cifrado aparece un diálogo; la clave se guarda solo
en memoria mientras la app esté abierta (`ArchiveReader::setPassphrase`) y se
reintenta la acción. «Extraer todo aquí» en un ZIP cifrado extrae a una carpeta
con el nombre del archivo. 7z y RAR cifrados muestran un aviso (libarchive no
los descifra). «Extraer aquí» sobre el `.zip` en disco sigue usando `unzip` y no
pide contraseña.

Límites: sin contraseñas en 7z/RAR, sin escribir ni copiar/pegar ni arrastrar
desde dentro, sin archivos anidados, sin vigilancia de cambios. Los nombres no
UTF-8 en zip antiguos pueden verse con caracteres erróneos.

## Comprimir

«Comprimir ▸» del menú contextual lista los formatos disponibles:

| Formato | Herramientas (por orden de preferencia) |
|---|---|
| `.zip` | `zip`, `7z`/`7zz`/`7za`, `bsdtar` |
| `.tar.gz` | `tar` (o `bsdtar`) y `gzip` |
| `.tar.xz` | `tar` (o `bsdtar`) y `xz` |
| `.tar.zst` | `tar` (o `bsdtar`) y `zstd` |
| `.7z` | `7z`/`7zz`/`7za` |

- El archivo se crea junto a los elementos seleccionados, que deben estar en la
  misma carpeta.
- Nombre: el de la carpeta si es una; el nombre sin extensión si es un archivo;
  el de la carpeta contenedora si son varios. Si ya existe se usa
  `nombre (2).tar.gz`, `nombre (3).tar.gz`…
- Los nombres que empiezan por `-` se pasan como `./-nombre` (y `tar` recibe
  `--`) para que no se interpreten como opciones.
- Si la herramienta falla, se borra el archivo parcial y se muestra la primera
  línea de su error.

### Comprimir como…

La última entrada del submenú abre `CompressDialog.qml`: nombre editable, formato
(chips con la extensión) y una vista previa del nombre final. Si ya existe un
archivo con ese nombre se avisa y se numera igual que arriba.

### Contraseña

El interruptor «Proteger con contraseña» solo se activa en `.zip` y `.7z` y requiere `7z`/`7zz`/`7za`. Pide la
contraseña dos veces y no deja comprimir si no coinciden.

- `.7z`: cifrado AES-256 con nombres de archivo también cifrados (`-mhe=on`).
- `.zip`: cifrado AES-256 (no el ZipCrypto clásico); algunos extractores antiguos no lo abren.
- La contraseña se entrega a `7z` por la entrada estándar, nunca como argumento, para que no aparezca en la lista de
  procesos.
- Los `.tar.*` no tienen cifrado y el interruptor queda desactivado.

- `App.suggestedArchiveName()` propone el nombre por defecto.
- `App.archiveTarget(nombre, formato)` devuelve `fileName`, `error` y `exists`; la
  vista previa y la tarea usan el mismo código (`FileOperations::archiveTargetName`),
  así lo que se ve es lo que se crea.
- `App.compressSelectionAs(formato, nombre)` lanza la tarea. Si el nombre ya trae la
  extensión del formato elegido no se duplica; `/`, `.`, `..`, vacío o más de 240
  bytes se rechazan.

Vigilar: `archiveTarget` consulta el disco en cada tecla (barato, pero es el único
acceso a disco lanzado desde QML). `cleanArchiveBase` concentra las reglas del
nombre; cualquier cambio ahí afecta a vista previa y tarea a la vez.

## Extraer

«Extraer aquí» aparece con un único archivo `.zip`, `.tar`, `.tar.gz`, `.tgz`,
`.tar.xz`, `.txz`, `.tar.zst`, `.tzst`, `.tar.bz2`, `.tbz2`, `.7z` o `.rar`.

- Siempre se extrae primero en una carpeta temporal oculta (`.ooze-tmp-…`) junto
  al archivo, nunca directamente en la carpeta actual. Así no se mezcla el
  contenido ni se pisan archivos.
- Al terminar, el nombre de la carpeta final depende del contenido (lo decide
  `ArchiveTask::placeExtracted`):

| Contenido del archivo | Resultado |
|---|---|
| Una sola carpeta en la raíz | Esa carpeta se mueve junto al archivo con su nombre original, aunque el `.zip` o `.tar` se haya renombrado |
| Varios elementos, o un solo archivo | Carpeta nueva con el nombre del archivo sin su extensión |

- Si ya existe una carpeta con ese nombre se usa `nombre (2)`, `nombre (3)`… Un
  enlace simbólico en la raíz cuenta como archivo, no como carpeta.
- El movimiento final usa `renameat2` con `RENAME_NOREPLACE` (`renameNoReplace`),
  así que nunca reemplaza una carpeta existente aunque aparezca entre medias.
- Herramientas: `tar` para los tar; `unzip`, `bsdtar` o `7z` para zip; `7z` o
  `bsdtar` para 7z; `unrar`, `7z` o `bsdtar` para rar.
- Las rutas peligrosas (`..`, absolutas) las rechazan las propias herramientas
  por defecto; además se extrae siempre en una carpeta recién creada.
- Si falla, se elimina la carpeta temporal y no queda nada en la carpeta actual.

## Límites

- Se ejecuta como un proceso hijo en el hilo de operaciones y no se puede
  cancelar; mientras dura, el resto de operaciones esperan.
- `unzip` y `tar` devuelven `1` para avisos sin importancia; se aceptan.
- Solo archivos locales.
- Comprimir y extraer se pueden deshacer: lo creado se envía a la papelera
  (ver [undo.md](undo.md)).
