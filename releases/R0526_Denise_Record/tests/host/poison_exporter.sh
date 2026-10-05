#!/bin/bash
# R0526 T-POISON (ADR-0066 A1; specs/denise_record.md Sec 7) - SUPPORTING EVIDENCE, NEVER THE AUDIT.
# Builds a scratch copy of the exporter in which (a) every borrowed row buffer is overwritten with 0xA5
# as on_line returns, and (b) every closed record slot but the open one is overwritten with 0xA5 after
# each am_machine_line_advance - Gate 0's x4_poison_exporter.patch, applied here by ANCHORS to a copy
# of tools/refexport/refexport.c (an anchor not found, or not unique, is an ERROR, never a pass). It
# runs the three titles at full length; rows and barriers must be byte-identical to the unpoisoned
# run's. CONTROL: poisoning the open record as well must end the run at once with
# "ERROR machine line failed" (the test has power against a reader of a dead record).
# What it cannot do: tell release-before-call from release-after-call, nor a store into a closed
# record from none - on one core nothing runs between those events (T-LEND and R14 are the release
# order's, T-IMM and R12 the record's); its power is against RETENTION of a borrowed row or a
# reuse of a closed record. The ROM and the diskettes are read in place by the exporter, never copied.
# Usage: poison_exporter.sh <repo-root> <work-dir> [<dir with the unpoisoned cand_<title>.rows/.bar of diff_titles.sh>]
set -u
ROOT="$(cd "$1" && pwd)"; WORK="$2"; REF="${3:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROM="${R0526_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
FLO="${R0526_FLOPPY:-/home/francesco/Amiga_Floppy}"
mkdir -p "$WORK"; WORK="$(cd "$WORK" && pwd)"
mk_tree() {   # name, open-too (0|1)
    local t="$WORK/tree_$1"
    rm -rf "$t"; mkdir -p "$t"
    cp -r "$ROOT/src" "$ROOT/include" "$ROOT/tools" "$t/"
    T="$t/tools/refexport/refexport.c" OPEN="$2" perl -0777 -i -pe '
        BEGIN { $open = $ENV{OPEN}; }
        my $a1 = q{    if (vpos < 314u) { unsigned n = units > 912u ? 912u : units; memcpy(s->rows[vpos], col, n * sizeof(uint16_t)); s->row_units[vpos] = (uint16_t)n; }
};
        my $c = () = /\Q$a1\E/g; die "anchor 1 found $c time(s)\n" if $c != 1;
        s/\Q$a1\E/$a1    \/* POISON: the borrowed row is dead once the call returns *\/\n    memset((void *)l->colour, 0xA5, 912u * sizeof(uint16_t)); memset((void *)l->code, 0xA5, 912u); memset((void *)l->sprites, 0xA5, 912u);\n/;
        my $a2 = q{        rx_pending = 1;
};
        $c = () = /\Q$a2\E/g; die "anchor 2 found $c time(s)\n" if $c != 1;
        my $cond = $open ? "1" : "j_ != s->m.bus.den_open";
        s/\Q$a2\E/$a2        { unsigned j_; for (j_ = 0u; j_ < s->m.bus.den_n; j_++) if ($cond) memset(&s->m.bus.den_recs[j_], 0xA5, sizeof s->m.bus.den_recs[j_]); }   \/* POISON: every closed record (and, in the control, the open one) *\/\n/;
    ' "$t/tools/refexport/refexport.c" 2>&1 || { echo "ERROR (runner, not a pass): an anchor of refexport.c did not match"; exit 2; }
    bash "$HERE/build_tree.sh" "$t" "$WORK/build_$1" exporter || { echo "ERROR: the $1 exporter did not build"; exit 2; }
}
mk_tree poison 0
mk_tree control 1
TL=( "state_of_the_art|State of the Art (Spaceballs).adf|12800" "capricorn_one|Capricorn One (Cydonia).adf|12000" "workbench_13|Wb13_1.adf|6000" )
mkdir -p "$WORK/out"; rm -f "$WORK/out/done.txt"
for t in "${TL[@]}"; do
    IFS='|' read -r n adf f <<<"$t"
    ( "$WORK/build_poison/refexport" --rom "$ROM" --adf "$FLO/$adf" --fields "$f" --stages "$ROOT/golden/$n/stages.txt" --title "$n" --out "$WORK/out/poison_$n.manifest" --rows "$WORK/out/poison_$n.rows" --barriers "$WORK/out/poison_$n.bar" > "$WORK/out/poison_$n.log" 2>&1; echo "$? poison $n" >> "$WORK/out/done.txt" ) &
    if [ -z "$REF" ]; then
        ( "$ROOT/build-r0526/refexport_new" --rom "$ROM" --adf "$FLO/$adf" --fields "$f" --stages "$ROOT/golden/$n/stages.txt" --title "$n" --out "$WORK/out/plain_$n.manifest" --rows "$WORK/out/plain_$n.rows" --barriers "$WORK/out/plain_$n.bar" > "$WORK/out/plain_$n.log" 2>&1; echo "$? plain $n" >> "$WORK/out/done.txt" ) &
    fi
done
# the control, on the shortest title, concurrently
( "$WORK/build_control/refexport" --rom "$ROM" --adf "$FLO/Wb13_1.adf" --fields 600 --stages "$ROOT/golden/workbench_13/stages.txt" --title workbench_13 --out "$WORK/out/control.manifest" --rows "$WORK/out/control.rows" --barriers "$WORK/out/control.bar" > "$WORK/out/control.log" 2>&1; echo "$? control" >> "$WORK/out/done.txt" ) &
wait
BAD=0
for t in "${TL[@]}"; do
    IFS='|' read -r n adf f <<<"$t"
    if [ -n "$REF" ]; then pr="$REF/cand_$n.rows"; pb="$REF/cand_$n.bar"; else pr="$WORK/out/plain_$n.rows"; pb="$WORK/out/plain_$n.bar"; fi
    if cmp -s "$pr" "$WORK/out/poison_$n.rows"; then r=equal; else r=DIFFERENT; BAD=1; fi
    if cmp -s "$pb" "$WORK/out/poison_$n.bar"; then b=equal; else b=DIFFERENT; BAD=1; fi
    echo "$n: poisoned rows $r, poisoned barriers $b ($(stat -c %s "$WORK/out/poison_$n.rows") and $(stat -c %s "$WORK/out/poison_$n.bar") bytes)"
done
# the exporter reports the failure in its manifest (its `out` stream) and ends the run at field 0: no row, no barrier
if grep -q 'ERROR machine line failed at field 0' "$WORK/out/control.manifest" && [ "$(stat -c %s "$WORK/out/control.rows")" -le 16 ]; then
    echo "control: poisoning the open record as well ends the run at once: $(grep -m1 'ERROR machine line failed' "$WORK/out/control.manifest")"
else
    echo "control FAILED: the run with the open record poisoned did not end at field 0 with 'ERROR machine line failed' (the test has no power)"; BAD=1
fi
if [ "$BAD" -eq 0 ]; then echo "T-POISON PASS: rows and barriers byte-identical with every borrowed row and every closed record poisoned after use; the control ends at once"; exit 0; fi
echo "T-POISON FAIL"; exit 1
