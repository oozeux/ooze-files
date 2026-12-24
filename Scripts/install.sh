#!/usr/bin/env bash
# install.sh
set -euo pipefail

# raiz
cd "$(dirname "$(readlink -f "$0")")/.."

# argumentos
prefix=""
system=0
deps=0
optional=0
check=0
strict=0
uninstall=0
set_default=0
themes=0
print_deps=0
family=""
jobs=""

usage() {
    cat <<USAGE
Uso: ./Scripts/install.sh [opciones]

  --deps            instala las dependencias de compilacion con el gestor de paquetes
  --optional        con --deps, instala tambien las herramientas opcionales
                    (ffmpeg, poppler, squashfs-tools, zip, unzip, 7zip)
  --prefix RUTA     destino de la instalacion (por defecto ~/.local)
  --system          instala para todo el sistema en /usr/local (pide sudo)
  --check           ejecuta las pruebas despues de compilar
  --strict          con --check, no instala si alguna prueba falla
  --set-default     fija Ooze Files como gestor de carpetas (inode/directory)
  --themes          instala tambien los temas de colores de themes/ (install-themes.sh)
  -u, --uninstall   desinstala lo instalado antes con este script
  --family NOMBRE   fuerza la familia: arch, debian, fedora, suse
  --print-deps      muestra los paquetes de la familia detectada y termina
  -j, --jobs N      numero de trabajos en paralelo
  -h, --help        muestra esta ayuda

Compila en build/install y no ejecuta las pruebas salvo con --check, de modo que
una prueba que falle en tu distribucion no impide instalar.
USAGE
}

while [ $# -gt 0 ]; do
    case "$1" in
        --deps) deps=1 ;;
        --optional) optional=1 ;;
        --prefix) shift; prefix="${1:?falta la ruta del prefijo}" ;;
        --system) system=1 ;;
        --check) check=1 ;;
        --strict) strict=1 ;;
        --set-default) set_default=1 ;;
        --themes) themes=1 ;;
        -u|--uninstall) uninstall=1 ;;
        --family) shift; family="${1:?falta el nombre de la familia}" ;;
        --print-deps) print_deps=1 ;;
        -j|--jobs) shift; jobs="${1:?falta el numero de trabajos}" ;;
        -h|--help) usage; exit 0 ;;
        *) echo "opcion desconocida: $1" >&2; usage >&2; exit 2 ;;
    esac
    shift
done

if [ -z "$prefix" ]; then
    if [ "$system" = 1 ]; then
        prefix=/usr/local
    else
        prefix="$HOME/.local"
    fi
fi

build_dir="build/install"

# distribucion
detect_family() {
    local ids
    ids="$( ( . /etc/os-release 2>/dev/null && printf '%s %s' "${ID:-}" "${ID_LIKE:-}" ) || true )"
    case " $ids " in
        *" nixos "*) echo nixos ;;
        *" arch "*|*" archlinux "*|*" manjaro "*|*" endeavouros "*|*" cachyos "*) echo arch ;;
        *" debian "*|*" ubuntu "*) echo debian ;;
        *" fedora "*|*" rhel "*|*" centos "*) echo fedora ;;
        *" suse "*|*" opensuse "*|*" opensuse-tumbleweed "*|*" opensuse-leap "*) echo suse ;;
        *) echo unknown ;;
    esac
}

[ -n "$family" ] || family="$(detect_family)"

build_packages() {
    case "$1" in
        arch) echo "base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-svg qt6-tools qt6-wayland glib2 libarchive" ;;
        debian) echo "build-essential cmake ninja-build pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-wayland libglib2.0-dev libarchive-dev qml6-module-qtquick qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtqml-workerscript" ;;
        fedora) echo "gcc-c++ cmake ninja-build pkgconf-pkg-config qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel qt6-qttools-devel qt6-qtwayland glib2-devel libarchive-devel" ;;
        suse) echo "gcc-c++ cmake ninja pkgconf-pkg-config qt6-base-devel qt6-declarative-devel qt6-svg-devel qt6-tools-devel qt6-linguist-devel qt6-wayland glib2-devel libarchive-devel" ;;
        *) return 1 ;;
    esac
}

optional_packages() {
    case "$1" in
        arch) echo "ffmpeg poppler squashfs-tools zip unzip 7zip" ;;
        debian) echo "ffmpeg poppler-utils squashfs-tools zip unzip 7zip" ;;
        fedora) echo "ffmpeg-free poppler-utils squashfs-tools zip unzip 7zip" ;;
        suse) echo "ffmpeg poppler-tools squashfs zip unzip 7zip" ;;
        *) return 1 ;;
    esac
}

as_root() {
    if [ "$(id -u)" = 0 ]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    else
        echo "hace falta root o sudo para: $*" >&2
        exit 1
    fi
}

if [ "$print_deps" = 1 ]; then
    if ! build_packages "$family"; then
        echo "familia desconocida ($family); necesitas Qt 6.5+ (base, declarative, svg, tools, wayland), glib2, cmake, ninja, pkg-config y un compilador C++20" >&2
        exit 1
    fi
    echo "opcionales: $(optional_packages "$family")"
    exit 0
