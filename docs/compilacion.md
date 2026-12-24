# Compilación y pruebas

## Requisitos

- Linux con Wayland (probado en Niri, Hyprland y MangoWM; X11 debería funcionar sin garantías).
- Qt 6.5 o superior: `Core`, `Gui`, `Qml`, `Quick`, `DBus`, `Svg`, `Test`.
  `Svg` es necesario para los iconos de los temas actuales.
- CMake 3.21+, Ninja (o Make) y un compilador con C++20.
- Un tema de iconos instalado (por ejemplo Breeze, Papirus o Adwaita).

Dependencias opcionales (la aplicación funciona sin ellas y avisa en
Configuración → Comportamiento):

- `ffmpeg` y `ffprobe`: pósteres y miniaturas de vídeo;
- `poppler-utils` (`pdftoppm`): primera página de los PDF;
- `squashfs-tools` (`unsquashfs`) o `7zip`: iconos incrustados en AppImage. Si no hay `unsquashfs`, se usa 7zip como alternativa (en Arch no hace falta instalar nada extra si ya lo tienes para `.7z`).

## Compilación

Con Nix (entorno reproducible incluido):

```sh
nix develop -f nix/devshell.nix
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Con los scripts incluidos (ver [scripts.md](scripts.md)):

```sh
./Scripts/build.sh -d -t
./Scripts/run.sh -d
```

Compilación directa, con Qt 6 en el sistema:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Instalación:

```sh
cmake --install build --prefix ~/.local
```

El paquete de Nix está en `nix/package.nix` y el flake queda fijado en
`flake.lock` (rama `nixos-26.05`, Qt 6.11):

```sh
nix build .#default
```

## Pruebas

```sh
ctest --test-dir build --output-on-failure
```

Cubre rutas en bytes, configuración, backend local, modelo proxy, operaciones de
archivos, deshacer, papelera, archivos comprimidos, dispositivos, vigilancia de
directorios, recientes, vista previa, Abrir con, iconos, pestañas, temas y el
controlador (arrastre, soltura y portapapeles).
