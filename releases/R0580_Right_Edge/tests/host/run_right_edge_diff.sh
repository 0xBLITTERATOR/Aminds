#!/usr/bin/env bash
# R0580 (ADR-0037 A3, ADR-0038 A1, ADR-0054 A2; RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)") - T-DIFF, specs/right_edge.txt 7.3:
# THE TWO TREES STEP BY STEP. One binary cannot link both trees, so test_right_edge is built twice (R0563's run_ipl_diff.sh shape); each build,
# given a program, prints per colour clock from line 100 on "C vpos hpos den_hdiw den_vlast den_vprev den_pgate" and per row "R vpos units hash"
# (FNV-1a over colour, code and sprite presence), and a COUNT line. The traces are compared byte for byte.
# Programs: w2 (HSTOP 455, a sprite at 455), w3 (HSTOP 465 held, a sprite at 454, a load at hpos 150), w13 (HSTART B - 1 held, a load at
# hpos 40, a sprite at B + 2), reset (w3 with a RESET instruction at line 131, clock 60: RM41), ntsc (7.3's NTSC program; see below) and
# five random DIWSTRT/DIWSTOP/BPLCON1/BPL1DAT/sprite programs (seeds 1-5).
# NON-VACUITY (7.3) from the COUNT lines over the random programs together: line ends with HSTOP > 453, rows entered with the flip-flop set
# (a window across the wrap), rows with a sprite present in hpos 0 (454/455), held lines whose gate opened by a load and by HSTART.
# TWO DECLARED EXCEPTIONS, both measured at the base (d186f39e) with the same trace and NOT R0580's:
#  (1) reset: the machine publishes the row cut by the RESET instruction ("R 131 664 ...") and the Reference does not; the C lines (the four
#      bytes at every clock, RM41's object) are compared in full, and the R lines with that one row removed from the machine's trace.
#  (2) ntsc: THE MACHINE TREE HAS NO DENISE ON NTSC - am_machine_init_with_profile returns before am_denise_init for a non-PAL profile
#      (src/machine/am_machine.c:202-206, R0518, ADR-0066 D1, "PAL only"), so the tree equality RE-1.4 and 7.3 ask for cannot hold: the machine
#      prints the four bytes at 0 and no row. The comparison is run and its result PRINTED as Gate 3's finding G3-F1 (gate3_implementation_notes.txt),
#      awaiting Francesco's answer; each tree's determinism (two runs, byte-identical) is asserted.
#   usage: run_right_edge_diff.sh <test_right_edge> <test_right_edge_ref>
set -u
NEW="${1:?usage: run_right_edge_diff.sh <machine build> <reference build>}"
REF="${2:?usage: run_right_edge_diff.sh <machine build> <reference build>}"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0580_diff.XXXXXX")
trap 'rm -rf "$W"' EXIT
fail=0
for c in w2 w3 w13 reset ntsc random1 random2 random3 random4 random5; do
    "$NEW" --trace "$c" > "$W/new.$c" 2>&1; r1=$?
    "$REF" --trace "$c" > "$W/ref.$c" 2>&1; r2=$?
    n=$(grep -c '^C ' "$W/new.$c")
    if [ $r1 != 0 ] || [ $r2 != 0 ] || [ "$n" -eq 0 ]; then
        echo "  [FAIL] *** T-DIFF $c: a build exited non-zero or printed no clock (machine $r1, reference $r2, $n clocks)"; fail=1; continue
    fi
    case "$c" in
    reset)
        grep '^C ' "$W/new.$c" > "$W/nc"; grep '^C ' "$W/ref.$c" > "$W/rc"
        grep '^R ' "$W/new.$c" | grep -v '^R 131 664 ' > "$W/nr"; grep '^R ' "$W/ref.$c" > "$W/rr"
        cut_rows=$(grep -c '^R 131 664 ' "$W/new.$c")
        if cmp -s "$W/nc" "$W/rc" && cmp -s "$W/nr" "$W/rr" && [ "$cut_rows" = 1 ]; then
            echo "  [PASS] *** T-DIFF reset: the four bytes at every clock byte-identical ($n clocks, the RESET at 131/60 among them), the rows identical but the machine's one cut row (declared exception 1)"
        else
            echo "  [FAIL] *** T-DIFF reset: the traces differ beyond the declared cut row ($cut_rows cut rows); first difference:"
            diff "$W/nc" "$W/rc" | head -4 | sed 's/^/      /'; diff "$W/nr" "$W/rr" | head -4 | sed 's/^/      /'
            fail=1
        fi ;;
    ntsc)
        "$NEW" --trace ntsc > "$W/new2.ntsc" 2>&1; "$REF" --trace ntsc > "$W/ref2.ntsc" 2>&1
        if cmp -s "$W/new.ntsc" "$W/new2.ntsc" && cmp -s "$W/ref.ntsc" "$W/ref2.ntsc"; then
            echo "  [PASS] *** T-DIFF ntsc: each tree deterministic (two runs byte-identical: machine $(sha256sum < "$W/new.ntsc" | cut -c1-16), reference $(sha256sum < "$W/ref.ntsc" | cut -c1-16))"
        else
            echo "  [FAIL] *** T-DIFF ntsc: a tree is not deterministic"; fail=1
        fi
        if cmp -s "$W/new.ntsc" "$W/ref.ntsc"; then
            echo "  [INFO] T-DIFF ntsc: the two trees agree"
        else
            echo "  [FINDING G3-F1] T-DIFF ntsc: the trees differ - the machine has no Denise on NTSC (am_machine.c:202-206); machine rows $(grep -c '^R ' "$W/new.ntsc"), reference rows $(grep -c '^R ' "$W/ref.ntsc"); RE-1.4's tree equality awaits Francesco (gate3_implementation_notes.txt)"
        fi ;;
    *)
        if cmp -s "$W/new.$c" "$W/ref.$c"; then
            echo "  [PASS] *** T-DIFF $c: the two trees' traces are byte-identical ($n clocks; sha256 $(sha256sum < "$W/new.$c" | cut -c1-16); $(tail -1 "$W/new.$c"))"
        else
            echo "  [FAIL] *** T-DIFF $c: the traces differ; first difference:"
            diff "$W/new.$c" "$W/ref.$c" | head -4 | sed 's/^/      /'
            fail=1
        fi ;;
    esac
done
# non-vacuity over the random programs together (7.3)
sum() { cat "$W"/new.random? | sed -n "s/^COUNT .* $1 \([0-9]*\).*/\1/p" | awk '{s+=$1} END{print s+0}'; }
hs=$(sum hstop_gt_453_line_ends); ro=$(sum rows_entered_open); s0=$(sum sprite_in_hpos0_rows); gl=$(sum held_gate_by_load); gh=$(sum held_gate_by_hstart)
if [ "$hs" -gt 0 ] && [ "$ro" -gt 0 ] && [ "$s0" -gt 0 ] && [ "$gl" -gt 0 ] && [ "$gh" -gt 0 ]; then
    echo "  [PASS] *** T-DIFF the random programs are not vacuous: $hs line ends with HSTOP > 453, $ro rows entered open, $s0 rows with a sprite in hpos 0, held lines' gates opened by a load $gl and by HSTART $gh"
else
    echo "  [FAIL] *** T-DIFF the random programs are vacuous ($hs, $ro, $s0, $gl, $gh)"; fail=1
fi
if [ $fail = 0 ]; then echo "R0580 T-DIFF: PASS"; else echo "R0580 T-DIFF: FAIL"; fi
exit $fail
