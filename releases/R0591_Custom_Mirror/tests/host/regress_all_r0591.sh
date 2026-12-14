#!/usr/bin/env bash
# R0591 Gate 3 - THE REGRESSION DRIVER, 45 titles (spec section 5): inputs/jobs_r0591.txt (R0586's 37-title list, the seven titles of research-games-next and Blade Warrior: name, diskette, fields, script or -, format raw|spec/-),
# one title at a time through regress_title_r0591.sh (two emulator processes at once), one result line per title appended to <results-file>. A title already in the file
# is skipped (restartable). Disk guard: waits while under 3 GiB free. The counting build (R0591_COUNT) runs on COUNT_TITLES only. Rainbow Islands keeps a frame
# every 250 fields in <runs-dir>/c_rainbow_islands/frames (scratch, never committed).
# Usage: R0591_BASE=<dir> [R0591_COUNT=<dir>] [COUNT_TITLES="a b"] regress_all_r0591.sh <build-dir> <runs-dir> <results-file> [title ...]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
B="${1:?build dir}"; RUNS="${2:?runs dir}"; RES="${3:?results file}"; shift 3
ONLY=" $* "
COUNT_TITLES="${COUNT_TITLES:-workbench_13 capricorn_one state_of_the_art blade_warrior c_rainbow_islands kings_quest_1}"
touch "$RES"
while IFS=$'\t' read -r n adf N sc fmt; do
    [ -n "$n" ] || continue
    [ "$ONLY" = "  " ] || case "$ONLY" in *" $n "*) ;; *) continue;; esac
    grep -q "^$n " "$RES" && continue
    while [ "$(df --output=avail -k /home/francesco/aminds-build | tail -1)" -lt 3145728 ]; do echo "disk under 3 GiB, waiting" >&2; sleep 60; done
    ev=0
    case " $COUNT_TITLES " in *" $n "*) cnt="${R0591_COUNT:-}";; *) cnt="";; esac
    R0591_COUNT="$cnt" bash "$HERE/regress_title_r0591.sh" "$B" "$RUNS" "$n" "$adf" "$N" "$sc" "${fmt:--}" "$ev" >> "$RES" 2>&1
done < "$HERE/inputs/jobs_r0591.txt"
echo "ALLDONE $(date +%s)" >> "$RES"
