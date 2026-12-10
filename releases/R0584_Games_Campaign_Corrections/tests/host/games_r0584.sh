#!/usr/bin/env bash
# R0584 Gate 3 - the regression list on the host, with the Oracle at epsilon = 0: every line of inputs/jobs_r0584.txt (name, diskette, fields,
# key script or -, format raw|spec) through run_game_r0584.sh (the machine, the corrected Reference, oracle frames and audio, F lines).
# One title at a time (two emulator processes in turn, never more). The ROM and the diskettes are read in place. Not in ctest.
# Usage: games_r0584.sh <build-dir> <runs-dir> [name ...]     (no names: the whole list)
set -u
B="${1:?build dir}"; RUNS="${2:?runs dir}"; shift 2
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"
rc=0
while IFS=$'\t' read -r n adf fields sc fmt; do
    if [ "$#" -gt 0 ]; then case " $* " in *" $n "*) ;; *) continue ;; esac; fi
    sa="$sc"
    if [ "$sc" != "-" ]; then
        sa="$HERE/$sc"
        if [ "$fmt" = spec ]; then mkdir -p "$RUNS/$n"; python3 -I "$HERE/inputs/mk.py.txt" "$sa" > "$RUNS/$n/script.txt" && sa="$RUNS/$n/script.txt"; fi
    fi
    P=0; case " c_live_and_let_die c_impossible_mission_2 " in *" $n "*) P=1;; esac
    R0584_PAD2=$P bash "$HERE/run_game_r0584.sh" "$B" "$RUNS" "$n" "$adf" "$fields" "$sa" 1000 || rc=1
    grep -E 'oracle (frames|audio)|F lines|F base|^rc' "$RUNS/$n/summary.txt" | tr '\n' ' ' | cut -c1-400; echo
done < "$HERE/inputs/jobs_r0584.txt"
exit $rc
