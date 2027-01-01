#!/bin/bash
# build.sh BUILD: drawtime, into BUILD/DrawingChecks.
# BUILD is a build folder of MakeCity's.  Its libraries are linked and its options are used.
H=$(cd "$(dirname "$0")" && pwd)
[ -f "$1/compile_commands.json" ] || { echo "build.sh BUILD: no compile_commands.json in '$1'" >&2; exit 1; }
B=$(cd "$1" && pwd)
F=$(python3 - "$B" <<'P'
import json,shlex,sys
for e in json.load(open(sys.argv[1]+"/compile_commands.json")):
    if e["file"].endswith("/MakeCity.cpp"):
        a=shlex.split(e["command"]); a=a[1:] if a[0].endswith("ccache") else a; print(" ".join(x for x in a[1:a.index("-o")] if x!="-c")); break
P
)
[ -n "$F" ] || { echo "build.sh: '$B' doesn't build MakeCity.cpp" >&2; exit 1; }
mkdir -p "$B/DrawingChecks"
# On four processors, as it's optimised whole when it's linked.
nice -n 15 taskset -c 0-3 g++ $F -flto=4 -w "$H/drawtime.cpp" -o "$B/DrawingChecks/drawtime" -Wl,--start-group "$B"/lib{SiberCity,Procedural,Support,Standard,Thread,Base}Lib.a -Wl,--end-group -lpthread -lX11
