#!/bin/sh
# Waits for a run started with PL.run to finish: wait.sh <run.marker> [seconds, default 110]
# Returns as soon as the marker file appears and removes it. Exit 1: not finished yet.
marker=$1; limit=${2:-110}
case "$marker" in */pixellab-run-*.png|*\\pixellab-run-*.png) ;; *) echo "usage: wait.sh <run.marker> [seconds]" >&2; exit 2;; esac
i=0
while [ $i -lt $((limit * 2)) ]; do
  if [ -s "$marker" ]; then rm -f -- "$marker"; echo "finished after about $((i / 2)) s"; exit 0; fi
  sleep 0.5; i=$((i + 1))
done
echo "not finished after $limit s"; exit 1
