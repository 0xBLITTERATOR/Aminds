#!/usr/bin/env bash
#
# run_bus_trace_r0561.sh - R0561 T5: the per-cycle bus trace and the end-state digest, the candidate against the UNCHANGED machine (ADR-0022
# Amendment A1 D8 T5; R0545 Q6). R0559's run_bus_trace_r0559.sh's shape: bus_trace_r0561.c built twice (-DR0561_PRE_A1 against the unchanged
# machine's library and headers - R0559's code; plain against the candidate's), then per title: -t (the per-cycle bus trace digest: Spooky
# Town, Capricorn One and State of the Art 2,500 fields, Workbench 1.3 1,500) and -d (the end-state digest and the rows+audio stream digest, at
# the Oracle's full length: 18,500 / 12,000 / 12,800 / 6,000). Every digest pair must be equal. The ROM and the diskettes are read in place.
# Usage: bash run_bus_trace_r0561.sh <unchanged-src> <unchanged-build> <candidate-src> <candidate-build> <work-dir>
set -u
US="$(cd "${1:?}" && pwd)"; UB="$(cd "${2:?}" && pwd)"; CS="$(cd "${3:?}" && pwd)"; CB="$(cd "${4:?}" && pwd)"; W="${5:?}"; mkdir -p "$W"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
rc=0
gcc -std=c17 -O3 -Wall -Wextra -pedantic -DR0561_PRE_A1 -I"$US/include" "$HERE/bus_trace_r0561.c" "$UB/libaminds_machine.a" -lm -lpthread -o "$W/trace_pre" || exit 2
gcc -std=c17 -O3 -Wall -Wextra -pedantic -I"$CS/include" "$HERE/bus_trace_r0561.c" "$CB/libaminds_machine.a" -lm -lpthread -o "$W/trace_new" || exit 2
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
nd_of() { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
nt_of() { case "$1" in workbench_13) echo 1500;; *) echo 2500;; esac; }
echo "=== R0561 T5 bus trace and end state (unchanged $UB, candidate $CB) ==="
for t in spooky capricorn_one state_of_the_art workbench_13; do
    for mode in t d; do
        n=$([ "$mode" = t ] && nt_of "$t" || nd_of "$t")
        "$W/trace_pre" "$ROM" "$(adf_of "$t")" "$n" "-$mode" > "$W/pre.$t.$mode" 2>&1 &
        "$W/trace_new" "$ROM" "$(adf_of "$t")" "$n" "-$mode" > "$W/new.$t.$mode" 2>&1 &
        wait
        a=$(grep '^TOTAL' "$W/pre.$t.$mode"); b=$(grep '^TOTAL' "$W/new.$t.$mode")
        if [ -n "$a" ] && [ "$a" = "$b" ]; then
            if [ "$mode" = t ]; then echo "  [PASS] $t -t $n fields: the bus trace digests are equal: $(echo "$b" | grep -oE 'trace [0-9a-f]+ records [0-9]+ dropped [0-9]+')"
            else echo "  [PASS] $t -d $n fields: the end-state and stream digests are equal: $(echo "$b" | grep -oE 'samples [0-9]+ state [0-9a-f]+ stream [0-9a-f]+')"; fi
        else echo "  [FAIL] $t -$mode $n fields: unchanged '$a' against candidate '$b'"; rc=1; fi
    done
done
[ "$rc" = 0 ] && echo "R0561 T5 BUS TRACE AND END STATE: PASS" || echo "R0561 T5 BUS TRACE AND END STATE: FAIL"
exit $rc
