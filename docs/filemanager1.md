# Gestor de archivos del sistema: `org.freedesktop.FileManager1`

Documenta `src/core/FileManagerService.{h,cpp}`, su conexión en `src/app/main.cpp`,
`ApplicationController::openLocation`, `packaging/org.freedesktop.FileManager1.service.in`
y la parte de `install-desktop.sh` que instala el servicio. Explica qué hace falta
para que otras aplicaciones abran carpetas con Ooze Files y no con otro gestor.

## Tres caminos para que otra aplicación abra una carpeta

| Camino | Quién lo usa | Qué necesita Ooze Files |
|---|---|---|
| Asociación MIME | `xdg-open`, `gio open`, `QDesktopServices`, el portal `OpenURI` al abrir una carpeta | `ooze-files.desktop` registrado como predeterminado de `inode/directory` |
| Línea de comandos y `org.ooze.Files` | Scripts, atajos del compositor, herramientas propias | Nada más; ya existe |
| `org.freedesktop.FileManager1` | «Mostrar en carpeta», «Abrir ubicación»: Firefox, Chromium, Electron, Telegram, Steam, clientes de torrents, el portal para Flatpak | El servicio de este documento |

Los dos primeros caminos no sirven para «Mostrar en carpeta». `xdg-open` solo abre
una carpeta; no sabe seleccionar un archivo. Por eso las aplicaciones llaman por
D-Bus a `FileManager1`, y si nadie responde ese nombre, el bus arranca el primer
gestor que lo declare (Nautilus, Dolphin, Thunar).

## Contrato D-Bus

| Elemento | Valor |
|---|---|
| Bus | Sesión |
| Nombre | `org.freedesktop.FileManager1` |
| Objeto | `/org/freedesktop/FileManager1` |
| Interfaz | `org.freedesktop.FileManager1` |

| Método | Firma | Efecto en Ooze Files |
|---|---|---|
| `ShowFolders` | `(as uris, s startup_id)` | Abre cada carpeta |
| `ShowItems` | `(as uris, s startup_id)` | Abre la carpeta que contiene cada elemento y lo selecciona |
| `ShowItemProperties` | `(as uris, s startup_id)` | Igual que `ShowItems` (ver «Límites») |

Es independiente de `org.ooze.Files`, que sigue existiendo y sigue siendo el
servicio de instancia única propio. Un mismo proceso exporta los dos.

## Estructura

```
FileManagerService                 src/core
├── registerOnBus()                exporta el objeto y después pide el nombre
├── ShowFolders / ShowItems /      slots exportados; convierten las URI en Location
│   ShowItemProperties
├── locationsForFolders()          resuelve URI de carpetas
├── locationsForItems()            resuelve URI de elementos
└── locationRequested(folder,      señal, una por cada Location
    selectName)

main.cpp                           src/app
├── --dbus-activated               opción oculta; marca el arranque por activación
├── FileManagerService             se crea con el controlador y se registra solo si es el propietario de org.ooze.Files
└── locationRequested ─────────┬─▶ ApplicationController::openLocation
                               └─▶ present()  muestra y activa la ventana

ApplicationController
└── openLocation(folder, selectName, replaceActive)
```

### `Location`

Par `(folder, selectName)`: la carpeta que hay que mostrar y el nombre que hay que
seleccionar dentro de ella (vacío si no hay nada que seleccionar). Es el único
vocabulario que cruza del servicio al controlador.

### Resolución de URI

Las dos funciones `locationsFor…` son estáticas y no tocan el bus, así que se
prueban sin D-Bus.

| Entrada | `locationsForFolders` | `locationsForItems` |
|---|---|---|
| Carpeta local | La carpeta, sin selección | Su carpeta padre, con la carpeta seleccionada |
| Archivo local | Su carpeta, con el archivo seleccionado | Su carpeta, con el archivo seleccionado |
| Raíz `/` | La raíz | La raíz, sin selección |
| Ruta local inexistente | Se ignora | Se ignora |
| URL no local (`sftp://`, `smb://`…) | Se pasa tal cual | Se pasa tal cual |
| Ruta absoluta sin esquema (`/home/ana`) | Se acepta como archivo local | Se acepta como archivo local |
| Texto vacío, sin esquema o inválido | Se ignora | Se ignora |

