#!/usr/bin/env bash
# R0528 T-PICT: HEAD's wiring (the tree before the change) against the changed tree's Form H wiring, three titles at full
# length, one hash per presented half, chained, and per flip the 512 row hashes compared row by row.
#   usage: pict_run.sh <base-build-dir> <base-tree-dir> <changed-build-dir> <outdir> [-D extra-cflag ...]
# <base-tree-dir> is build_tree.sh's <dest>/tree and <base-build-dir> its <dest>/build; <changed-build-dir> is a build of the
# working tree (its libaminds_machine.a). The extra flags apply to the changed tree's harness only (T-DIFF case (b) passes
# -DAM_PRES_ROWS=64u with a build of the library made with the same flag: the inline-drain run).
# EXPECT (specification section 5, Form H): equal to HEAD on every title, flip by flip - State of the Art 12,800 flips
# 4be2baf2c4716c47; Capricorn One 11,265 flips (LACE exercised) 864df0cdceb7dd1d; Workbench 1.3 6,000 flips 94c8e9d2640d11e7;
# 0 differing flips and 0 differing rows; the dependency assertions (C1, C5) hold. Any difference is a finding that returns to Gate 1/2.
set -u
BB="$1"; BT="$2"; NB="$3"; O="$4"; shift 4
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(git rev-parse --show-toplevel)
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
mkdir -p "$O"
gcc -O2 -std=gnu11 -Wall -Werror -DMODE_HEAD "-I$BT/include" "-I$BT/src/hal/rpi4" -o "$O/pict_head" "$HERE/pict.c" "$BB/libaminds_machine.a" -lm || exit 2
gcc -O2 -std=gnu11 -Wall -Werror -DMODE_FORMH "$@" "-I$ROOT/include" "-I$ROOT/src/hal/rpi4" -o "$O/pict_formh" "$HERE/pict.c" "$NB/libaminds_machine.a" -lm || exit 2
job() { local tool="$1" n="$2" a="$3" k="$4"
  "$O/$tool" "$ROM" "$F/$a" "$k" "$O/$n.$tool.flips" > "$O/$n.$tool.out" 2> "$O/$n.$tool.err"; echo "rc=$?" >> "$O/$n.$tool.out"; }
export -f job; export ROM F O
for tool in pict_head pict_formh; do
 printf '%s\n' "$tool|state_of_the_art|State of the Art (Spaceballs).adf|12800" "$tool|capricorn_one|Capricorn One (Cydonia).adf|12000" "$tool|workbench_13|Wb13_1.adf|6000"
done | xargs -P4 -d '\n' -I{} bash -c 'IFS="|" read -r tool n adf k <<< "{}"; job "$tool" "$n" "$adf" "$k"'
rc=0
declare -A EXP=( [state_of_the_art]="fields=12800 flips=12800 chain=4be2baf2c4716c47" [capricorn_one]="fields=12000 flips=11265 chain=864df0cdceb7dd1d" [workbench_13]="fields=6000 flips=6000 chain=94c8e9d2640d11e7" )
for n in state_of_the_art capricorn_one workbench_13; do
  h=$(sed -n 1p "$O/$n.pict_head.out"); f=$(sed -n 1p "$O/$n.pict_formh.out")
  echo "$n HEAD   : $h"; echo "$n FORM H : $f"; echo "$n FORM H : $(sed -n 2p "$O/$n.pict_formh.out")"
  [ "$h" = "$f" ] || { echo "  *** FINDING: the chains differ"; rc=1; }
  [ "$h" = "${EXP[$n]}" ] || { echo "  *** FINDING: HEAD's chain is not the specification's expected value ${EXP[$n]}"; rc=1; }
  grep -q '^rc=0$' "$O/$n.pict_head.out" && grep -q '^rc=0$' "$O/$n.pict_formh.out" || { echo "  *** FINDING: a run returned non-zero (an assertion or a failed step): $(cat "$O/$n.pict_formh.err" | head -3)"; rc=1; }
  r=$(python3 "$HERE/compare_flips.py" "$n" "$O/$n.pict_head.flips" "$O/$n.pict_formh.flips"); echo "  $r"
  echo "$r" | grep -q 'differing_flips=0 ' && echo "$r" | grep -q 'differing_rows_total=0 ' || { echo "  *** FINDING: differing flips or rows"; rc=1; }
done
[ "$rc" = 0 ] && echo "T-PICT: Form H equals HEAD on all three titles, flip by flip and row by row; the dependency assertions hold" || echo "T-PICT: FINDING (returns to Gate 1/2; the re-decision trigger of the Release Document)"
exit $rc