fi

refresh() {
    command -v update-desktop-database >/dev/null 2>&1 \
        && update-desktop-database "$prefix/share/applications" 2>/dev/null || true
    command -v gtk-update-icon-cache >/dev/null 2>&1 \
        && gtk-update-icon-cache -q -t "$prefix/share/icons/hicolor" 2>/dev/null || true
}

# desinstalacion
if [ "$uninstall" = 1 ]; then
    manifest="$build_dir/install_manifest.txt"
    if [ ! -f "$manifest" ]; then
        echo "no hay $manifest; solo se puede desinstalar desde la carpeta donde se instalo" >&2
        exit 1
    fi
    while IFS= read -r file || [ -n "$file" ]; do
        rm -f -- "$file" 2>/dev/null || as_root rm -f -- "$file"
    done < "$manifest"
    refresh
    echo "desinstalado"
    exit 0
fi

# dependencias
if [ "$family" = nixos ]; then
    echo "NixOS: usa el flake (nix run .#default, nix profile install .#default) o ./Scripts/build.sh" >&2
    exit 1
fi

if [ "$deps" = 1 ]; then
    if ! packages="$(build_packages "$family")"; then
        echo "familia desconocida; instala a mano: Qt 6.5+ (base, declarative, svg, tools, wayland), glib2, cmake, ninja, pkg-config y un compilador C++20" >&2
        exit 1
    fi
    if [ "$optional" = 1 ]; then
        packages="$packages $(optional_packages "$family")"
    fi
    echo "instalando dependencias ($family)"
    case "$family" in
        arch) as_root pacman -S --needed --noconfirm $packages ;;
        debian) as_root apt-get install -y $packages ;;
        fedora) as_root dnf install -y $packages ;;
        suse) as_root zypper --non-interactive install $packages ;;
    esac
fi

for tool in cmake pkg-config; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "falta '$tool'; ejecuta ./Scripts/install.sh --deps o mira ./Scripts/install.sh --print-deps" >&2
        exit 1
    }
done

# cache obsoleta
cache="$build_dir/CMakeCache.txt"
if [ -f "$cache" ]; then
    cached_src="$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$cache")"
    if [ "$cached_src" != "$(pwd -P)" ]; then
        echo "la cache de $build_dir viene de otra ruta ($cached_src); se borra" >&2
        rm -rf -- "$build_dir"
    fi
fi

# configuracion
generator=()
if command -v ninja >/dev/null 2>&1; then
    generator=(-G Ninja)
fi

tests=OFF
[ "$check" = 1 ] && tests=ON

cmake -S . -B "$build_dir" "${generator[@]}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$prefix" \
    -DOOZE_FILES_BUILD_TESTS="$tests"

# compilacion
build_args=(--build "$build_dir" --parallel)
[ -n "$jobs" ] && build_args=(--build "$build_dir" --parallel "$jobs")
cmake "${build_args[@]}"

# pruebas
if [ "$check" = 1 ]; then
    if ! QT_QPA_PLATFORM="${QT_QPA_PLATFORM_TESTS:-offscreen}" \
            ctest --test-dir "$build_dir" --output-on-failure; then
        if [ "$strict" = 1 ]; then
            echo "alguna prueba fallo; no se instala (--strict)" >&2
            exit 1
        fi
        echo "alguna prueba fallo; se instala igualmente (usa --strict para detenerte)" >&2
    fi
fi

# instalacion
if [ "$system" = 1 ]; then
    as_root cmake --install "$build_dir"
else
    cmake --install "$build_dir"
fi

# lanzador
binary="$prefix/bin/ooze-files"
desktop="$prefix/share/applications/ooze-files.desktop"
case "$prefix" in
    /usr|/usr/local) ;;
    *)
        if [ -f "$desktop" ]; then
            case "$binary" in
                *[!A-Za-z0-9_./+:@-]*)
                    echo "la ruta del binario tiene caracteres especiales; edita Exec= en $desktop" >&2
                    ;;
                *)
                    sed -i "s|^Exec=ooze-files|Exec=$binary|" "$desktop"
                    ;;
            esac
        fi
        ;;
esac

refresh

if [ "$set_default" = 1 ]; then
    if command -v xdg-mime >/dev/null 2>&1; then
        xdg-mime default ooze-files.desktop inode/directory
    elif command -v gio >/dev/null 2>&1; then
        gio mime inode/directory ooze-files.desktop
    else
        echo "no hay xdg-mime ni gio; edita ~/.config/mimeapps.list a mano" >&2
    fi
fi

if [ "$themes" = 1 ]; then
    ./Scripts/install-themes.sh
fi

case ":$PATH:" in
    *":$prefix/bin:"*) ;;
    *) echo "aviso: $prefix/bin no esta en tu PATH" >&2 ;;
esac

echo "instalado en $prefix (binario: $binary)"
