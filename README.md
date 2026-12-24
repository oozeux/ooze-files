# Ooze Files 0.1.56

Administrador de archivos minimalista para Wayland, escrito en C++20 y Qt 6/QML.
Pensado como gestor de archivos diario: rápido, sin dependencias de escritorio y
con una interfaz que respeta el tema del sistema.

Estado: **Alfa**. La navegación y las operaciones de archivos locales son
funcionales; los backends remotos llegan en fases posteriores
([hoja de ruta](docs/hoja-de-ruta.md)).

## Contenido

- [Lo esencial](#lo-esencial)
- [Requisitos](#requisitos)
- [Instalación](#instalación)
- [Uso](#uso)
- [Documentación](#documentación)
- [Licencia](#licencia)

## Lo esencial

- Pestañas con estado propio, restauración de sesión e instancia única por D-Bus.
- Vistas de cuadrícula y lista, miniaturas, vista previa con `Espacio` y búsqueda recursiva.
- Copiar, mover, deshacer, papelera, comprimir y extraer, con arrastrar y soltar.
- Renombrado en lote, paleta de comandos (`Ctrl+K`) y menús contextuales.
- Temas claro, oscuro y automático, paletas externas y modo Cristal.
- Dispositivos (UDisks2), Recientes y configuración en JSON legible.

Lista completa en [docs/caracteristicas.md](docs/caracteristicas.md) y atajos en
[docs/atajos.md](docs/atajos.md).

## Requisitos

- Linux con Wayland (probado en Niri, Hyprland y MangoWM).
- Qt 6.5 o superior, CMake 3.21+, Ninja y un compilador con C++20.
- Un tema de iconos instalado (Breeze, Papirus o Adwaita).
- Opcionales: `ffmpeg`, `poppler-utils`, `squashfs-tools` o `7zip` (necesario además para contraseñas y archivos divididos).

Detalle en [docs/compilacion.md](docs/compilacion.md#requisitos).

## Instalación

```sh
git clone https://github.com/oozeux/ooze-files.git && cd ooze-files
./Scripts/install.sh --deps                      # Arch, Debian, Fedora, openSUSE
cd packaging/arch && makepkg -si         # Arch, como paquete de pacman
nix run github:oozeux/ooze-files         # NixOS y Nix, con el flake
```

`install.sh` instala en `~/.local` por defecto. Todas las opciones, temas y
compilación manual en [docs/instalacion.md](docs/instalacion.md) y
[docs/compilacion.md](docs/compilacion.md).

## Uso

```sh
ooze-files                 # restaura la sesión
ooze-files ~/Descargas     # carpeta concreta
ooze-files --new-window ~/tmp
```

Todas las opciones de la línea de comandos en [docs/uso.md](docs/uso.md). La
configuración vive en `~/.config/ooze-files/config.json` y se describe en
[docs/configuration.md](docs/configuration.md).

## Documentación

Índice completo en [docs/README.md](docs/README.md).

| Tema | Documento |
| --- | --- |
| Instalación y uso | [instalacion](docs/instalacion.md), [uso](docs/uso.md) |
| Características y atajos | [caracteristicas](docs/caracteristicas.md), [atajos](docs/atajos.md) |
| Configuración y temas | [configuration](docs/configuration.md), [temas](docs/temas.md) |
| Desarrollo | [compilación y pruebas](docs/compilacion.md), [estructura](docs/estructura.md), [arquitectura](docs/architecture.md) |
| Novedades | [CHANGELOG](CHANGELOG.md), [hoja de ruta](docs/hoja-de-ruta.md) |

## Licencia

GPL-3.0-or-later. Ver [LICENSE](LICENSE).
