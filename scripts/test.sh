#!/bin/sh
# Checks pixellab.lua against the installed plugin. Costs no generations and uses a copy of
# the Aseprite settings, because the plugin rewrites its settings whenever Aseprite exits.
here=$(cd "$(dirname "$0")" && pwd)
if [ -n "$APPDATA" ]; then           # Windows, in Git Bash
  config=$(cygpath -u "$APPDATA")/Aseprite
  ase=${ASEPRITE:-/d/SteamLibrary/steamapps/common/Aseprite/Aseprite.exe}
  native() { cygpath -m "$1"; }
else
  config=$HOME/.config/aseprite
  ase=${ASEPRITE:-$HOME/.steam/steam/steamapps/common/Aseprite/aseprite}
  native() { echo "$1"; }
fi
if [ ! -d "$config/extensions/pixellab" ]; then
  echo "FAIL the PixelLab plugin isn't installed: no $config/extensions/pixellab"; exit 1
fi
tmp=$(mktemp -d) || exit 1          # private: the copy holds the PixelLab key
trap 'rm -rf "$tmp"' EXIT INT TERM
# Only PixelLab is copied, so that no other extension starts.
mkdir -p "$tmp/user/extensions" "$tmp/out" && cp -a "$config/extensions/pixellab" "$tmp/user/extensions/" || exit 1
if [ -f "$config/aseprite.ini" ]; then cp -a "$config/aseprite.ini" "$tmp/user/" || exit 1; fi
ASEPRITE_USER_FOLDER="$(native "$tmp/user")" timeout 60 "$ase" -b --script-param here="$(native "$here")" \
  --script-param tmp="$(native "$tmp/out")" --script "$(native "$here/test.lua")" 2>&1 | grep -v '^[^ ]*handle-pose.lua:' | tee "$tmp/log"
grep -q ' checks, 0 failed' "$tmp/log"
