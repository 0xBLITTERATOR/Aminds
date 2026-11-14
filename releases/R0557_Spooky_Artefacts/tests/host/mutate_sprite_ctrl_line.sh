#!/usr/bin/env bash
# R0557 mutants (specs/test_sprite_control_line.md "Mutants"; ADR-0028 A1.6 item 2). R0549's runner shape: each
# variant is built from a SCRATCH copy of src/, include/ and reference/ (never the repository); the same edit is made in both trees by
# pattern (exit 3 if the pattern is absent: a vacuous mutant is an error) - the blitter and Agnus edits in src/machine/am_chipset.c and
# reference/src/machine/am_chipset.c, the Denise edits in src/machine/am_denise.c and reference/src/machine/am_chipset.c (the Reference has no
# am_denise.c) - and test_sprite_ctrl_line.c, always the repository's, is built against each tree's machine library with the libraries' own
# flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds -Wframe-larger-than=4500000). M0 (no edit) must pass in both trees;
# every other mutant must fail in both, on every case named; an EQUIVALENT mutant (prefix E) must PASS in both, and the reason is the notes'.
#   TMPDIR=<outside any git work tree> bash mutate_sprite_ctrl_line.sh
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
    gcc $CF -I"$t/include" "$HERE/test_sprite_ctrl_line.c" "$o"/new_*.o -lm -o "$o/tsc" || return 1
    gcc $CF -DR0557_TREE_REFERENCE -I"$t/reference/include" "$HERE/test_sprite_ctrl_line.c" "$o"/ref_*.o -lm -o "$o/tsc_ref" || return 1
}
kills() {     # <output file>: the starred case names that failed, one line
    sed -n 's/^  \[FAIL\] \*\*\* \(T[0-9]*[a-c]*\) .*/\1/p' "$1" | sort -u | tr '\n' ' ' | sed 's/ $//'
}
variant() {   # <id> <description> <edit function> <killer case names...>
    local id="$1" desc="$2" fn="$3"; shift 3
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    "$fn" "$d/tree" || exit 3
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/bin/tsc" > "$d/out" 2>&1; local r1=$?
    "$d/bin/tsc_ref" > "$d/out_ref" 2>&1; local r2=$?
    local st=""
    if [ "$id" = M0 ]; then
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "M0 ($desc): passes in both trees$st" || bad "M0 FAILS (machine $r1, reference $r2)"
        return
    fi
    case "$id" in E*)
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "$id ($desc): EQUIVALENT - passes in both trees, as predicted" || bad "$id ($desc) was predicted equivalent and is KILLED (machine rc $r1, reference rc $r2; measured machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))"
        return;; esac
    local k missing=""
    for k in "$@"; do
        grep -qF "[FAIL] *** $k " "$d/out" || missing="$missing machine:$k"
        grep -qF "[FAIL] *** $k " "$d/out_ref" || missing="$missing reference:$k"
    done
    if [ $r1 != 0 ] && [ $r2 != 0 ] && [ -z "$missing" ]; then
        ok "$id ($desc): KILLED in both trees by $* (measured, machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))$st"
    else
        bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing; measured machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))$st"
    fi
}
CH() { echo "$1/src/machine/am_chipset.c $1/reference/src/machine/am_chipset.c"; }       # Agnus's file in each tree

RET_OLD='    if (timing->vpos < ((timing->standard == AM_TIMING_STANDARD_PAL) ? AM_CHIPSET_SPR_CTRL_LINE_PAL
                                                                       : AM_CHIPSET_SPR_CTRL_LINE_NTSC)) {
        return;
    }
'
RETC="
    /* CC-21 rev 2 clause (2) (R0557, ADR-0028 A1 D-A1.2 (2), S3 b): nothing happens on the lines before the field's control line
     * - no fetch, no pointer advance, no state change, no slot taken. The reset above stays at the vpos 0 -> 1 boundary. */
$RET_OLD"
RESET_OLD='    if (timing->hpos == 0u && timing->vpos == 1u) {
        unsigned n;

        for (n = 0u; n < 8u; n++) {
            chipset->spr_state[n] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
        }
    }
'
GATE_OLD='    if ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_SPREN))
            != (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_SPREN)) {
        return;
    }
