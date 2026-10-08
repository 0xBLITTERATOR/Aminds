#!/usr/bin/env bash
# R0531 mutants and controls (specs/lost_sector.md section 4). Each variant is built from a SCRATCH copy of src/, include/ and reference/ (never the
# repository), by build_variant.sh; every named killer must fail on it, and ML0 must pass everywhere. The edits are made by pattern and exit 3 if the
# pattern is absent (a vacuous mutant is an error). A mutant that survives and is not named equivalent fails the script.
#   mutate_lost_sector.sh [--full]     --full also runs T-SWEEP and T-MAKEDIR on CTL-UNFIXED and ML0 (minutes; needs the ROM and Wb13_1.adf)
# Killers used here: T-PRED (pred, pred_ref), T-RUN (run, run_ref), T-REPRO (run_repro.sh, 'after' form, which needs the ROM and Wb13_1.adf;
# without them it prints SKIPPED and the variant relies on the first two), T-REFGUARD (ML9, on a scratch copy of reference/).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
FULL=0; [ "${1:-}" = "--full" ] && FULL=1
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
cd "$REPO" || exit 2

mk_tree() {   # <dir>: a scratch copy of the repository's three trees
    mkdir -p "$1"; cp -r src include reference "$1/"
}
edit() {      # <file> <old> <new> : by pattern, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1: $2"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new))
PY
}
CORR='(uint32_t)drive->wspan_len < len && (offset + count) > (uint32_t)drive->wspan_len'
OLD='(offset + count) > (uint32_t)drive->wspan_len'
SRCF=src/machine/am_drive.c; REFF=reference/src/machine/am_drive.c
runbin() {    # <variant dir> -> sets P_PRED P_PREDR P_RUN P_RUNR to 0 (pass) / nonzero (fail), and keeps outputs in <dir>.out/*
    local d="$1"
    "$d.bin/pred" > "$d.out.pred" 2>&1; P_PRED=$?
    "$d.bin/pred_ref" > "$d.out.predr" 2>&1; P_PREDR=$?
    "$d.bin/run" > "$d.out.run" 2>&1; P_RUN=$?
    "$d.bin/run_ref" > "$d.out.runr" 2>&1; P_RUNR=$?
}
variant() {   # <id> <description> <tree dir>
    local id="$1" d="$W/$1"
    bash "$HERE/build_variant.sh" "$3" "$d.bin" > "$d.build" 2>&1 || { echo "build of $id failed:"; tail -5 "$d.build"; exit 2; }
    runbin "$d"
}
killed_by() { grep -q "\[FAIL\] $2 " "$1" ; }

echo "== ML0: the unedited corrected copy (the control) - nothing may fail"
mk_tree "$W/ml0t"; variant ML0 "" "$W/ml0t"
[ $P_PRED = 0 ] && [ $P_PREDR = 0 ] && [ $P_RUN = 0 ] && [ $P_RUNR = 0 ] && ok "ML0 passes T-PRED and T-RUN in both trees" || bad "ML0 FAILS (pred $P_PRED/$P_PREDR run $P_RUN/$P_RUNR)"
bash "$HERE/run_repro.sh" "$W/ML0.bin" after > "$W/ml0.repro" 2>&1; rc=$?; tail -1 "$W/ml0.repro"; [ $rc = 0 ] && ok "ML0 passes T-REPRO (after)" || bad "ML0 fails T-REPRO"

echo "== CTL-UNFIXED: e8325fe2's sources"
mkdir -p "$W/ctlt"; git archive e8325fe2 src include reference | tar -x -C "$W/ctlt"; variant CTL "" "$W/ctlt"
[ $P_PRED != 0 ] && [ $P_PREDR != 0 ] && killed_by "$W/CTL.out.pred" P1 && killed_by "$W/CTL.out.pred" P3 && killed_by "$W/CTL.out.pred" P12 && killed_by "$W/CTL.out.predr" P1 && killed_by "$W/CTL.out.predr" P3 && killed_by "$W/CTL.out.predr" P12 \
   && ok "CTL-UNFIXED: T-PRED fails on P1, P3, P12 (both trees)" || bad "CTL-UNFIXED: T-PRED did not fail on exactly P1, P3, P12"
