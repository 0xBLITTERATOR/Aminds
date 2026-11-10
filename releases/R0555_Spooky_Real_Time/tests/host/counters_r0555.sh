#!/usr/bin/env bash
# R0555 Gate 3 (specs/denise_behind_by_the_queue.md section 2, "Longest step"; ADR-0085 D4.7, D4.8, D10.3, RATIFIED by Francesco 2026-11-09):
# the counters on the four titles, the step driver (the board's read), to the golden's field count (Spooky Town 18,500): on the serial
# schedule the longest step's lines M (D4.7: M <= 270 asserted on the acceptance set); on the cores schedule (pthread worker, no injected
# delay) M, the log's row and sample peaks (<= 857 and <= 3,428), the pending marks' peak right after a push (<= 1,031), inline_drains (0),
# den_record_overflow (0). The ROM and the diskettes are read in place by test_counters; only its one-line results are kept.
# Usage: bash counters_r0555.sh <build-dir> <out-file>      exit 0 iff every bound holds
set -u
B="$(cd "${1:?build dir}" && pwd)"; OUT="${2:?out file}"
[ -x "$B/test_cores_counters" ] || { echo "[FAIL] $B/test_cores_counters is missing"; exit 1; }
rc=0; : > "$OUT"
for t in state_of_the_art capricorn_one workbench_13 spooky; do
    case $t in state_of_the_art) n=12800;; capricorn_one) n=12000;; workbench_13) n=6000;; spooky) n=18500;; esac
    for mode in serial cores; do
        line=$("$B/test_cores_counters" "$t" "$n" "$mode" 2>/dev/null | grep '^COUNTERS ') || { echo "[FAIL] $t $mode: the run failed" | tee -a "$OUT"; rc=1; continue; }
        echo "$line" | tee -a "$OUT"
        v() { echo "$line" | sed -n "s/.* $1=\([0-9]*\).*/\1/p"; }
        M=$(v M); R=$(v rows); SM=$(v smp); MK=$(v marks); IN=$(v inline); OV=$(v overflow)
        if [ "$t" != spooky ] && [ "$M" -gt 270 ]; then echo "  [FAIL] $t $mode: the longest step $M lines > 270 (D4.7's premise): STOP" | tee -a "$OUT"; rc=1; fi
        if [ "$mode" = cores ]; then
            [ "$R" -le 857 ] && [ "$SM" -le 3428 ] && [ "$MK" -le 1031 ] && [ "$IN" -eq 0 ] && [ "$OV" -eq 0 ] \
                && echo "  [PASS] $t cores: rows $R <= 857, samples $SM <= 3,428, marks $MK <= 1,031, inline_drains 0, overflow 0" | tee -a "$OUT" \
                || { echo "  [FAIL] $t cores: a bound of D4.7/D4.8 exceeded (rows $R, samples $SM, marks $MK, inline $IN, overflow $OV): STOP" | tee -a "$OUT"; rc=1; }
        fi
    done
done
[ "$rc" = 0 ] && echo "COUNTERS R0555: every bound holds" | tee -a "$OUT" || echo "COUNTERS R0555: FAIL" | tee -a "$OUT"
exit $rc
