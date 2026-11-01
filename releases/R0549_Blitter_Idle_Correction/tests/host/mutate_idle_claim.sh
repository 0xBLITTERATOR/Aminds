#!/usr/bin/env bash
# R0549 mutants (specs/blitter_idle.md section 2). Each variant is built from a SCRATCH copy of src/, include/ and reference/ (never the
# repository): the same edit is made to src/machine/am_chipset.c and to reference/src/machine/am_chipset.c, by pattern (exit 3 if the
# pattern is absent: a vacuous mutant is an error), and test_idle_claim.c - always the repository's - is built against each tree's machine
# library with the libraries' own flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds -Wframe-larger-than=4500000).
# M0 (no edit) must pass in both trees; every other mutant must fail in both, on the cases named. M6 (Gate 2 C2, 2026-11-01) is form (ii)
# of blind review 1's B2, the form Francesco did not choose ("B2 i"): T-REL's pinned duration kills it.
#   mutate_idle_claim.sh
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

edit() {      # <file> <old> <new> : by pattern, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
build() {     # <tree> <out>: libraries of both trees and the two test binaries
    local t="$1" o="$2" f
    mkdir -p "$o"
    for f in "$t"/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CF -I'$t/include' -c '{}' -o '$o/new_'\$(basename {} .c).o" || return 1
    for f in "$t"/reference/src/machine/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $CFR -I'$t/reference/include' -c '{}' -o '$o/ref_'\$(basename {} .c).o" || return 1
    gcc $CF -I"$t/include" "$HERE/test_idle_claim.c" "$o"/new_*.o -lm -o "$o/tic" || return 1
    gcc $CF -DR0549_TREE_REFERENCE -I"$t/reference/include" "$HERE/test_idle_claim.c" "$o"/ref_*.o -lm -o "$o/tic_ref" || return 1
}
CLAIM='        blt_step(chipset, storage, changed);
        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE
                                          || line_d) ? 1u : 0u);'
LINED='        int line_d = ((chipset->blt_con1 & BLT_LINE) != 0u) && (chipset->blt_seq_pos == 3u);
'
variant() {   # <id> <description> <edit function> <killer case names...>
    local id="$1" desc="$2" fn="$3"; shift 3
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    for f in "$d/tree/src/machine/am_chipset.c" "$d/tree/reference/src/machine/am_chipset.c"; do "$fn" "$f"; done
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/bin/tic" > "$d/out" 2>&1; local r1=$?
    "$d/bin/tic_ref" > "$d/out_ref" 2>&1; local r2=$?
    if [ "$id" = M0 ]; then
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "M0 ($desc): passes in both trees" || bad "M0 FAILS (machine $r1, reference $r2)"
        return
    fi
    local k missing=""
    for k in "$@"; do
        grep -q "\[FAIL\] \*\*\* $k" "$d/out" || missing="$missing machine:$k"
        grep -q "\[FAIL\] \*\*\* $k" "$d/out_ref" || missing="$missing reference:$k"
    done
    if [ $r1 != 0 ] && [ $r2 != 0 ] && [ -z "$missing" ]; then
        ok "$id ($desc): KILLED in both trees by $*"
    else
        bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing)"
    fi
}
m0() { :; }
m1() { edit "$1" "$CLAIM" '        blt_step(chipset, storage, changed);
        chipset->blt_claimed = 1u; (void)line_d;'; }
m2() { edit "$1" "$CLAIM" '        blt_step(chipset, storage, changed);
        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_D
                                          || line_d) ? 1u : 0u);'; }
m3() { edit "$1" "$LINED" '        int line_d;
' && edit "$1" "$CLAIM" '        blt_step(chipset, storage, changed);
        line_d = ((chipset->blt_con1 & BLT_LINE) != 0u) && (chipset->blt_seq_pos == 3u);
        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE
                                          || line_d) ? 1u : 0u);'; }
m4() { edit "$1" "$CLAIM" '        blt_step(chipset, storage, changed);
        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE) ? 1u : 0u); (void)line_d;'; }
REL='        chipset->blt_deny_count = 0u;
        chipset->blt_released = 1u;
        release = 1;            /* the released cycle - node012B */
    }'
m6() { edit "$1" "$REL" '        chipset->blt_deny_count = 0u;
        if (chipset->blt_seq[chipset->blt_seq_pos] != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE) {
            chipset->blt_released = 1u;
            release = 1;
        }
    }'; }
m5() { edit "$1" "$CLAIM" '        chipset->blt_claimed = (uint8_t)((chipset->blt_seq[chipset->blt_seq_pos] != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE
                                          || line_d) ? 1u : 0u);
        blt_step(chipset, storage, changed);'; }

echo "== R0549 mutants of blt_tick's claim (both trees)"
variant M0 "the unedited copy, the control" m0
variant M1 "C-BL1 restored: every step claims" m1 "T-IDLE1" "T-IDLE0" "T-DONLY" "T-LINE: the two middle"
variant M2 "only a D transfer claims" m2 "T-ABCD"
variant M3 "the LINE position read after blt_step" m3 "T-LINE / T-ORDER"
variant M4 "C-BL24 dropped: no LINE D exception" m4 "T-LINE / T-ORDER"
variant M5 "the claim made from the template entry before the step" m5 "T-IDLE1" "T-IDLE0"
variant M6 "form (ii) of Gate 2 B2: no release on an IDLE entry, the idle step runs (C-BL25 refused)" m6 "T-REL: with the 68000"
if [ $fail = 0 ]; then echo "R0549 MUTANTS: ALL KILLED, CONTROL PASSES"; else echo "R0549 MUTANTS: FAIL"; fi
exit $fail
