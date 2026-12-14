#!/usr/bin/env bash
# R0591 Gate 3 - THE BOARD-FLAGS (LTO) BENCHMARK, as R0586's record 29.1 (b) measured it (that instrument was scratch and was not kept; this is its recreation, kept):
# R0584's runner (releases/R0584_Games_Campaign_Corrections/tools/bench_bus_r0584.c) and the machine's sources compiled as ONE program with the board's own optimisation
# flags (src/hal/rpi4/CMakeLists.txt:76-77: -O3 -mcpu=cortex-a72 -flto), host gcc, the NEON kernels as the shipped default (AM_SIMD_NEON=1). base = a `git archive` of e884ae3e,
# candidate = this tree. Alternating, taskset -c 3, to be run under flock -x .timing.lock by the caller. Per title N rounds: median of host ms, ratio of medians, median of per-pair ratios.
# Usage: bench_lto_r0591.sh <base-src-dir> <cand-src-dir> <out-dir> [rounds]
set -u
BS="$(cd "${1:?base src}" && pwd)"; CS="$(cd "${2:?cand src}" && pwd)"; mkdir -p "${3:?out}"; O="$(cd "$3" && pwd)"; N="${4:-5}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; RUN="$HERE/../../../R0584_Games_Campaign_Corrections/tools/bench_bus_r0584.c"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
SRCS="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
for v in base cand; do
    d="$BS"; [ "$v" = cand ] && d="$CS"
    files=""; for s in $SRCS; do files="$files $d/src/machine/$s.c"; done
    gcc -std=gnu17 -O3 -mcpu=cortex-a72 -flto -DNDEBUG -DAM_SIMD_NEON=1 -I "$d/include" "$RUN" $files "$d/src/machine/am_den_neon.S" "$d/src/machine/am_pa_neon.S" -lm -o "$O/lto_$v" 2> "$O/lto_$v.build.log" \
        || { echo "[FAIL] cannot build lto_$v: $(head -3 "$O/lto_$v.build.log")"; exit 2; }
done
for t in "wb13:Wb13_1.adf:2000" "spooky:spooky_town_fixed.adf:6000" "sota:State of the Art (Spaceballs).adf:2500"; do
    name="${t%%:*}"; rest="${t#*:}"; adf="${rest%:*}"; fields="${rest##*:}"
    : > "$O/$name.pairs"
    for i in $(seq 1 "$N"); do
        for v in base cand; do
            taskset -c 3 "$O/lto_$v" "$ROM" "$F/$adf" "$fields" 250 > "$O/$name.$v.$i.out" 2>&1
        done
        a=$(awk '/^TOTAL/ { for (k = 1; k <= NF; k++) if ($k == "host_ms") print $(k+1) }' "$O/$name.base.$i.out"); b=$(awk '/^TOTAL/ { for (k = 1; k <= NF; k++) if ($k == "host_ms") print $(k+1) }' "$O/$name.cand.$i.out")
        echo "$a $b" >> "$O/$name.pairs"
    done
    awk -v nm="$name" -v ad="$adf" -v fl="$fields" -v n="$N" '{ a[NR]=$1; b[NR]=$2; r[NR]=$2/$1 }
      function med(x, m,  i, j, t, c) { for (i=1;i<=m;i++) c[i]=x[i]; for (i=1;i<=m;i++) for (j=i+1;j<=m;j++) if (c[j]<c[i]) { t=c[i]; c[i]=c[j]; c[j]=t } return c[int((m+1)/2)] }
      END { ma=med(a,NR); mb=med(b,NR); mr=med(r,NR); printf "%s (%s, %d fields, %d rounds, LTO board flags): base med %.1f  candidate med %.1f  ratio-of-medians %+.2f %%  pair-ratio-median %+.2f %%\n", nm, ad, fl, n, ma, mb, (mb/ma-1)*100, (mr-1)*100 }' "$O/$name.pairs"
    da=$(grep ^TOTAL "$O/$name.base.1.out" | sed "s/.*steps/steps/;s/ trace.*//"); db=$(grep ^TOTAL "$O/$name.cand.1.out" | sed "s/.*steps/steps/;s/ trace.*//")
    [ "$da" = "$db" ] && echo "  digests EQUAL [$da]" || echo "  digests DIFFER [$da] [$db]"
done
