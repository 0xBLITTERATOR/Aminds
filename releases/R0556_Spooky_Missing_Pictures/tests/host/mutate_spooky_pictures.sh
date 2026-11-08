#!/usr/bin/env bash
# R0556 mutants (specs/spooky_pictures.md section 4; ADR-0036 A4.4 item 4, ADR-0026/ADR-0037 A2.4 item 5). R0549's runner shape: each
# variant is built from a SCRATCH copy of src/, include/ and reference/ (never the repository); the same edit is made in both trees by
# pattern (exit 3 if the pattern is absent: a vacuous mutant is an error) - the blitter and Agnus edits in src/machine/am_chipset.c and
# reference/src/machine/am_chipset.c, the Denise edits in src/machine/am_denise.c and reference/src/machine/am_chipset.c (the Reference has no
# am_denise.c) - and test_spooky_pictures.c, always the repository's, is built against each tree's machine library with the libraries' own
# flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds -Wframe-larger-than=4500000). M0 (no edit) must pass in both trees;
# every other mutant must fail in both, on every case named. For the B mutants, tests/check_blitter_structure.sh is also run on the variant's
# machine tree and its verdict printed (clause (6), the one D := C after C's advance); it is named as a killer only where it is one.
#   TMPDIR=<outside any git work tree> bash mutate_spooky_pictures.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
CF="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
CFR="$CF -Wframe-larger-than=4500000"
cd "$REPO" || exit 2

edit() {      # <file> <old> <new> : by pattern, the first occurrence, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
build() {     # <tree> <out>: both trees' library objects and the two test binaries
    local t="$1" o="$2" f
    mkdir -p "$o"
    for f in "$t"/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CF -I'$t/include' -c '{}' -o '$o/new_'\$(basename {} .c).o" || return 1
    for f in "$t"/reference/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CFR -I'$t/reference/include' -c '{}' -o '$o/ref_'\$(basename {} .c).o" || return 1
    gcc $CF -I"$t/include" "$HERE/test_spooky_pictures.c" "$o"/new_*.o -lm -o "$o/tsp" || return 1
    gcc $CF -DR0556_TREE_REFERENCE -I"$t/reference/include" "$HERE/test_spooky_pictures.c" "$o"/ref_*.o -lm -o "$o/tsp_ref" || return 1
}
kills() {     # <output file>: the starred case names that failed, one line
    sed -n 's/^  \[FAIL\] \*\*\* \(T-[A-Z0-9-]*\):.*/\1/p' "$1" | sort -u | tr '\n' ' ' | sed 's/ $//'
}
structural() {  # <tree>: clause (6) of check_blitter_structure.sh on the variant's machine tree
    mkdir -p "$1/tests"; cp "$REPO/tests/check_blitter_structure.sh" "$1/tests/"
    if ( cd "$1" && bash tests/check_blitter_structure.sh ) > "$1/structure.out" 2>&1; then echo "passes"; else echo "FAILS ($(grep -c '\[FAIL\]' "$1/structure.out") clause(s))"; fi
}
variant() {   # <id> <description> <edit function> <killer case names...>
    local id="$1" desc="$2" fn="$3"; shift 3
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    "$fn" "$d/tree" || exit 3
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/bin/tsp" > "$d/out" 2>&1; local r1=$?
    "$d/bin/tsp_ref" > "$d/out_ref" 2>&1; local r2=$?
    local st=""
    case "$id" in MB*) st="; check_blitter_structure.sh on the machine tree: $(structural "$d/tree")";; esac
    if [ "$id" = M0 ]; then
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "M0 ($desc): passes in both trees$st" || bad "M0 FAILS (machine $r1, reference $r2)"
        return
    fi
    local k missing=""
    for k in "$@"; do
        grep -qF "[FAIL] *** $k:" "$d/out" || missing="$missing machine:$k"
        grep -qF "[FAIL] *** $k:" "$d/out_ref" || missing="$missing reference:$k"
    done
    if [ $r1 != 0 ] && [ $r2 != 0 ] && [ -z "$missing" ]; then
        ok "$id ($desc): KILLED in both trees by $* (measured, machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))$st"
    else
        bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing; measured machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))$st"
    fi
}
CH() { echo "$1/src/machine/am_chipset.c $1/reference/src/machine/am_chipset.c"; }       # the blitter and Agnus file in each tree
DN() { echo "$1/src/machine/am_denise.c $1/reference/src/machine/am_chipset.c"; }        # Denise's file in each tree

END_OLD='    chipset->blt_pt[3] = chipset->blt_pt[2];
}'
WRITE_OLD='    if ((con0 & BLT_USEC) != 0u
            && !(((con1 & BLT_SING) != 0u) && chipset->blt_line_dot_done != 0u)) {'
REMAP_OLD='    if (bpu == 7u && !hires) {
        bpu = 4u;
    }
    chipset->bpl_claimed = 0u;'
GATE_OLD='                && bpu != 0u && bpu != 7u
                && bpl_vertical_open(chipset, timing->vpos);'

