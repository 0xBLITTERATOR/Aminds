#!/usr/bin/env bash
# R0563 mutants (spec_rev2 section 5 "Mutants"; ADR-0023 Amendment A2). R0557's runner shape: each variant is built from a SCRATCH copy of
# src/, include/ and reference/ (never the repository); the same edit is made in both trees by pattern (exit 3 if the pattern is absent: a
# vacuous mutant is an error), and test_ipl_write_latency.c, always the repository's, is built against each tree's machine with the libraries'
# own flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds -Wframe-larger-than=4500000). Only the edited units are
# recompiled per variant; the other objects are compiled once from the unmutated copy. M0 (no edit) must pass in both trees; every other mutant
# must FAIL in both, on every case named; M10 is withdrawn (the field it mutated, cpu_req_valid, was dropped by Gate 1 revision 2: G2 C-8 (d)).
#   TMPDIR=<outside any git work tree> bash mutate_ipl_write_latency.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W=$(mktemp -d "${TMPDIR:-/tmp}/r0563_mut.XXXXXX"); trap 'rm -rf "$W"' EXIT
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
# the unmutated objects, once
mkdir -p "$W/base/tree" "$W/base/obj"
cp -r src include reference "$W/base/tree/"
for f in "$W"/base/tree/src/machine/*.c; do echo "$f"; done | xargs -P 3 -I{} sh -c "gcc $CF -I'$W/base/tree/include' -c '{}' -o '$W/base/obj/new_'\$(basename {} .c).o" || { echo "base build failed"; exit 2; }
for f in "$W"/base/tree/reference/src/machine/*.c; do echo "$f"; done | xargs -P 3 -I{} sh -c "gcc $CFR -I'$W/base/tree/reference/include' -c '{}' -o '$W/base/obj/ref_'\$(basename {} .c).o" || { echo "base build failed"; exit 2; }

build() {     # <tree> <out>: the edited units recompiled over the base objects, and the two test binaries
    local t="$1" o="$2" f b an=0 ar=0
    mkdir -p "$o"; cp "$W"/base/obj/*.o "$o/"
    # a changed header recompiles every unit of its tree (Gate 3: the first run recompiled changed .c files only, so the header mutants
    # M1 and M2 were never compiled in and "survived" - a runner bug, found and fixed)
    diff -rq "$t/include" "$W/base/tree/include" > /dev/null || an=1
    diff -rq "$t/reference/include" "$W/base/tree/reference/include" > /dev/null || ar=1
    for f in "$t"/src/machine/*.c; do b=$(basename "$f" .c); { [ $an = 0 ] && cmp -s "$f" "$W/base/tree/src/machine/$b.c"; } || gcc $CF -I"$t/include" -c "$f" -o "$o/new_$b.o" || return 1; done
    for f in "$t"/reference/src/machine/*.c; do b=$(basename "$f" .c); { [ $ar = 0 ] && cmp -s "$f" "$W/base/tree/reference/src/machine/$b.c"; } || gcc $CFR -I"$t/reference/include" -c "$f" -o "$o/ref_$b.o" || return 1; done
    gcc $CF -I"$t/include" "$HERE/test_ipl_write_latency.c" "$o"/new_*.o -lm -o "$o/t" || return 1
    gcc $CF -DR0563_TREE_REFERENCE -I"$t/reference/include" "$HERE/test_ipl_write_latency.c" "$o"/ref_*.o -lm -o "$o/t_ref" || return 1
}
kills() {     # <output file>: the starred case names that failed, one line
    sed -n 's/^  \[FAIL\] \*\*\* \(T[0-9A-Z-]*\): .*/\1/p' "$1" | sort -u | tr '\n' ' ' | sed 's/ $//'
}
variant() {   # <id> <description> <edit function> <killer case names...>
    local id="$1" desc="$2" fn="$3"; shift 3
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    "$fn" "$d/tree" || exit 3
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    "$d/bin/t" > "$d/out" 2>&1; local r1=$?
    "$d/bin/t_ref" > "$d/out_ref" 2>&1; local r2=$?
    if [ "$id" = M0 ]; then
        [ $r1 = 0 ] && [ $r2 = 0 ] && ok "M0 ($desc): passes in both trees" || bad "M0 FAILS (machine $r1, reference $r2)"
        rm -rf "$d"; return
    fi
    local k missing=""
    for k in "$@"; do
        grep -qF "[FAIL] *** $k:" "$d/out" || missing="$missing machine:$k"
        grep -qF "[FAIL] *** $k:" "$d/out_ref" || missing="$missing reference:$k"
    done
    if [ $r1 != 0 ] && [ $r2 != 0 ] && [ -z "$missing" ]; then
        ok "$id ($desc): KILLED in both trees by $* (measured, machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))"
    else
        bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing; measured machine: $(kills "$d/out"); reference: $(kills "$d/out_ref"))"
    fi
    rm -rf "$d"
}
CH() { echo "$1/src/machine/am_chipset.c $1/reference/src/machine/am_chipset.c"; }
MA() { echo "$1/src/machine/am_machine.c $1/reference/src/machine/am_machine.c"; }
CHH() { echo "$1/include/aminds/am_chipset.h $1/reference/include/aminds/am_chipset.h"; }