Después de resolver:

- Se descartan carpetas repetidas. Si varios elementos están en la misma carpeta,
  se abre una sola vez y se selecciona el primero.
- Se aplica un máximo de `kMaxLocations` (16) por llamada, para que un cliente
  descontrolado no llene la ventana de pestañas.

### Registro en el bus

`registerOnBus()` hace tres cosas, en este orden:

1. Comprueba que hay bus de sesión. Si no lo hay, avisa y devuelve `false`.
2. Exporta `/org/freedesktop/FileManager1` con todos los slots.
3. Pide el nombre `org.freedesktop.FileManager1` **sin permitir reemplazo y sin
   cola**. Si otro proceso ya lo tiene, quita el objeto, lo deja anotado en el
   registro (`ooze.files.filemanager`) y devuelve `false`.

El objeto se exporta antes de pedir el nombre para que ninguna llamada llegue a un
nombre que todavía no tiene objeto detrás.

Ooze Files nunca le quita el nombre a otro gestor en marcha. Si Nautilus ya lo
tiene, las llamadas siguen yendo a Nautilus hasta que se cierre o se desinstale.

### `openLocation`

Decide qué hace la ventana con cada `Location`:

| Situación | Resultado |
|---|---|
| `replaceActive` es verdadero | Navega la pestaña activa a la carpeta |
| Ya hay una pestaña en esa carpeta | La activa y selecciona el elemento |
| Hay sitio | Abre una pestaña nueva en la carpeta y selecciona el elemento |
| Se alcanzó `maxTabs` | Muestra el aviso «Máximo de N pestañas alcanzado» |

Nunca se reemplaza lo que el usuario está mirando salvo en el primer caso, que
solo ocurre en el arranque por activación.

### Arranque por activación (`--dbus-activated`)

Cuando nadie tiene el nombre, el bus lee `org.freedesktop.FileManager1.service`,
arranca `ooze-files --dbus-activated` y **retiene la llamada** hasta que el proceso
pide el nombre. La llamada se entrega después, cuando el bucle de eventos ya corre.

Con esa opción:

- No se restaura la sesión: se trata como un arranque con destino explícito, así
  que hay una sola pestaña inicial.
- La primera `Location` recibida reemplaza esa pestaña inicial (`replaceActive`);
  el resto abre pestañas nuevas. Sin esto quedaría una pestaña de `$HOME` sobrante.

La opción no aparece en `--help`.

## Qué hay que instalar

| Instalación | Qué escribe | Dónde |
|---|---|---|
| `./Scripts/install-desktop.sh --set-default` | `.desktop`, icono, asociación MIME y el servicio D-Bus | `~/.local/share/…` |
| `cmake -DOOZE_FILES_INSTALL_DBUS_SERVICE=ON` + `cmake --install` | El servicio D-Bus con la ruta absoluta del binario | `<prefijo>/share/dbus-1/services/` |
| Paquete Nix | Igual que la anterior, activada en `nix/package.nix` | Almacén de Nix |

El servicio instalado tiene este contenido (la ruta del binario varía):

```
[D-BUS Service]
Name=org.freedesktop.FileManager1
Exec=/usr/bin/ooze-files --dbus-activated
```

### Por qué la opción de CMake está desactivada por defecto

Nautilus y Dolphin instalan un archivo con el mismo nombre en
`/usr/share/dbus-1/services/`. En una distribución con paquetes, instalar el de
Ooze Files provoca un conflicto de archivos o sustituye al del otro gestor sin
avisar. El instalador de usuario no tiene ese problema: `~/.local/share` se busca
antes que `/usr/share`.

Para un paquete de distribución que quiera ser el gestor único, activar la opción
y declarar `provides` y `conflicts` sobre el paquete que ya trae ese archivo.

### NixOS

El servicio solo se activa si el paquete está registrado en el bus del sistema:

