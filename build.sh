#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

args=()
dir=build
type=Release
while (($#)); do
    case "$1" in
        --toolchain)
            shift
            : "${1:?--toolchain requires a CMake file}"
            dir=build-$(basename "$1" .cmake)
            args+=("-DCMAKE_TOOLCHAIN_FILE=$(realpath "$1")")
            ;;
        --debug) type=Debug ;;
        *) args+=("$1") ;;
    esac
    shift
done
dir=${BUILD_DIR:-$dir}
cmake -S . -B "$dir" -DCMAKE_BUILD_TYPE="$type" "${args[@]}"
cmake --build "$dir" --parallel "${JOBS:-8}"
if [[ $dir == build ]]; then
    ln -sfn build/lvglgame lvglgame
fi
