#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 5, G2 C-9) - THE REFERENCE AGAINST THE NEW MACHINE, THE ORACLE'S UNIT FORM, AS A TRACE
# COMPARISON. One binary cannot link both trees (both define am_chipset_*), so test_ipl_write_latency is built twice and each build, given a
# case name, prints one line per step: pc, sr, cck, the eager level, the level the next poll would read, the window's six fields, the bus's two
# fields, INTREQ and INTENA (fields both trees carry). The two traces are compared byte for byte, as R0559's run_audio_diff.sh compares two
# builds' outputs: zero differences, over the same number of steps. Cases: T1 T2 T3 T6 T8 T13 (the spec's) and three seeds of a random
# register program (CPU writes of INTREQ/INTENA/AUD0DAT with random SET/CLR bits, STOP, EXG, NOP; a Copper list of random INTREQ/INTENA
# MOVEs; handlers that clear INTREQ and RTE).
#   usage: run_ipl_diff.sh <test_ipl_write_latency> <test_ipl_write_latency_ref>
set -u
NEW="${1:?usage: run_ipl_diff.sh <new binary> <ref binary>}"
REF="${2:?usage: run_ipl_diff.sh <new binary> <ref binary>}"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0563_ipldiff.XXXXXX")
trap 'rm -rf "$W"' EXIT
fail=0
for c in T1 T2 T3 T6 T8 T13 RND1 RND2 RND3; do
    "$NEW" trace "$c" > "$W/new.$c" 2>&1; r1=$?
    "$REF" trace "$c" > "$W/ref.$c" 2>&1; r2=$?
    n=$(grep -c . "$W/new.$c")
    end_new=$(tail -1 "$W/new.$c")
    if [ $r1 != 0 ] || [ $r2 != 0 ]; then
        echo "  [FAIL] $c: a build exited non-zero (new $r1, ref $r2)"; fail=1; continue
    fi
    if cmp -s "$W/new.$c" "$W/ref.$c" && [ "$n" -gt 1 ]; then
        echo "  [PASS] $c: the two trees' traces are byte-identical ($((n - 1)) steps; sha256 $(sha256sum < "$W/new.$c" | cut -c1-16); $end_new)"
    else
        echo "  [FAIL] $c: the traces differ (new $n lines, ref $(grep -c . "$W/ref.$c")); first difference:"
        diff "$W/new.$c" "$W/ref.$c" | head -4 | sed 's/^/      /'
        fail=1
    fi
done
# the random programs must actually exercise the rule: windows opened and interrupts entered (not a vacuous comparison)
open=$(awk '{for(i=1;i<=NF;i++) if ($i ~ /^until=/ && $i != "until=0") {n++; break}} END{print n+0}' "$W/new.RND1")
entries=$(awk '{for(i=1;i<=NF;i++) if ($i ~ /^pc=0002[0-7]0$/) {n++; break}} END{print n+0}' "$W/new.RND1")
if [ "$open" -gt 0 ] && [ "$entries" -gt 0 ]; then
    echo "  [PASS] RND1 is not vacuous: $open steps end with a window open, $entries steps end at an interrupt handler's first word"
else
    echo "  [FAIL] RND1 is vacuous ($open open windows, $entries handler entries)"; fail=1
fi
if [ $fail = 0 ]; then echo "R0563 IPL DIFF: PASS"; else echo "R0563 IPL DIFF: FAIL"; fi
exit $fail