m_none() { :; }
m_l2()   { local f; for f in $(CHH "$1"); do edit "$f" '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u' '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 2u' || return 3; done; }
m_l4()   { local f; for f in $(CHH "$1"); do edit "$f" '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u' '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 4u' || return 3; done; }
m_rise() { local f; for f in $(CH "$1"); do edit "$f" '        *out_level = ipl_level_of(rq, en);
        return AM_OK;' '        *out_level = ipl_level_of(rq, en);
        if (*out_level > chipset->ipl) { *out_level = chipset->ipl; }   /* MUTANT M3: falls are not held */
        return AM_OK;' || return 3; done; }
m_pollcck() { local f; for f in $(MA "$1"); do edit "$f" 'sample = (machine->bus.cpu_req_end == machine->timing.cck) ? machine->bus.cpu_req_cck
                                                                : machine->timing.cck;' 'sample = machine->timing.cck;   /* MUTANT M4 */' || return 3; done; }
m_noaud() { local f; for f in $(CH "$1"); do edit "$f" '                ipl_note_write(chipset,
                               (uint16_t)(chipset->intreq & (uint16_t)~(uint16_t)(AM_CHIPSET_INT_AUD0 << channel)),
                               chipset->intena);' '                /* MUTANT M5: the AUDxDAT site does not note */' || return 3; done; }
m_nocop() { local f; for f in $(CH "$1"); do edit "$f" '        (void)am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2);
        return;' '        (void)am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2);
        chipset->ipl_hold_until = 0u; chipset->ipl_wr_req_mask = 0u; chipset->ipl_wr_ena_mask = 0u;   /* MUTANT M6: a Copper write is not noted */
        return;' || return 3; done; }
m_slot() { local f; for f in $(CH "$1"); do edit "$f" '        rq = (uint16_t)((chipset->intreq & (uint16_t)~chipset->ipl_wr_req_mask)
                        | (chipset->ipl_wr_req_old & chipset->ipl_wr_req_mask));
        en = (uint16_t)((chipset->intena & (uint16_t)~chipset->ipl_wr_ena_mask)
                        | (chipset->ipl_wr_ena_old & chipset->ipl_wr_ena_mask));' '        rq = chipset->ipl_wr_req_old;   /* MUTANT M7: the whole pre-write state, one slot (the research candidate) */
        en = chipset->ipl_wr_ena_old;' || return 3; done; }
m_reset() { local f; for f in $(CH "$1"); do edit "$f" '    chipset->ipl_hold_until = 0u;
    chipset->ipl_poll_cck = 0u;
    chipset->ipl_wr_req_mask = 0u;
    chipset->ipl_wr_req_old = 0u;
    chipset->ipl_wr_ena_mask = 0u;
    chipset->ipl_wr_ena_old = 0u;' '    /* MUTANT M8: the window survives the reset */' || return 3; done; }
m_stamp() { local f; for f in $(MA "$1"); do edit "$f" 'sample = (machine->bus.cpu_req_end == machine->timing.cck) ? machine->bus.cpu_req_cck
                                                                : machine->timing.cck;' 'sample = machine->bus.cpu_req_cck;   /* MUTANT M9: the step-end stamp is not consulted */' || return 3; done; }
m_level() { local f; for f in $(CH "$1"); do edit "$f" '    if (dreq == 0u && dena == 0u) {
        return;   /* the write changed no level bit */
    }' '    if (ipl_level_of(intreq_before, intena_before) == ipl_level_of(chipset->intreq, chipset->intena)) {
        return;   /* MUTANT M11: a level-changed test in place of the changed-bit test */
    }' || return 3; done; }
m_store() { local f; for f in $(CH "$1"); do edit "$f" '        *out_level = ipl_level_of(rq, en);
        return AM_OK;' '        *out_level = ipl_level_of(rq, en);
        ((am_chipset_t *)(uintptr_t)chipset)->ipl_poll_cck = sample_cck;   /* MUTANT M12: the read stores */
        return AM_OK;' || return 3; done; }
m_clock() { local f; for f in $(CH "$1"); do edit "$f" '    if (chipset->ipl_hold_until <= chipset->ipl_poll_cck) {
        /* a POLL has passed the old window' '    if (chipset->ipl_clock >= chipset->ipl_hold_until) {   /* MUTANT M13: revision 1 clock-based retire */
        /* a POLL has passed the old window' || return 3; done; }
m_order() { local f; for f in $(MA "$1"); do edit "$f" '    status = am_chipset_ipl_at(&machine->chipset, sample, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }
    status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' '    (void)am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);   /* MUTANT M14: the record before the read */
    status = am_chipset_ipl_at(&machine->chipset, sample, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }
    status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' || return 3; done; }
m_tick() { local f; for f in $(CH "$1"); do edit "$f" '    chipset->ipl_clock = timing->cck;' '    /* MUTANT M15: the clock copy is not stamped */' || return 3; done; }

variant M0  "no edit"                                                            m_none
variant M1  "L = 2"                                                              m_l2      T1
variant M2  "L = 4"                                                              m_l4      T3 T6
variant M3  "rises only: no hold on a fall"                                      m_rise    T2 T6
variant M4  "the sample is the poll's CCK, never the request"                    m_pollcck T1
variant M5  "the AUDxDAT site does not note"                                     m_noaud   T11
variant M6  "the Copper path does not note"                                      m_nocop   T10
variant M7  "the single old-level slot in place of the masks"                    m_slot    T4
variant M8  "the window is not cleared by reset"                                 m_reset   T7
variant M9  "the step-end stamp dropped (a stale request used)"                  m_stamp   T12
variant M11 "a level-changed test in place of the changed-bit test"              m_level   T5
variant M12 "am_chipset_ipl_at stores"                                           m_store   T-EQ
variant M13 "revision 1's clock-based retire restored"                           m_clock   T13
variant M14 "am_chipset_ipl_polled called before the read"                       m_order   T1
variant M15 "ipl_clock not stamped at the tick"                                  m_tick    T14

if [ $fail = 0 ]; then echo "R0563 MUTANTS: PASS"; else echo "R0563 MUTANTS: FAIL"; fi
exit $fail
