#!/usr/bin/env bash
# R0584 Gate 3 - the Oracle benches and the regression list on the host, from inputs/jobs_r0584.txt (name, diskette, fields, key script or -, format raw|spec), up to <J> titles at
# once (default 3: the session's bound on emulator processes; each title runs its exporters one after the other). Two kinds of line:
#   ORACLE   (run_game_r0584.sh: the machine against the corrected Reference, oracle frames and audio at epsilon = 0, F lines, and the BASE machine's F lines): R0565's nine titles
#            and the three titles A, B and C free (Crazy Cars II, Overlander, Live and Let Die - the last with the PAD2 exporters);
#   REGRESS  (regress_game_r0584.sh: the corrected machine against the BASE machine, F lines): every other title of the list.
# The acceptance set, Spooky Town and Eon are oracle_r0584.sh's. The ROM and the diskettes are read in place. Not in ctest.
# Usage: R0584_BASE=<dir with the base refexport_new> games_r0584.sh <build-dir> <runs-dir> [J]
set -u
B="${1:?build dir}"; RUNS="${2:?runs dir}"; J="${3:-3}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
mkdir -p "$RUNS"; RUNS="$(cd "$RUNS" && pwd)"
ORACLE_SET=" r565_shinobi r565_double_dragon r565_pang r565_toki r565_lionheart r565_arkanoid r565_xenon r565_turrican r565_last_ninja_3 c_crazy_cars_2 c_overlander c_live_and_let_die "
PAD2_SET=" c_live_and_let_die c_impossible_mission_2 "
ACC=" workbench_13 capricorn_one state_of_the_art "
one() {   # one <name> <adf> <fields> <script> <fmt>
    local n="$1" adf="$2" fields="$3" sc="$4" fmt="$5" sa p=0 mode=regress
    case "$ACC" in *" $n "*) return 0;; esac
    sa="$sc"
    if [ "$sc" != "-" ]; then
        sa="$HERE/$sc"
        if [ "$fmt" = spec ]; then mkdir -p "$RUNS/$n"; python3 -I "$HERE/inputs/mk.py.txt" "$sa" > "$RUNS/$n/script.txt" && sa="$RUNS/$n/script.txt"; fi
    fi
    case "$PAD2_SET" in *" $n "*) p=1;; esac
    case "$ORACLE_SET" in *" $n "*) mode=oracle;; esac
    if [ "$mode" = oracle ]; then
        R0584_PAD2=$p bash "$HERE/run_game_r0584.sh" "$B" "$RUNS" "$n" "$adf" "$fields" "$sa" 1000 > /dev/null 2>&1
        echo "$n [ORACLE] $(grep -E 'oracle (frames|audio)|F lines|F base|^rc' "$RUNS/$n/summary.txt" | tr '\n' ' ' | cut -c1-420)"
    else
        R0584_PAD2=$p bash "$HERE/regress_game_r0584.sh" "$B" "$RUNS" "$n" "$adf" "$fields" "$sa" | sed 's/^/[REGRESS] /'
    fi
}
export -f one; export B RUNS HERE ORACLE_SET PAD2_SET ACC
# largest first (the pool stays full)
sort -t$'\t' -k3,3nr "$HERE/inputs/jobs_r0584.txt" | while IFS=$'\t' read -r n adf fields sc fmt; do
    printf '%s\0%s\0%s\0%s\0%s\0' "$n" "$adf" "$fields" "$sc" "$fmt"
done | xargs -0 -n5 -P"$J" bash -c 'one "$@"' _
