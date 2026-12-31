#!/bin/bash
# build.sh BUILD [PROGRAMS...]: stress, day and film, or those of them that are named, into BUILD/TrafficStress.
# BUILD is a build folder of TestSiberCityLib's.  Its libraries are linked and its options are used.
H=$(cd "$(dirname "$0")" && pwd); T=$(cd "$H/../../Tests/TestSiberCityLib/TestSiberCityLib" && pwd)
[ -f "$1/compile_commands.json" ] || { echo "build.sh BUILD [PROGRAMS...]: no compile_commands.json in '$1'" >&2; exit 1; }
B=$(cd "$1" && pwd); shift
F=$(python3 - "$B" <<'P'
import json,shlex,sys
for e in json.load(open(sys.argv[1]+"/compile_commands.json")):
    if e["file"].endswith("TestCityHelpers.cpp"):
        a=shlex.split(e["command"]); print(" ".join(x for x in a[1:a.index("-o")] if x!="-c")); break
P
)
[ -n "$F" ] || { echo "build.sh: '$B' doesn't build TestCityHelpers.cpp" >&2; exit 1; }
L="$B/libSiberCityLib.a $B/libProceduralLib.a $B/libSupportLib.a $B/libStandardLib.a $B/libThreadLib.a $B/libTestLib.a $B/libBaseLib.a"
mkdir -p "$B/TrafficStress"; [ $# -gt 0 ] || set -- stress day film
# One at a time and on four processors, as each is optimised whole when it's linked.
r=0; for p in "$@"; do nice -n 15 taskset -c 0-3 g++ $F -flto=4 -I"$T" -w "$H/$p.cpp" "$T/TestCityHelpers.cpp" -o "$B/TrafficStress/$p" -Wl,--start-group $L -Wl,--end-group -lpthread -lX11 || r=1; done; exit $r
