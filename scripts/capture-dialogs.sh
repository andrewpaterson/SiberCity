#!/bin/sh
# Saves a picture of each dialog Aseprite has open, to read plugin errors that Lua can't see:
# capture-dialogs.sh <folder>. Leaves out the main window, the Preview and the Claude panel.
out=${1:?usage: capture-dialogs.sh <folder>}
mkdir -p "$out" || exit 1
xwininfo -root -tree | grep '("aseprite" "Aseprite")' \
  | grep -v -e ' - Aseprite v' -e '"Preview":' -e '"Claude":' -e '"Claude Bridge Details":' \
  | while read -r id rest; do
      import -silent -window "$id" "$out/dialog-$id.png" && echo "$out/dialog-$id.png  $rest"
    done
