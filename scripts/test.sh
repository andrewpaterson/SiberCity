#!/bin/sh
# Checks pixellab.lua against the installed plugin. Costs no generations and uses a copy of
# the Aseprite settings, because the plugin rewrites its settings whenever Aseprite exits.
here=$(cd "$(dirname "$0")" && pwd)
ase=${ASEPRITE:-$HOME/.steam/steam/steamapps/common/Aseprite/aseprite}
tmp=$(mktemp -d) || exit 1          # private: the copy holds the PixelLab key
trap 'rm -rf "$tmp"' EXIT INT TERM
mkdir "$tmp/user" "$tmp/out" && cp -a "$HOME/.config/aseprite/." "$tmp/user/" || exit 1
ASEPRITE_USER_FOLDER="$tmp/user" timeout 60 "$ase" -b --script-param here="$here" \
  --script-param tmp="$tmp/out" --script "$here/test.lua" 2>&1 | grep -v '^[^ ]*handle-pose.lua:' | tee "$tmp/log"
grep -q ' checks, 0 failed' "$tmp/log"
