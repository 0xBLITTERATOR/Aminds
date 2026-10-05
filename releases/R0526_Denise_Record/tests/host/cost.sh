#!/bin/bash
# R0526 cost (specs/denise_record.md Sec 7, "cost"; Release Document, evidence plan): the host cost of
# the change against HEAD - Capricorn One, the first FIELDS fields (default 1,500), ALTERNATING PAIRS
# (baseline then candidate, then baseline then candidate ... as R0521's indicative cost did), the same
# exporter command on both, outputs to /dev/null-equivalent files. The baseline is the exporter of a
# build of HEAD (b0e17550's tree: build-r0529/refexport_new, or any other binary named); the candidate
# is the exporter of the tree under test. Reports every run, the means, the spread (max-min over the mean)
# and the per-line figure. A result outside +-1 % of the baseline halts the freeze for an investigation
# (a finding recorded, not a correctness criterion; Gate 4's rule). The figures are the contended
# development host's; the board's is R-DN6's and is not claimed.
# Usage: cost.sh <baseline-refexport> <candidate-refexport> <repo-root> [pairs] [fields]
set -u
BASE="$1"; CAND="$2"; ROOT="$(cd "$3" && pwd)"; PAIRS="${4:-4}"; FIELDS="${5:-1500}"
ROM="${R0526_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
ADF="${R0526_FLOPPY:-/home/francesco/Amiga_Floppy}/Capricorn One (Cydonia).adf"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
run_ms() {   # binary -> "wall_ms cpu_ms" (user+system CPU of the exporter process: less sensitive to scheduling than the wall clock)
    local o
    rm -f "$TMP/t"
    /usr/bin/time -o "$TMP/t" -f "%e %U %S" "$1" --rom "$ROM" --adf "$ADF" --fields "$FIELDS" --stages "$ROOT/golden/capricorn_one/stages.txt" --title capricorn_one \
        --out "$TMP/m" --rows "$TMP/r" --barriers "$TMP/b" > /dev/null 2>&1
    o=$(tail -1 "$TMP/t" 2>/dev/null)
    echo "$o" | LC_ALL=C awk 'NF == 3 { printf "%d %d\n", $1 * 1000 + 0.5, ($2 + $3) * 1000 + 0.5; ok = 1 } END { if (!ok) print "-1 -1" }'
}
echo "load average at start: $(cut -d' ' -f1-3 /proc/loadavg); $PAIRS alternating pairs of $FIELDS fields (Capricorn One); wall and CPU (user+system) milliseconds"
bw=(); cw=(); bc=(); cc_=()
for i in $(seq 1 "$PAIRS"); do
    read -r bwi bci <<<"$(run_ms "$BASE")"; read -r cwi cci <<<"$(run_ms "$CAND")"
    bw+=("$bwi"); bc+=("$bci"); cw+=("$cwi"); cc_+=("$cci")
    echo "pair $i: baseline wall ${bwi} cpu ${bci}; candidate wall ${cwi} cpu ${cci}   (load $(cut -d' ' -f1 /proc/loadavg))"
done
report() {   # label baseline-values candidate-values
    LC_ALL=C awk -v lab="$1" -v fields="$FIELDS" -v b="$2" -v c="$3" 'BEGIN {
        nb = split(b, B, " "); nc = split(c, C, " ");
        sb = 0; sc = 0; minb = 1e18; maxb = 0; minc = 1e18; maxc = 0;
        for (i = 1; i <= nb; i++) { sb += B[i]; if (B[i] < minb) minb = B[i]; if (B[i] > maxb) maxb = B[i]; }
        for (i = 1; i <= nc; i++) { sc += C[i]; if (C[i] < minc) minc = C[i]; if (C[i] > maxc) maxc = C[i]; }
        mb = sb / nb; mc = sc / nc; lines = fields * 312.5;
        printf "%s: baseline mean %.1f ms (spread %.2f %%), candidate mean %.1f ms (spread %.2f %%); difference %+.2f %% (%+.1f ms = %+.2f us per line over %d lines)\n", lab, mb, 100 * (maxb - minb) / mb, mc, 100 * (maxc - minc) / mc, 100 * (mc - mb) / mb, mc - mb, 1000 * (mc - mb) / lines, lines;
        d = 100 * (mc - mb) / mb; if (d < 0) d = -d;
        if (d > 1.0) printf "%s: OUTSIDE +-1 %% - halts the freeze for an investigation (a finding recorded, not a correctness criterion); on a contended host read the spreads first\n", lab; else printf "%s: within +-1 %% of the baseline\n", lab;
    }'
}
report "wall" "${bw[*]}" "${cw[*]}"
report "cpu " "${bc[*]}" "${cc_[*]}"
exit 0
