#!/usr/bin/env bash
# Usage: scripts/package.sh [build-directory] [platform-label]
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-build}
platform=${2:-$(uname -m)}
if [[ ! $platform =~ ^[a-zA-Z0-9][a-zA-Z0-9_.-]*$ || $platform == source ]]; then
    echo "Invalid platform name" >&2
    exit 1
fi
name="LVGLGAME-linux-$platform"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p dist
cmake --install "$build" --strip --prefix "$tmp/$name"

# Source releases contain only committed files. Never archive the working directory.
if [[ -d .git || -f .git ]]; then
    git archive --prefix=LVGLGAME/ --format=tar.gz HEAD > "$tmp/LVGLGAME-source.tar.gz"
    mv "$tmp/LVGLGAME-source.tar.gz" dist/
    git archive HEAD README.md docs | tar -xf - -C "$tmp/$name"
fi
tar -C "$tmp" -czf "dist/$name.tar.gz" "$name"
(cd dist && sha256sum LVGLGAME-*.tar.gz > SHA256SUMS)
