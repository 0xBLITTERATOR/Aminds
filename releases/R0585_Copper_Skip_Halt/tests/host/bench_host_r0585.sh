#!/usr/bin/env bash
# R0585 Gate 3 - THE HOST BENCHMARK (the +3 % rule, R0563 C-10): the adapted copy of releases/R0545_Bus_CIA_Research/tools/bench_bus.c, releases/R0584_Games_Campaign_Corrections/tools/bench_bus_r0584.c (lean runner, the board's shipped posture, no hashing) built
# against the BASE machine library (a `git archive` of 89ae7f9e: R0584's tip, before any R0585 code) and the CANDIDATE's, same compiler flags, alternating runs, pinned to one core, under the timing lock by the caller.
# Per title: N runs each (default 7, the median taken of the total host milliseconds); the digest of the last window must be equal (the same simulation). Prints the medians and the ratio.
# Usage: bench_host_r0585.sh <base-libdir-with-libaminds_machine.a+include> <cand-libdir> <out-dir> [runs]    (each libdir: <dir>/libaminds_machine.a, <dir>/include)
set -u
BASE="$(cd "${1:?base dir}" && pwd)"; CAND="$(cd "${2:?candidate dir}" && pwd)"; mkdir -p "${3:?out}"; O="$(cd "$3" && pwd)"; N="${4:-7}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
SRC="$HERE/../../../R0584_Games_Campaign_Corrections/tools/bench_bus_r0584.c"   # Gate 3 11b: moved out of tests/ (R0561 check_cia_lazy_structure.sh (a) scans tests/ for chipset CIA field reads)
for v in base cand; do
    d="$BASE"; [ "$v" = cand ] && d="$CAND"
    gcc -std=gnu17 -O2 -DNDEBUG -I "$d/include" "$SRC" "$d/libaminds_machine.a" -lm -o "$O/bench_$v" || { echo "[FAIL] cannot build bench_$v"; exit 2; }
done
rc=0
for t in "wb13:Wb13_1.adf:2000" "spooky:spooky_town_fixed.adf:6000" "sota:State of the Art (Spaceballs).adf:2500"; do
    name="${t%%:*}"; rest="${t#*:}"; adf="${rest%:*}"; fields="${rest##*:}"
    for v in base cand; do : > "$O/$name.$v.ms"; done
    for i in $(seq 1 "$N"); do
        for v in base cand; do
            taskset -c 3 "$O/bench_$v" "$ROM" "$F/$adf" "$fields" 250 > "$O/$name.$v.$i.out" 2>&1
            awk '/^TOTAL/ { for (k = 1; k <= NF; k++) if ($k == "host_ms") print $(k+1) }' "$O/$name.$v.$i.out" >> "$O/$name.$v.ms"
        done
    done
    mb=$(sort -n "$O/$name.base.ms" | awk '{a[NR]=$1} END {print a[int((NR+1)/2)]}'); mc=$(sort -n "$O/$name.cand.ms" | awk '{a[NR]=$1} END {print a[int((NR+1)/2)]}')
    db=$(grep ^TOTAL "$O/$name.base.1.out" | sed "s/.*steps/steps/;s/ trace.*//"); dc=$(grep ^TOTAL "$O/$name.cand.1.out" | sed "s/.*steps/steps/;s/ trace.*//")
    echo "$name ($adf, $fields fields, $N runs each, median of total ms): base $mb  candidate $mc  ratio $(awk -v a="$mb" -v b="$mc" 'BEGIN { printf "%.4f", b / a }')  (+$(awk -v a="$mb" -v b="$mc" 'BEGIN { printf "%.2f", (b / a - 1) * 100 }') %)  digests: [$db] [$dc]"
done
