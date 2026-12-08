#!/usr/bin/env bash
set -euo pipefail

build_only=false
build=true
slot=""
xnb_args=()
usage() {
    printf 'Uso: %s [--build-only] [--no-build] [--slot 1..8] [--xnbcli ruta] [manifest.json]\n' "$0" >&2
    exit 2
}

while [[ ${1:-} == --* ]]; do
    case "$1" in
        --build-only) build_only=true; shift ;;
        --no-build) build=false; shift ;;
        --slot)
            [[ ${2:-} =~ ^[1-8]$ ]] || usage
            slot="$2"; shift 2 ;;
        --xnbcli)
            [[ -n ${2:-} ]] || usage
            xnb_args=(--xnbcli "$(realpath -e -- "$2")")
            shift 2 ;;
        *) usage ;;
    esac
done
(( $# <= 1 )) || usage
manifest=""
if (( $# == 1 )); then
    manifest="$(realpath -e -- "$1")"
elif [[ -n $slot || ${#xnb_args[@]} -gt 0 ]]; then
    usage
fi
cd "$(dirname "$0")"

# A configured external campaign must be available; never silently boot CC0.
if [[ -z $manifest && ! -r build-fixed/game/jumpkinglet.pack && ! -r build-fixed/game/ledge.pack && -e build-fixed/game/data/default-campaign.txt ]]; then
    configured="$(head -c 1 build-fixed/game/data/default-campaign.txt)"
    if [[ ! $configured =~ ^[1-8]$ || ! -s build-fixed/game/data/campaign-$configured.pack ]]; then
        echo 'ERROR: campana externa configurada ausente o invalida. No se inicia la demo.' >&2
        exit 1
    fi
fi

export PSPDEV="${PSPDEV:-$HOME/pspdev}"
export PATH="$PSPDEV/bin:$PATH"

if "$build"; then
    psp-cmake -S . -B build-fixed -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build-fixed --parallel 8 --target JumpKinglet
fi
eboot="$PWD/build-fixed/game/EBOOT.PBP"
if [[ -d ${eboot%/*}/data/xmb13 ]]; then
    python3 tools/pbp_presentation13.py "$eboot" "${eboot%/*}/data/xmb13"
fi
python3 tools/pbp_info.py "$eboot"
if [[ -n $manifest ]]; then
    pack="${eboot%/*}/jumpkinglet.pack"
    if [[ -n $slot ]]; then
        mkdir -p "${eboot%/*}/data"
        pack="${eboot%/*}/data/campaign-$slot.pack"
    fi
    python3 tools/pack_assets.py "$manifest" "$pack" "${xnb_args[@]}"
fi
if [[ -r ${eboot%/*}/jumpkinglet.pack ]]; then
    printf 'Datos de arranque: %s\n' "${eboot%/*}/jumpkinglet.pack"
elif [[ -r ${eboot%/*}/ledge.pack ]]; then
    printf 'Datos de arranque: %s\n' "${eboot%/*}/ledge.pack"
elif [[ -r ${eboot%/*}/data/default-campaign.txt ]]; then
    printf 'Datos de arranque: campana externa slot %s\n' "$(head -c 1 "${eboot%/*}/data/default-campaign.txt")"
else
    printf 'Datos de arranque: campana CC0 integrada\n'
fi
if "$build_only"; then
    exit 0
fi

windows_emulator='/mnt/c/Program Files/PPSSPP/PPSSPPWindows64.exe'
emulator="${PPSSPP:-}"
if [[ -z $emulator ]]; then
    if [[ -x $windows_emulator ]]; then
        emulator="$windows_emulator"
    elif ! emulator="$(command -v PPSSPPSDL || command -v ppsspp)"; then
        printf 'PPSSPP no encontrado. EBOOT para abrir manualmente: %s\n' "$eboot" >&2
        exit 127
    fi
fi
launch_path="$eboot"
if [[ ${emulator,,} == *.exe ]]; then
    launch_path="$(wslpath -w "$eboot")"
fi
printf 'PPSSPP: %s\nArgumento: %s\n' "$emulator" "$launch_path"
if "$emulator" "$launch_path"; then
    exit 0
else
    status=$?
fi
printf 'PPSSPP devolvio %d. Si WSL bloqueo el inicio, abre PPSSPP desde Windows y carga el argumento indicado.\n' "$status" >&2
exit "$status"
