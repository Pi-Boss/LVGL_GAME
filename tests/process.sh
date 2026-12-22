#!/bin/bash
set -eu
player=$1
rom=$2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
expect(){
 local rc=0 want=$1
 shift
 "$player" "$@" || rc=$?
 [[ "$rc" == "$want" ]]
}
expect 2 --device /dev/null --display auto
expect 2 --device /dev/null --display drm
expect 2 --device /dev/null --display fb
expect 3 --display headless --mute --rom "$tmp/missing.gbc"
expect 1 --display headless --rotation 45
expect 0 --display headless --mute --no-touch --fullscreen --show-fps --frames 3 --size 480x272 --shot "$tmp/empty.ppm"
test -s "$tmp/empty.ppm"
args=(--display headless --rom "$rom" --saves "$tmp/saves" --size 480x272 --pcm null)
"$player" "${args[@]}" &
pid=$!
for i in {1..50};do [[ -f "$tmp/saves/recent" ]] && break; sleep .04;done
sleep .45
kill -TERM "$pid"
wait "$pid"
test -s "$tmp"/saves/*/clock.rtc
test -s "$tmp"/saves/*/battery.sav
cp "$tmp"/saves/*/battery.sav "$tmp/original"
"$player" "${args[@]}" --mute &
pid=$!
sleep .3
kill -KILL "$pid"
wait "$pid" || test $? -eq 137
cmp "$tmp/original" "$tmp"/saves/*/battery.sav
expect 0 "${args[@]}" --frames 22 --speed 4