m0()  { :; }
mb1() { local f; for f in $(CH "$1"); do edit "$f" "$END_OLD" '}' || return 1; done; }
mb2() { local f; for f in $(CH "$1"); do edit "$f" "$END_OLD" '}' && edit "$f" "$WRITE_OLD" "    chipset->blt_pt[3] = chipset->blt_pt[2];
$WRITE_OLD" || return 1; done; }
mb3() { local f; for f in $(CH "$1"); do edit "$f" "$END_OLD" '}' && edit "$f" '            chipset->blt_line_dot_done = 0u;    /* a new scan line - ONEDOT */' '            chipset->blt_line_dot_done = 0u;    /* a new scan line - ONEDOT */
            chipset->blt_pt[3] = chipset->blt_pt[2];' || return 1; done; }
mb4() { local f; for f in $(CH "$1"); do edit "$f" "$END_OLD" '    if (wrote) { chipset->blt_pt[3] = chipset->blt_pt[2]; }
}' && edit "$f" '    int i;

    if (d != 0u) { chipset->blt_zero = 0u; }' '    int i;
    int wrote = 0;

    if (d != 0u) { chipset->blt_zero = 0u; }' && edit "$f" '        (void)am_memory_storage_write16(storage, chipset->blt_pt[3], d);
        chipset->blt_line_dot_done = 1u;' '        (void)am_memory_storage_write16(storage, chipset->blt_pt[3], d);
        wrote = 1;
        chipset->blt_line_dot_done = 1u;' || return 1; done; }
mb5() { local f; for f in $(CH "$1"); do edit "$f" "$END_OLD" '    if ((uint16_t)(chipset->blt_row + 1u) < chipset->blt_height) { chipset->blt_pt[3] = chipset->blt_pt[2]; }
}' || return 1; done; }
ma1() { local f; for f in $(CH "$1"); do edit "$f" "$REMAP_OLD" '    chipset->bpl_claimed = 0u;' && edit "$f" "$GATE_OLD" '                && bpu != 0u && (bpu != 7u || !hires)
                && bpl_vertical_open(chipset, timing->vpos);' || return 1; done; }
ma2() { local f; for f in $(DN "$1"); do edit "$f" 'unsigned shown = (bpu == 7u) ? (hires ? 0u : 6u) : (unsigned)bpu;' 'unsigned shown = (bpu == 7u) ? (hires ? 0u : 4u) : (unsigned)bpu;' || return 1; done; }
ma3() { local f; for f in $(CH "$1"); do edit "$f" "$REMAP_OLD" '    if (bpu == 7u) {
        bpu = 4u;
    }
    chipset->bpl_claimed = 0u;' || return 1; done; }
ma4() { local f; for f in $(DN "$1"); do edit "$f" '    if (!homod && (bpu == 6u || (bpu == 7u && !hires))) {
        return 3u;' '    if (!homod && bpu == 6u) {
        return 3u;' || return 1; done; }
ma5() { local f; for f in $(DN "$1"); do edit "$f" '    if (homod && !hires && bpu >= 5u) {
        return 2u;' '    if (homod && !hires && (bpu == 5u || bpu == 6u)) {
        return 2u;' || return 1; done; }
ma6() { local f; for f in $(CH "$1"); do edit "$f" "$REMAP_OLD" '    {
        static int mutant_lores7_line = 0;     /* MA6: a lores 7 seen in the line latches the remap until hpos 0 */
        if (hpos == 0u) { mutant_lores7_line = 0; }
        if (bpu == 7u && !hires) { mutant_lores7_line = 1; }
        if ((bpu == 7u && !hires) || (mutant_lores7_line && bpu == 6u && !hires)) {
            bpu = 4u;
        }
    }
    chipset->bpl_claimed = 0u;' || return 1; done; }

echo "== R0556 mutants (both trees; TMPDIR=${TMPDIR:-/tmp})"
variant M0  "the unedited copy, the control" m0
variant MB1 "D not reassigned (A1)" mb1 T-STEEP T-SHALLOW T-SING T-READBACK T-ONEPX T-NOUSEC
variant MB2 "D := C before the pixel's write (pixel 0 at C)" mb2 T-STEEP
variant MB3 "D := C only on vertical steps" mb3 T-SHALLOW
variant MB4 "D := C only when the pixel was written" mb4 T-NOUSEC
variant MB5 "D := C omitted at the last pixel" mb5 T-ONEPX
variant MA1 "planes 5 and 6 fetched in lores BPU 7 (clamp-to-6)" ma1 T-A7-SLOTS T-EDGE-67
variant MA2 "lores BPU 7 shows four planes (5 and 6 masked)" ma2 T-HAM7 T-EHB7 T-DPF7 T-COLL7
variant MA3 "hires BPU 7 fetching (the remap in hires too)" ma3 T-A7-HIRES T-EDGE-7H
variant MA4 "EHB not enabled at BPU 7" ma4 T-EHB7
variant MA5 "HAM disabled at BPU 7 (BPU 5 or 6 only)" ma5 T-HAM7
variant MA6 "mid-line 7 -> 6 not restarting (the remap latched per line)" ma6 T-EDGE-76
if [ $fail = 0 ]; then echo "R0556 MUTANTS: ALL KILLED, CONTROL PASSES"; else echo "R0556 MUTANTS: FAIL"; fi
exit $fail