'
OWNER_OLD='    if (!spr_slot_owner(timing->hpos, &channel, &slot_b)) {
        return;
    }
'
TAKEN_OLD='    if (can_fetch) {
        chipset->dma_slot_taken = 1u;
    }
'
CANF_OLD='    can_fetch = (timing->vpos != 0u)
                && chipset->bpl_claimed == 0u'

m_const24() { local f; for f in $(CH "$1"); do edit "$f" 'AM_CHIPSET_SPR_CTRL_LINE_PAL  25u' 'AM_CHIPSET_SPR_CTRL_LINE_PAL  24u' || return 3; done; }
m_const26() { local f; for f in $(CH "$1"); do edit "$f" 'AM_CHIPSET_SPR_CTRL_LINE_PAL  25u' 'AM_CHIPSET_SPR_CTRL_LINE_PAL  26u' || return 3; done; }
m_eq24()    { local f; for f in $(CH "$1"); do edit "$f" "$RET_OLD" '    if (timing->vpos == 24u) {
        return;
    }
' || return 3; done; }
m_inverted() { local f; for f in $(CH "$1"); do edit "$f" '(timing->standard == AM_TIMING_STANDARD_PAL) ? AM_CHIPSET_SPR_CTRL_LINE_PAL' '(timing->standard != AM_TIMING_STANDARD_PAL) ? AM_CHIPSET_SPR_CTRL_LINE_PAL' || return 3; done; }
m_nostd()   { local f; for f in $(CH "$1"); do edit "$f" "$RET_OLD" '    if (timing->vpos < AM_CHIPSET_SPR_CTRL_LINE_PAL) {
        return;
    }
' || return 3; done; }
m_beforereset() { local f; for f in $(CH "$1"); do edit "$f" "$RETC" "" || return 3; edit "$f" "$RESET_OLD" "$RET_OLD$RESET_OLD" || return 3; done; }
m_aftertaken() { local f; for f in $(CH "$1"); do edit "$f" "$RETC" "" || return 3; edit "$f" "$TAKEN_OLD" "$TAKEN_OLD$RET_OLD" || return 3; done; }
m_resetgate() { local f; for f in $(CH "$1"); do edit "$f" "$RESET_OLD" "" || return 3; edit "$f" "$GATE_OLD" "$GATE_OLD$RESET_OLD" || return 3; done; }
e_beforeowner() { local f; for f in $(CH "$1"); do edit "$f" "$RETC" "" || return 3; edit "$f" "$OWNER_OLD" "$RET_OLD$OWNER_OLD" || return 3; done; }
e_beforegate() { local f; for f in $(CH "$1"); do edit "$f" "$RETC" "" || return 3; edit "$f" "$GATE_OLD" "$RET_OLD$GATE_OLD" || return 3; done; }
e_line0term() { local f; for f in $(CH "$1"); do edit "$f" "$CANF_OLD" '    can_fetch = chipset->bpl_claimed == 0u' || return 3; done; }
m_none() { :; }

variant M0  "no edit"                                                                m_none
variant M1  "the constant 24"                                                        m_const24    T1 T5c
variant M2  "the constant 26 (the same mutant as vpos <= 25)"                        m_const26    T2 T6c
variant M3  "vpos == 24u: the return fires on line 24 only"                          m_eq24       T1 T5c
variant M4  "the standard test inverted"                                             m_inverted   T1 T11
variant M5  "the standard test removed: NTSC takes PAL's line"                       m_nostd      T11
variant M6  "the return before the vpos 0 -> 1 reset block"                          m_beforereset T1 T8
variant M7  "the return after dma_slot_taken = 1u"                                   m_aftertaken T5c
variant M8  "the 0 -> 1 reset moved behind the DMACON gate"                          m_resetgate  T10
variant E1  "the return before the slot-owner test"                                  e_beforeowner
variant E2  "the return before the DMACON gate (after the reset)"                    e_beforegate
variant E3  "can_fetch's line-0 term removed (dead since the early return; S3 b)"    e_line0term

if [ $fail = 0 ]; then echo "R0557 MUTANTS: PASS"; else echo "R0557 MUTANTS: FAIL"; fi
exit $fail
