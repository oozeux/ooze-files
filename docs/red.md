# Ubicaciones de red (módulo opcional)

Documenta `src/core/NetworkLocations.{h,cpp}` (`NetworkService` y `NetworkSecrets`), `qml/components/ConnectDialog.qml` y la sección «RED» de la barra lateral.

## Propósito

Conectar a recursos SMB, NFS, SFTP, WebDAV (`dav`, `davs`) y FTP, y navegarlos como una carpeta más. Es un módulo
opcional: desactivado no se crea ningún objeto, proceso ni vigilante, y la barra lateral no muestra la sección.

## Activación

Ajustes → Avanzado → Red → «Ubicaciones de red». El valor se guarda en `network.enabled` de `config.json`
(ver [configuration.md](configuration.md)) y se lee solo al arrancar: el ajuste muestra «Reinicia para activar el módulo»
y el botón «Reiniciar ahora» (`App.restartApplication()`), que guarda la configuración, cierra y vuelve a lanzar la
aplicación.

## Cómo funciona

No añade librerías: usa GVfs a través del programa `gio` (paquete glib2) y las carpetas FUSE de
`$XDG_RUNTIME_DIR/gvfs`. Cada montaje aparece allí como una carpeta local, así que listar, copiar, arrastrar y las
propiedades usan `LocalVfs` sin cambios.

| Pieza | Función |
|---|---|
| `Network::normalizeUrl` | Acepta `smb://`, `//host/recurso`, `\\host\recurso`, `host:/ruta` (NFS), `ssh://`; rechaza contraseñas en la dirección |
| `Network::parseMountDirName` | Interpreta nombres como `smb-share:server=nas,share=media` o `sftp:host=srv,user=me` |
| `Network::keyOf` / `subPathOf` | Clave de montaje (SMB: servidor y recurso; SFTP/FTP/NFS: servidor) y subcarpeta a abrir dentro |
| `NetworkService` | Observa el directorio gvfs (200 ms de retardo) y ejecuta `gio mount` / `gio mount -u` / `gio list network://` |
| `NetworkSecrets` | Guarda, consulta y borra contraseñas en el llavero del sistema con `secret-tool` |
| `Network::parseDiscovery` | Interpreta la salida de la búsqueda en red: solo protocolos admitidos, con nombre de equipo y sin duplicados |

Los montajes ya existentes (hechos en otro programa) aparecen también en la sección «RED» aunque no estén guardados.

## Credenciales

- La contraseña no va en la dirección ni en los argumentos: se escribe por la entrada estándar de `gio`.
- Sin usuario ni contraseña se intenta el acceso anónimo o el del llavero de GVfs. Si el servidor lo rechaza se abre el
  diálogo con «Se necesitan credenciales» y el usuario guardado ya rellenado.
- Cada operación tiene un límite de 60 s.

### Recordar usuario y contraseña

- **Usuario:** se guarda en `network.locations[].user` de `config.json` junto a la dirección y el nombre. No es un
  secreto, pero se valida (máximo 64 caracteres y sin caracteres de control). Se guarda solo cuando el servidor ha
  aceptado la conexión.
- **Contraseña:** nunca se escribe en `config.json` ni en ningún archivo de la aplicación. Si el usuario deja activo
  «Recordar contraseña en el llavero del sistema», pasa al llavero (Secret Service: GNOME Keyring, KWallet, KeePassXC…)
  con `secret-tool store`, y solo después de que el servidor la haya aceptado, de modo que una contraseña errónea no
  se guarda.
- La contraseña viaja a `secret-tool` por la entrada estándar, nunca como argumento (los argumentos son visibles para
  otros procesos). Los atributos del elemento son `application=ooze-files`, `key=<servidor o recurso>` y `user`.
- Al abrir una ubicación guardada se busca la contraseña con `secret-tool lookup` y se pasa a `gio`. Si no hay, se
  intenta el montaje y, si el servidor la pide, se abre el diálogo.
- «Quitar de Red» borra también la contraseña del llavero.
- Si cambias de contraseña o de usuario, lo anterior de esa ubicación se borra antes de escribir lo nuevo. Si
  desactivas el interruptor al conectar, se borra lo guardado.
- Sin `secret-tool` (paquete `libsecret`) o sin un llavero en marcha, el interruptor no aparece y no se guarda nada:
  la contraseña se pide cada vez, como antes.
- Una ubicación que no se muestra en la barra lateral no guarda ni usuario ni contraseña.

## Buscar en la red

El botón «Buscar en la red» del diálogo ejecuta `gio list -l -a standard::target-uri network://` (límite de 20 s) y
muestra los equipos encontrados; al elegir uno se rellena la dirección y el foco pasa al usuario.

- Solo aparecen equipos anunciados por DNS-SD/Avahi y que GVfs reconozca (`gvfs-dnssd`; `gvfs-smb` o `gvfs-nfs` para
  montarlos). Un servidor SMB que no se anuncia por Avahi no sale: hay que escribir su dirección.
- Un mismo equipo puede salir varias veces si ofrece varios protocolos (por ejemplo SMB y SFTP).
- Con SMB se elige el equipo y, al conectar, GVfs lista sus recursos compartidos.
- Si falta el soporte, el diálogo lo indica y se puede seguir escribiendo la dirección a mano.

## Interfaz

- Sección «RED» con las ubicaciones guardadas (`network.locations`), indicador de conectada y botón para desconectar.
- «Conectar a servidor…» abre `ConnectDialog` (dirección, usuario, contraseña, nombre, «Mostrar en la barra lateral»,
  «Recordar contraseña en el llavero del sistema» y «Buscar en la red»).
- Menú contextual: Abrir / Conectar y abrir, Desconectar, Conectar con otro usuario… (campos vacíos), Quitar de Red
  (borra también la contraseña recordada).
- Se puede soltar archivos sobre una ubicación conectada.

## Requisitos

`gio` y los backends de GVfs de cada protocolo (en Arch: `gvfs`, `gvfs-smb`, `gvfs-nfs`, `gvfs-dnssd`…). Si falta `gio`
se muestra el motivo en Ajustes → Avanzado y no se intenta montar nada.

Opcional: `secret-tool` (paquete `libsecret` en Arch; `libsecret-tools` en Debian/Ubuntu) y un servicio de llavero en
marcha para recordar contraseñas; y Avahi con `gvfs-dnssd` para «Buscar en la red».

## Pruebas

`tests/unit/tst_network.cpp` cubre las funciones puras, el análisis de la búsqueda en red, los atributos del llavero
y el listado sobre un directorio temporal; no monta nada real ni toca el llavero. `tst_config` comprueba que solo el
usuario se guarda en `config.json`.
