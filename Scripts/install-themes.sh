#!/usr/bin/env bash
# install-themes.sh
set -euo pipefail

# raiz
cd "$(dirname "$(readlink -f "$0")")/.."
source_dir="$PWD/themes"

# argumentos
config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
target="$config_home/ooze-files/themes"
mode=copy
action=install
names=()

usage() {
    cat <<USAGE
Uso: ./Scripts/install-themes.sh [opciones] [tema ...]

  sin temas        instala todos los de themes/
  tema ...         instala solo esos (por ejemplo: nord dracula)
  --list           muestra los temas disponibles y termina
  --link           enlaza los archivos en vez de copiarlos (util al desarrollar)
  --remove         borra de la carpeta de temas los indicados (o todos los incluidos)
  --dest RUTA      carpeta de destino (por defecto $target)
  -h, --help       muestra esta ayuda

Despues de instalar: Ajustes > Apariencia > Paleta.
USAGE
}

while [ $# -gt 0 ]; do
    case "$1" in
        --list) action=list ;;
        --link) mode="link" ;;
        --remove) action=remove ;;
        --dest) shift; target="${1:?falta la ruta de destino}" ;;
        -h|--help) usage; exit 0 ;;
        -*) echo "opcion desconocida: $1" >&2; usage >&2; exit 2 ;;
        *) names+=("${1%.json}") ;;
    esac
    shift
done

# disponibles
available=()
for file in "$source_dir"/*.json; do
    [ -e "$file" ] || continue
    available+=("$(basename "$file" .json)")
done

if [ "${#available[@]}" = 0 ]; then
    echo "no hay temas en $source_dir" >&2
    exit 1
fi

theme_name() {
    sed -n 's/^  "name": "\(.*\)",$/\1/p' "$source_dir/$1.json" | head -n 1
}

if [ "$action" = list ]; then
    for id in "${available[@]}"; do
        printf '%-18s %s\n' "$id" "$(theme_name "$id")"
    done
    exit 0
fi

[ "${#names[@]}" -gt 0 ] || names=("${available[@]}")

for id in "${names[@]}"; do
    if [ ! -f "$source_dir/$id.json" ]; then
        echo "no existe el tema '$id'; mira ./Scripts/install-themes.sh --list" >&2
        exit 1
    fi
done

# eliminacion
if [ "$action" = remove ]; then
    for id in "${names[@]}"; do
        rm -f -- "$target/$id.json"
        echo "quitado: $id"
    done
    exit 0
fi

# instalacion
mkdir -p "$target"
for id in "${names[@]}"; do
    if [ "$mode" = link ]; then
        ln -sf -- "$source_dir/$id.json" "$target/$id.json"
    else
        rm -f -- "$target/$id.json"
        cp -- "$source_dir/$id.json" "$target/$id.json"
    fi
    echo "instalado: $id ($(theme_name "$id"))"
done

echo "carpeta: $target"
echo "elige el tema en Ajustes > Apariencia > Paleta"
