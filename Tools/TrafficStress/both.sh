#!/bin/bash
# both.sh BUILD...: stress in 24 cities at four settings, for each build, and what came of it.  JOBS is how many at once.
export STUCK=1; H=$(cd "$(dirname "$0")" && pwd); S=$(seq 1 24); r=0
for b in "$@"; do rm -f "$b"/TrafficStress/m-*.txt; for c in "120 3" "120 0" "20 3" "20 0"; do for s in $S; do echo $s $c $b; done; done; done | xargs -P ${JOBS:-18} -L1 sh -c 'timeout 240 "$3/TrafficStress/stress" $0 12000 $1 $2 > "$3/TrafficStress/m-$1-$2-$0.txt" 2>&1 </dev/null' || r=1
for b in "$@"; do for c in "20 0" "20 3" "120 0" "120 3"; do "$H/sums.sh" "$b" $c $S || r=1; done; done
for b in "$@"; do echo "$(basename "$b") touches by kinds:"; grep -h '^  touch' "$b"/TrafficStress/m-*.txt | sed -E 's/^  touch t[0-9]+ ([a-z ]+) [0-9]+\(.*off[0-9]\) ([a-z ]+) [0-9]+\(.*/\1 - \2/' | sort | uniq -c | sort -rn | head -8; done; exit $r
