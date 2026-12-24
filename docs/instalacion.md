# Instalación

Documenta `install.sh`, `packaging/arch/PKGBUILD` y el flake de Nix (`flake.nix`,
`nix/package.nix`). Para compilar durante el desarrollo ver [scripts.md](scripts.md).

Repositorio: <https://github.com/oozeux/ooze-files> (rama `main`).

```sh
git clone https://github.com/oozeux/ooze-files.git
cd ooze-files
```

Requisito común: Qt 6.5 o superior. Distribuciones con Qt anterior (por ejemplo
Debian 12 o Ubuntu 24.04, con Qt 6.4) no compilan Ooze Files sin instalar un Qt más
nuevo por otra vía.

## Arch Linux

### Con el script

```sh
./Scripts/install.sh --deps
```

Instala con `pacman` lo necesario para compilar (`base-devel`, `cmake`, `ninja`,
`pkgconf`, `qt6-base`, `qt6-declarative`, `qt6-svg`, `qt6-tools`, `qt6-wayland`,
`glib2`), compila en `build/install` e instala en `~/.local`. Con `--optional` añade
`ffmpeg`, `poppler`, `squashfs-tools`, `zip`, `unzip` y `7zip`.

Para instalar en todo el sistema:

```sh
./Scripts/install.sh --deps --system
```

### Con paquete de pacman

Dos variantes en `packaging/arch/`; ambas dejan un paquete normal que se desinstala
con `pacman -R`:

```sh
cd packaging/arch
makepkg -si                    # compila el árbol local (PKGBUILD)
makepkg -p PKGBUILD-git -si    # clona y compila main desde GitHub (ooze-files-git)
```

`PKGBUILD` no descarga nada y sirve para probar cambios locales. `PKGBUILD-git`
funciona también copiado a una carpeta vacía y genera la versión con el número de
`CMakeLists.txt` más el commit (`0.1.52.rN.hash`); declara `provides` y `conflicts`
con `ooze-files`, de modo que no se instalan los dos a la vez.

Las pruebas no se ejecutan por defecto; para correrlas durante el empaquetado:

```sh
OOZE_CHECK=1 makepkg -si
```

## NixOS y Nix

Probar sin instalar:

```sh
nix run github:oozeux/ooze-files
nix run .
```

Instalar en el perfil del usuario:

```sh
nix profile install .#default
```

En una configuración con flakes, el paquete se añade como entrada y se instala:

```nix
{
  inputs.ooze-files.url = "github:oozeux/ooze-files";

  outputs = { nixpkgs, ooze-files, ... }: {
    nixosConfigurations.equipo = nixpkgs.lib.nixosSystem {
      modules = [
        ({ pkgs, ... }: {
          environment.systemPackages = [
            ooze-files.packages.${pkgs.stdenv.hostPlatform.system}.default
          ];
        })
      ];
    };
  };
}
```

También hay un overlay, que añade `pkgs.ooze-files`:

```nix
nixpkgs.overlays = [ ooze-files.overlays.default ];
```

Los comandos con `github:oozeux/ooze-files` usan lo que haya en `main`, así que el
flake con `apps` y `overlays` solo estará disponible tras subir esos cambios. Para
desarrollar, el
entorno está en `nix/devshell.nix` (`nix develop -f nix/devshell.nix`) y `build.sh`
lo usa solo cuando detecta Nix.

### Lanzador rápido sin `nix-shell`

`run.sh` sirve para desarrollar, pero entra en la shell de nix y tarda. Para el uso
diario se compila el paquete con el `nixpkgs` del sistema, de modo que Qt coincide con
el de la sesión, y el lanzador apunta al binario envuelto:

```sh
mkdir -p ~/.local/share/ooze-files
nix-build -E 'with import <nixpkgs> { }; callPackage ./nix/package.nix { poppler_utils = poppler-utils; }' \
    -o ~/.local/share/ooze-files/result
./Scripts/install-desktop.sh --binary ~/.local/share/ooze-files/result/bin/ooze-files
```