"$W/CTL.bin/pred" --expect-old > "$W/CTL.old" 2>&1 && "$W/CTL.bin/pred_ref" --expect-old >> "$W/CTL.old" 2>&1 && ok "CTL-UNFIXED: T-PRED's 'old' column holds in both trees" || bad "CTL-UNFIXED: the old column does not hold"
[ $P_RUN != 0 ] && [ $P_RUNR != 0 ] && grep -q "ALL ELEVEN sectors applied, generation 10" "$W/CTL.out.run" && ok "CTL-UNFIXED: T-RUN fails (generation 10 of 11), both trees" || bad "CTL-UNFIXED: T-RUN did not fail as expected"
bash "$HERE/run_repro.sh" "$W/CTL.bin" before > "$W/ctl.repro_before" 2>&1 && ok "CTL-UNFIXED: T-REPRO 'before' holds (the defect reproduces: generation 7/7/6)" || bad "CTL-UNFIXED: T-REPRO before"
bash "$HERE/run_repro.sh" "$W/CTL.bin" after  > "$W/ctl.repro_after" 2>&1 && bad "CTL-UNFIXED: T-REPRO 'after' PASSED on the unfixed build" || ok "CTL-UNFIXED: T-REPRO 'after' fails (killed)"
if [ $FULL = 1 ]; then
    bash "$HERE/run_sweep.sh" "$W/CTL.bin" fixed   > "$W/ctl.sweep" 2>&1 && bad "CTL-UNFIXED: T-SWEEP fixed form PASSED" || ok "CTL-UNFIXED: T-SWEEP (fixed form) fails (killed)"
    bash "$HERE/run_sweep.sh" "$W/CTL.bin" unfixed > "$W/ctl.sweep2" 2>&1 && ok "CTL-UNFIXED: the census reads 154 runs, 18 losses, 14 sessions" || bad "CTL-UNFIXED: the unfixed census"
    bash "$HERE/run_makedir.sh" "$W/CTL.bin" fixed > "$W/ctl.md" 2>&1 && bad "CTL-UNFIXED: T-MAKEDIR fixed form PASSED" || ok "CTL-UNFIXED: T-MAKEDIR (fixed form) fails (killed)"
    bash "$HERE/run_sweep.sh" "$W/ML0.bin" fixed   > "$W/ml0.sweep" 2>&1 && ok "ML0: T-SWEEP fixed passes" || bad "ML0: T-SWEEP"
    bash "$HERE/run_makedir.sh" "$W/ML0.bin" fixed > "$W/ml0.md" 2>&1 && ok "ML0: T-MAKEDIR fixed passes" || bad "ML0: T-MAKEDIR"
fi

# --- the single-edit mutants: <id>, description, the edit (applied to both trees unless said), the killers
mutant() {    # <id> <desc> <src edit old> <new> <ref edit old> <new> <pred ids (space-separated, regex ok)> <run?1/0>
    local id="$1" t="$W/${1}t"; mk_tree "$t"
    [ -n "$3" ] && edit "$t/$SRCF" "$3" "$4"
    [ -n "$5" ] && edit "$t/$REFF" "$5" "$6"
    variant "$id" "" "$t"
    local all=0
    for q in $7; do
        if killed_by "$W/$id.out.pred" "$q" && killed_by "$W/$id.out.predr" "$q" ; then :; else all=1; echo "     $q not failed in both trees"; fi
    done
    [ $all = 0 ] && [ -n "$7" ] && ok "$id: $2 - killed by T-PRED $7 (both trees)" || { [ -n "$7" ] && bad "$id: $2 - T-PRED did not fail on $7"; }
    if [ "$8" = 1 ]; then { [ $P_RUN != 0 ] && [ $P_RUNR != 0 ] && ok "$id: T-RUN fails in both trees" ; } || bad "$id: T-RUN survived (run $P_RUN / $P_RUNR)"; fi
}
mutant ML1 "saturation test < becomes <= (the unfixed behaviour)" "wspan_len < len &&" "wspan_len <= len &&" "wspan_len < len &&" "wspan_len <= len &&" "P1 P3 P12" 1
mutant ML2 "saturation test becomes wspan_len + 1u < len" "wspan_len < len &&" "wspan_len + 1u < len &&" "wspan_len < len &&" "wspan_len + 1u < len &&" "P7 P13" 0
mutant ML3 "the first clause removed altogether" "if ($CORR) {" "if (0 && ($CORR)) {" "if ($CORR) {" "if (0 && ($CORR)) {" "P6 P7 P13" 0
mutant ML4 "the seam clause removed" "if ((seam + 1u) < count) {" "if (0 && ((seam + 1u) < count)) {" "if ((seam + 1u) < count) {" "if (0 && ((seam + 1u) < count)) {" "P5 P10" 1
mutant ML5 "len replaced by the PAL constant 6334 in the saturation test" "wspan_len < len &&" "wspan_len < 6334u &&" "wspan_len < len &&" "wspan_len < 6334u &&" "P13" 0
mutant ML8 "the second clause's + 1u dropped (off by one)" "if ((seam + 1u) < count) {" "if (seam < count) {" "if ((seam + 1u) < count) {" "if (seam < count) {" "P9" 1

