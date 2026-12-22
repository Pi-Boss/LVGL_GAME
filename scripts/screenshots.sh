#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
b=${BUILD_DIR:-build}/tests
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for dim in 480x272 640x480 800x480 1024x600 1280x720 1920x1080 272x480 480x800 600x1024 720x1280 1080x1920 480x480;do
 "$b/screens" "$b/roms" "$tmp/saves" "${dim%x*}" "${dim#*x}" "$tmp"
 for page in library game pause slots settings empty pressed;do
 ffmpeg -nostdin -loglevel error -y -i "$tmp/$page.ppm" -compression_level 9 "docs/screenshots/$dim-$page.png"
 done
done
