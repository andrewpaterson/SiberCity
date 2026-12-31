#!/bin/bash
# sums.sh BUILD SCOOTERS AMBULANCES SEEDS...: the averages of what both.sh ran with those
p=$1; n=$2; a=$3; shift 3

python3 - $p $n $a "$@" <<'P'
import re,sys
p,n,a=sys.argv[1:4]; R=[]
for s in sys.argv[4:]:
    t=open(f"{p}/TrafficStress/m-{n}-{a}-{s}.txt").read()
    m=re.search(r"touch (\d+) \| scooters: (\d+) trips, (\d+) ticks each, ([\d.]+) km/h, stand ([\d.]+)%, weaving ([\d.]+)%, longest stand (\d+).*others ([\d.]+) km/h, stand ([\d.]+)%, longest (\d+) \| ambulances (\d+), (\d+)",t)
    if not m: print("no result",s,t[-100:]); continue
    R.append([float(x) for x in m.groups()])
k=len(R)
if not k: sys.exit(1)
av=lambda i:sum(r[i] for r in R)/k
print(f"{p.rstrip(chr(47)).split(chr(47))[-1]} N={n} amb={a} cities={k}: touch {int(sum(r[0] for r in R))} in {sum(r[0]>0 for r in R)} | scooters {av(3):.2f} km/h stand {av(4):.1f}% trip {sum(r[1]*r[2] for r in R)/max(1,sum(r[1] for r in R)):.0f} longest {max(r[6] for r in R):.0f} | others {av(7):.2f} km/h stand {av(8):.1f}% longest {max(r[9] for r in R):.0f} | amb trip {sum(r[10]*r[11] for r in R)/max(1,sum(r[10] for r in R)):.0f} n {sum(r[10] for r in R):.0f}")
P
