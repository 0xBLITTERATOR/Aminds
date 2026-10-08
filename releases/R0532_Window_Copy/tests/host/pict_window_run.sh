#!/usr/bin/env bash
# R0532 T-PICT-W: HEAD's wiring (R0528's pict.c -DMODE_HEAD, built against the tree before the change) against the changed
# tree with the board's window declared and every slot poisoned (pict_window.c, -DMODE_FORMH), three titles at full length.
#   usage: pict_window_run.sh <base-build-dir> <base-tree-dir> <changed-build-dir> <outdir> [-D extra-cflag ...]
# EXPECT (specification section 5): State of the Art 12,800 flips 4be2baf2c4716c47; Capricorn One 11,265 flips 864df0cdceb7dd1d;
# Workbench 1.3 6,000 flips 94c8e9d2640d11e7; 0 differing flips and 0 differing rows; the dependency assertions hold.
# With -DW_NP=639 etc. (the mutants W1-W4) the run is EXPECTED to differ: the exit code is then 1 and mutate_window_code.sh reads it.
set -u
BB="$1"; BT="$2"; NB="$3"; O="$4"; shift 4
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(git rev-parse --show-toplevel)
R28="$ROOT/releases/R0528_Presentation/tests/host"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
mkdir -p "$O"
if [ ! -x "$O/pict_head" ]; then
gcc -O2 -std=gnu11 -Wall -Werror -DMODE_HEAD "-I$BT/include" "-I$BT/src/hal/rpi4" -o "$O/pict_head" "$R28/pict.c" "$BB/libaminds_machine.a" -lm || exit 2
fi
gcc -O2 -std=gnu11 -Wall -Werror -DMODE_FORMH "$@" "-I$ROOT/include" "-I$ROOT/src/hal/rpi4" -o "$O/pict_formh" "$HERE/pict_window.c" "$NB/libaminds_machine.a" -lm || exit 2
job() { local tool="$1" n="$2" a="$3" k="$4"
  "$O/$tool" "$ROM" "$F/$a" "$k" "$O/$n.$tool.flips" > "$O/$n.$tool.out" 2> "$O/$n.$tool.err"; echo "rc=$?" >> "$O/$n.$tool.out"; }
export -f job; export ROM F O
tools="pict_head pict_formh"; [ -f "$O/state_of_the_art.pict_head.flips" ] && tools="pict_formh"
for tool in $tools; do
 printf '%s\n' "$tool|state_of_the_art|State of the Art (Spaceballs).adf|12800" "$tool|capricorn_one|Capricorn One (Cydonia).adf|12000" "$tool|workbench_13|Wb13_1.adf|6000"
done | xargs -P4 -d '\n' -I{} bash -c 'IFS="|" read -r tool n adf k <<< "{}"; job "$tool" "$n" "$adf" "$k"'
rc=0
declare -A EXP=( [state_of_the_art]="fields=12800 flips=12800 chain=4be2baf2c4716c47" [capricorn_one]="fields=12000 flips=11265 chain=864df0cdceb7dd1d" [workbench_13]="fields=6000 flips=6000 chain=94c8e9d2640d11e7" )
for n in state_of_the_art capricorn_one workbench_13; do
  h=$(sed -n 1p "$O/$n.pict_head.out"); f=$(sed -n 1p "$O/$n.pict_formh.out")
  echo "$n HEAD   : $h"; echo "$n WINDOW : $f"; echo "$n WINDOW : $(sed -n 2p "$O/$n.pict_formh.out")"
  [ "$h" = "$f" ] || { echo "  *** FINDING: the chains differ"; rc=1; }
  [ "$h" = "${EXP[$n]}" ] || { echo "  *** FINDING: HEAD's chain is not the specification's expected value ${EXP[$n]}"; rc=1; }
  grep -q '^rc=0$' "$O/$n.pict_head.out" && grep -q '^rc=0$' "$O/$n.pict_formh.out" || { echo "  *** FINDING: a run returned non-zero: $(head -3 "$O/$n.pict_formh.err")"; rc=1; }
  r=$(python3 "$R28/compare_flips.py" "$n" "$O/$n.pict_head.flips" "$O/$n.pict_formh.flips"); echo "  $r"
  echo "$r" | grep -q 'differing_flips=0 ' && echo "$r" | grep -q 'differing_rows_total=0 ' || { echo "  *** FINDING: differing flips or rows"; rc=1; }
done
[ "$rc" = 0 ] && echo "T-PICT-W: the windowed, poisoned wiring equals HEAD on all three titles, flip by flip and row by row" || echo "T-PICT-W: FINDING (differences)"
exit $rc
