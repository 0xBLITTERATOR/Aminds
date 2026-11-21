#!/usr/bin/env bash
# R0563 (ADR-0023 Amendment A2; spec_rev2 section 5, G2 C-9) - THE REFERENCE AGAINST THE NEW MACHINE, THE ORACLE'S UNIT FORM, AS A TRACE
# COMPARISON. One binary cannot link both trees (both define am_chipset_*), so test_ipl_write_latency is built twice and each build, given a
# case name, prints one line per step: pc, sr, cck, the eager level, the level the next poll would read, the window's six fields, the bus's two
# fields, INTREQ and INTENA (fields both trees carry). The two traces are compared byte for byte, as R0559's run_audio_diff.sh compares two
# builds' outputs: zero differences, over the same number of steps. Cases: T1 T2 T3 T6 T8 T13 (the spec's) and three seeds of a random
# register program (CPU writes of INTREQ/INTENA/AUD0DAT with random SET/CLR bits, STOP, EXG, NOP; a Copper list of random INTREQ/INTENA
# MOVEs; handlers that clear INTREQ and RTE).
# [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"; spec_delta 3.3): the
# new machine no longer carries ipl_poll_cck, so the line's poll= is removed from both trees (the line prints only what both carry);
# two programs join: RND4 (the CPU STOPped with one source enabled while a Copper list writes INTREQ and INTENA: slow-path polls of a
# stopped CPU, D-A2.6, which the acceptance set never exercises) and RND5 (random caller actions between steps: am_bus_elapse, the
# untimed chip_write of INTREQ and INTENA, am_machine_reset). Each trace ends with a COUNT line both trees print; non-vacuity is
# asserted on it: RND4's polls that found a window open while stopped, and RND5's steps that followed a caller elapse with a window
# open, beside RND1's two counts.]
#   usage: run_ipl_diff.sh <test_ipl_write_latency> <test_ipl_write_latency_ref>
set -u
NEW="${1:?usage: run_ipl_diff.sh <new binary> <ref binary>}"
REF="${2:?usage: run_ipl_diff.sh <new binary> <ref binary>}"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0563_ipldiff.XXXXXX")
trap 'rm -rf "$W"' EXIT
fail=0
for c in T1 T2 T3 T6 T8 T13 RND1 RND2 RND3 RND4 RND5; do
    "$NEW" trace "$c" > "$W/new.$c" 2>&1; r1=$?
    "$REF" trace "$c" > "$W/ref.$c" 2>&1; r2=$?
    n=$(grep -c '^[0-9]' "$W/new.$c")   # the step lines (A3: the COUNT and END lines are not steps)
    end_new=$(tail -1 "$W/new.$c")
    if [ $r1 != 0 ] || [ $r2 != 0 ]; then
        echo "  [FAIL] $c: a build exited non-zero (new $r1, ref $r2)"; fail=1; continue
    fi
    if cmp -s "$W/new.$c" "$W/ref.$c" && [ "$n" -gt 0 ]; then
        echo "  [PASS] $c: the two trees' traces are byte-identical ($n steps; sha256 $(sha256sum < "$W/new.$c" | cut -c1-16); $end_new)"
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
ss=$(sed -n 's/^COUNT slow_stopped=\([0-9]*\) .*/\1/p' "$W/new.RND4"); eo=$(sed -n 's/^COUNT .* elapse_open=\([0-9]*\)$/\1/p' "$W/new.RND5")
if [ "${ss:-0}" -gt 0 ]; then echo "  [PASS] RND4 is not vacuous: $ss polls found a window open while the CPU was stopped (the slow path, D-A2.6)"
else echo "  [FAIL] RND4 is vacuous (${ss:-none} slow-path polls while stopped)"; fail=1; fi
if [ "${eo:-0}" -gt 0 ]; then echo "  [PASS] RND5 is not vacuous: $eo steps followed a caller elapse with a window open"
else echo "  [FAIL] RND5 is vacuous (${eo:-none} steps after a caller elapse with a window open)"; fail=1; fi
if [ $fail = 0 ]; then echo "R0563 IPL DIFF: PASS"; else echo "R0563 IPL DIFF: FAIL"; fi
exit $fail