echo "== ML6: fixed in src/ only (the Reference unedited); ML7: fixed in reference/ only"
mk_tree "$W/ml6t"; edit "$W/ml6t/$REFF" "$CORR" "$OLD"; variant ML6 "" "$W/ml6t"
[ $P_PRED = 0 ] && [ $P_PREDR != 0 ] && [ $P_RUN = 0 ] && [ $P_RUNR != 0 ] && killed_by "$W/ML6.out.predr" P1 && ok "ML6: T-PRED and T-RUN fail in the Reference form only" || bad "ML6: pred $P_PRED/$P_PREDR run $P_RUN/$P_RUNR"
bash "$HERE/run_repro.sh" "$W/ML6.bin" after > "$W/ml6.repro" 2>&1 && bad "ML6: T-REPRO PASSED" || { ok "ML6: T-REPRO fails (the Reference form / the media-equality line)"; grep -q "media DIFFER\|ref:" "$W/ml6.repro" && ok "ML6: the failing lines include the Reference's or the media-equality line"; }
mk_tree "$W/ml7t"; edit "$W/ml7t/$SRCF" "$CORR" "$OLD"; variant ML7 "" "$W/ml7t"
[ $P_PRED != 0 ] && [ $P_PREDR = 0 ] && [ $P_RUN != 0 ] && [ $P_RUNR = 0 ] && killed_by "$W/ML7.out.pred" P1 && ok "ML7: T-PRED and T-RUN fail in the new-machine form only" || bad "ML7: pred $P_PRED/$P_PREDR run $P_RUN/$P_RUNR"
bash "$HERE/run_repro.sh" "$W/ML7.bin" after > "$W/ml7.repro" 2>&1 && bad "ML7: T-REPRO PASSED" || ok "ML7: T-REPRO fails (the new-machine form / the media-equality line)"

echo "== ML9: the Reference's patch altered in one byte (context), or the README row's sha256 - T-REFGUARD"
rm -rf "$W/g"; mkdir -p "$W/g/tests"; cp tests/check_reference_frozen.sh "$W/g/tests/"; cp -r reference "$W/g/reference"
guard9() { ( cd "$W/g" && GIT_DIR="$REPO/.git" bash tests/check_reference_frozen.sh ) > "$W/g.log" 2>&1; }
guard9 && ok "ML9 control: the guard passes on an unaltered scratch copy" || bad "ML9 control: the guard fails on an unaltered copy"
python3 -I - "$W/g/reference/corrections/R0531_last_sector.patch" <<'PY' || { echo "MUTANT PATTERN ABSENT in the patch"; exit 3; }
import sys
f = sys.argv[1]; t = open(f, encoding='utf-8').read()
old = "     uint32_t seam;\n"          # a context line of the hunk
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, "     uint32_t seem;\n", 1))
PY
guard9 && bad "ML9: the guard PASSED a patch altered in one context byte" || ok "ML9: a patch altered in one context byte is caught"
rm -rf "$W/g/reference"; cp -r reference "$W/g/reference"
sed -i 's/^\(| `corrections\/R0531_last_sector.patch` | `[0-9a-f]\{10\}\)[0-9a-f]/\1X/' "$W/g/reference/README.md"
grep -q 'R0531_last_sector.patch` | `[0-9a-f]\{10\}X' "$W/g/reference/README.md" || { echo "MUTANT PATTERN ABSENT in the README"; exit 3; }
guard9 && bad "ML9: the guard PASSED an altered README hash" || ok "ML9: an altered README row hash is caught"

if [ $fail = 0 ]; then echo "mutate_lost_sector: PASS (every mutant killed as named; ML0 passes)"; else echo "mutate_lost_sector: FAIL"; fi
exit $fail
