#!/bin/bash
# step.sh BUILD: builds SiberCityLib and stress as they are now, then both.sh.
cmake --build "$1" --target SiberCityLib -j 14 < /dev/null > "$1/lib.log" 2>&1 || { grep -E 'error' "$1/lib.log" | head -20; exit 1; }
grep -E 'warning' "$1/lib.log" | head
H=$(cd "$(dirname "$0")" && pwd); "$H/build.sh" "$1" stress && "$H/both.sh" "$1"
