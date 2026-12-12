#!/usr/bin/env bash
# R0586 Gate 3 - THE 37-TITLE REGRESSION DRIVER (spec section 10; R0585's driver, read, not edited): inputs/jobs_r0586.txt (R0585's 35 jobs plus
# King's Quest I and RoboCop 3: name, diskette, fields, script or -, format raw|spec/-), one title at a time through regress_title_r0586.sh (two emulator processes
# at once), one result line per title appended to <results-file>. A title already in the file is skipped (restartable). Disk guard: waits while under 3 GiB free.
# The counting build (R0586_COUNT) runs on every title unless COUNT_TITLES is set. King's Quest I and RoboCop 3 keep a frame every 250 fields from the corrected
# machine and from the base in <runs-dir>/<title>/frames and base_frames (scratch, never committed).
# Usage: R0586_BASE=<dir> [R0586_COUNT=<dir>] [COUNT_TITLES="a b"] regress_all_r0586.sh <build-dir> <runs-dir> <results-file> [title ...]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
B="${1:?build dir}"; RUNS="${2:?runs dir}"; RES="${3:?results file}"; shift 3
ONLY=" $* "
COUNT_TITLES="${COUNT_TITLES:-ALL}"
touch "$RES"
while IFS=$'\t' read -r n adf N sc fmt; do
    [ -n "$n" ] || continue
    [ "$ONLY" = "  " ] || case "$ONLY" in *" $n "*) ;; *) continue;; esac
    grep -q "^$n " "$RES" && continue
    while [ "$(df --output=avail -k /home/francesco/aminds-build | tail -1)" -lt 3145728 ]; do echo "disk under 3 GiB, waiting" >&2; sleep 60; done
    ev=0; case "$n" in kings_quest_1|robocop_3) ev=250;; esac
    case " $COUNT_TITLES " in " ALL "|*" $n "*) cnt="${R0586_COUNT:-}";; *) cnt="";; esac
    R0586_COUNT="$cnt" bash "$HERE/regress_title_r0586.sh" "$B" "$RUNS" "$n" "$adf" "$N" "$sc" "${fmt:--}" "$ev" >> "$RES" 2>&1
done < "$HERE/inputs/jobs_r0586.txt"
echo "ALLDONE $(date +%s)" >> "$RES"