```nix
services.dbus.packages = [ ooze-files.packages.${pkgs.stdenv.hostPlatform.system}.default ];
```

Con el instalador de usuario no hace falta.

## Para que sea el único gestor

1. Instalar el servicio y fijar el predeterminado: `./Scripts/install-desktop.sh --set-default`.
2. Quitar o enmascarar los demás gestores que declaran `FileManager1`. Mientras
   exista otro `.service` con el mismo nombre en una ruta que el bus lea antes, o
   un gestor en marcha que ya lo posea, ganará ese.
3. Si tras instalar el servicio las llamadas siguen yendo a otro gestor, cerrar
   sesión y volver a entrar para que el bus de sesión empiece de cero.

## Entorno de Wayland en el arranque por activación

Un proceso arrancado por el bus no hereda el entorno de la sesión: hereda el
«entorno de activación» del bus. En compositores minimalistas (Hyprland, Niri,
MangoWM) falta `WAYLAND_DISPLAY` y la aplicación no puede abrir ventana. Se
soluciona una vez, en el arranque del compositor:

```sh
dbus-update-activation-environment --systemd WAYLAND_DISPLAY XDG_CURRENT_DESKTOP XDG_SESSION_TYPE
```

Síntoma si falta: la llamada falla (por tiempo de espera o porque el proceso
termina) y el registro del bus indica que el servicio no llegó a pedir el nombre.
Arrancar `ooze-files` a mano desde una terminal de la sesión muestra el error real.

## Comprobar que funciona

```sh
busctl --user status org.freedesktop.FileManager1
```

Debe mostrar el `ooze-files` en ejecución como propietario.

```sh
gdbus call --session \
  --dest org.freedesktop.FileManager1 \
  --object-path /org/freedesktop/FileManager1 \
  --method org.freedesktop.FileManager1.ShowItems \
  "['file:///home/ana/nota.txt']" ""
```

Debe abrir la carpeta con `nota.txt` seleccionado. Con Ooze Files cerrado, la misma
llamada debe arrancarlo (activación).

Registro detallado: `QT_LOGGING_RULES="ooze.files.filemanager=true"`.

## Límites

- `ShowItemProperties` no abre el diálogo de propiedades; hace lo mismo que
  `ShowItems`. El diálogo de propiedades solo existe para una fila de la vista
  actual, no para una ruta arbitraria.
- Con varios elementos en una misma carpeta solo se selecciona el primero.
- `startup_id` se ignora. En Wayland, el compositor puede negar el foco a una
  ventana activada sin el token correspondiente; en ese caso la ventana aparece
  pero no toma el foco.
- Las rutas con bytes que no son UTF-8 llegan como URI codificadas en
  porcentaje y no se garantiza que se resuelvan al mismo archivo.
- Una segunda instancia independiente (`--new-window`) no exporta este servicio:
  solo lo hace el propietario de `org.ooze.Files`.

## Seguridad

Cualquier proceso del mismo usuario puede llamar al servicio, igual que a
`org.ooze.Files`. Por eso:

- Los métodos solo reciben URI y navegan; no ejecutan nada, no leen contenido y
  no cambian la configuración.
- Las URI se validan: las que no tienen esquema ni son rutas absolutas, y las
  rutas locales que no existen, se descartan.
- Hay un máximo de 16 destinos por llamada.
- El nombre se pide sin reemplazo: no se puede usar para desplazar a otro
  servicio.

## Pruebas

`tests/unit/tst_filemanagerservice.cpp`, registrada como `filemanagerservice`.

| Grupo | Qué comprueba |
|---|---|
| Resolución | Carpetas, archivos, raíz, inexistentes, URI inválidas, rutas sin esquema, URL remotas, duplicados y tope de 16 |
| Bus | Una llamada real de `ShowItems` y de `ShowFolders` desde un segundo cliente llega como `locationRequested` |
| Propietario | Un segundo servicio no reemplaza al que ya tiene el nombre |

Las pruebas de bus se omiten si no hay bus de sesión o si otro proceso ya posee
`org.freedesktop.FileManager1`, para no fallar en máquinas con otro gestor abierto.
