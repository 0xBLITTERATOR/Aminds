#!/usr/bin/env bash
# R0528 (specification 7.6): the host cost of the log, as Gate 0's X3 measured it - user CPU seconds of the new-machine exporter, the tree before
# the change against the changed tree, two titles at 2,000 fields, four rounds interleaved.
#   usage: timeit.sh <base-exporter> <changed-exporter>      Expected 0-0.9 %; above 2 % is a finding (the host is a generic aarch64 VM, not a Cortex-A72).
set -u
BX="$1"; NX="$2"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
T=$(mktemp); trap 'rm -f "$T"' EXIT
run() { # title adf n variant exporter
  /usr/bin/time -f "%U" -o "$T" "$5" --rom "$ROM" --adf "$F/$2" --fields "$3" --title "$1" --commit s --out /dev/null 2>/dev/null; echo "$1 $4 $(cat "$T")"; }
for round in 1 2 3 4; do
  run capricorn_one "Capricorn One (Cydonia).adf" 2000 base "$BX"; run capricorn_one "Capricorn One (Cydonia).adf" 2000 new "$NX"
  run state_of_the_art "State of the Art (Spaceballs).adf" 2000 base "$BX"; run state_of_the_art "State of the Art (Spaceballs).adf" 2000 new "$NX"
done | python3 -c '
import sys, collections
d = collections.defaultdict(lambda: collections.defaultdict(list))
for l in sys.stdin:
    t, v, s = l.split(); d[t][v].append(float(s))
for t in sorted(d):
    b, n = d[t]["base"], d[t]["new"]
    mb, mn = sum(b) / len(b), sum(n) / len(n)
    print("%s: base %.3f s (min %.3f max %.3f), changed %.3f s (min %.3f max %.3f): %+.2f %% of the mean, %+.2f %% of the minimum" % (t, mb, min(b), max(b), mn, min(n), max(n), 100 * (mn / mb - 1), 100 * (min(n) / min(b) - 1)))
'