El enlace `result` es una raíz del recolector de basura, así que `nix-collect-garbage`
no borra el binario. Tras cambiar el código hay que repetir `nix-build`.

El paquete envuelve el binario con `ffmpeg`, `squashfs-tools` y `poppler-utils` en
el `PATH`, así que las vistas previas de vídeo y PDF funcionan sin instalar nada más.

## Otras distribuciones

```sh
./Scripts/install.sh --deps
```

El script detecta la familia por `/etc/os-release` y usa `apt` (Debian y derivadas),
`dnf` (Fedora) o `zypper` (openSUSE). `./Scripts/install.sh --print-deps` muestra los
paquetes sin instalar nada y `--family` fuerza la familia en una derivada que no se
detecte. En una distribución no reconocida el script lo dice y pide instalar a mano
Qt 6.5+ (base, declarative, svg, tools y wayland), glib2, cmake, ninja, pkg-config y
un compilador C++20.

Los nombres de paquetes de Debian, Fedora y openSUSE están escritos de memoria y sin
probar en esas distribuciones; si alguno no existe, el gestor lo indicará y basta
con ajustar la lista en `build_packages`.

## Opciones de `install.sh`

| Opción | Efecto |
| --- | --- |
| `--deps` | instala las dependencias de compilación |
| `--optional` | con `--deps`, añade las herramientas opcionales |
| `--prefix RUTA` | destino (por defecto `~/.local`) |
| `--system` | instala en `/usr/local` con `sudo` |
| `--check` | ejecuta las pruebas tras compilar |
| `--strict` | con `--check`, no instala si una prueba falla |
| `--set-default` | fija Ooze Files como gestor de carpetas |
| `--uninstall` | desinstala lo instalado antes con el script |
| `--family`, `--print-deps` | elegir la familia y listar paquetes |

## Flujo de `install.sh`

1. Detecta la familia de la distribución y, con `--deps`, instala los paquetes.
2. Comprueba `cmake` y `pkg-config`.
3. Borra `build/install` si su caché viene de otra ruta (proyecto movido o copiado).
4. Configura en Release con `-DOOZE_FILES_BUILD_TESTS=OFF`, salvo con `--check`.
5. Compila en paralelo.
6. Con `--check` ejecuta `ctest` con `QT_QPA_PLATFORM=offscreen`. Si falla, avisa y
   sigue instalando, salvo con `--strict`.
7. Instala con `cmake --install` (con `sudo` si es `--system`).
8. Si el prefijo no es `/usr` ni `/usr/local`, escribe la ruta absoluta del binario
   en `Exec=` del `.desktop`, porque `~/.local/bin` puede no estar en el `PATH` que
   ve el entorno gráfico.
9. Actualiza las cachés de escritorio e iconos y avisa si `PREFIJO/bin` no está en
   el `PATH`.

La desinstalación usa `build/install/install_manifest.txt`, que escribe CMake al
instalar; solo funciona desde la carpeta donde se compiló.

## Qué se instala

`bin/ooze-files`, `share/applications/ooze-files.desktop` y
`share/icons/hicolor/scalable/apps/ooze-files.svg`. Con
`-DOOZE_FILES_INSTALL_DBUS_SERVICE=ON` también
`share/dbus-1/services/org.freedesktop.FileManager1.service`, desactivado por
defecto porque Nautilus y Dolphin instalan un archivo con ese mismo nombre (ver
[filemanager1.md](filemanager1.md)). Las rutas salen de
`GNUInstallDirs`, incluido explícitamente en `CMakeLists.txt`.

## Fallos de pruebas en una distribución

Instalar no depende de las pruebas. Para investigar un fallo, compilar con pruebas y
ver la salida completa:

```sh
./Scripts/install.sh --check
```

o, sin instalar, `./Scripts/build.sh -t` en un entorno con las dependencias. Adjuntar la
salida de `ctest --output-on-failure` es lo que permite saber qué prueba falla y por
qué.
