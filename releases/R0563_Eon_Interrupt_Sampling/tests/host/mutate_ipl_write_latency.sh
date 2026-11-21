#!/usr/bin/env bash
# R0563 mutants (spec_rev2 section 5 "Mutants"; ADR-0023 Amendment A2). R0557's runner shape: each variant is built from a SCRATCH copy of
# src/, include/ and reference/ (never the repository); the same edit is made in both trees by pattern (exit 3 if the pattern is absent: a
# vacuous mutant is an error), and test_ipl_write_latency.c, always the repository's, is built against each tree's machine with the libraries'
# own flags (-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds -Wframe-larger-than=4500000). Only the edited units are
# recompiled per variant; the other objects are compiled once from the unmutated copy. M0 (no edit) must pass in both trees; every other mutant
# must FAIL in both, on every case named; M10 is withdrawn (the field it mutated, cpu_req_valid, was dropped by Gate 1 revision 2: G2 C-8 (d)).
# [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"; spec_delta 3.5): the two trees
#  no longer carry the same text (his Q2 a), so an edit is made by pattern IN EACH TREE'S OWN TEXT; M0-M15 still run in both trees, with
#  the new tree's forms where a field it no longer has is named (M8: the reset's five window lines; M12: the read stores into
#  ipl_hold_until; M13: the merge test compares ipl_clock_src->cck; M15: ipl_clock_src is not attached) and where the poll's text moved
#  into its slow path (M4, M9, M14). New mutants A3-1..A3-6 edit the new tree only. Each variant now also runs both builds' equiv mode
#  (T-EQUIV) and the two trees' trace comparison (run_ipl_diff.sh: a failing case is the killer "T-DIFF:<case>"). An A2 mutant must still
#  fail in both trees on every case named; an A3 mutant must be killed in the new tree, and its named killers are PREDICTIONS (spec 3.5):
#  the measured killers are printed, and a prediction not met is reported, not hidden.]
# [R0563 Gate 3 on addendum D-A3.8 (A3.3) to Amendment A3 (RATIFIED by Francesco 2026-11-21, "a: ratifico (Recommended)"), item 3: every
#  variant now also runs T-TEXT, check_ipl_text.sh copied into the variant's scratch tree and run from its own path there (its ROOT is derived
#  from its location, so it reads the mutated tree); a failing T-TEXT is the killer "T-TEXT". M0 must pass it too. Two new mutants, the new
#  tree only, must be killed by T-TEXT: A3-7, A3's one-line wrapper restored in derive_ipl (the text the board sitting read late; no
#  behaviour test can see it), and A3-8, revision 2's mutant, derive_ipl's loop bound 14u -> 13u (the behaviour tests' killers printed as
#  measured). 2026-11-21.]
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
kills() {     # <output file>...: the starred case names that failed, and T-DIFF's failing cases, one line
    { sed -n 's/^  \[FAIL\] \*\*\* \(T[0-9A-Z-]*\): .*/\1/p' "$@"; sed -n 's/^  \[FAIL\] \(T[0-9]*\|RND[0-9]\): .*/T-DIFF:\1/p' "$@"; } | sort -u | tr '\n' ' ' | sed 's/ $//'
}
runall() {    # <bin dir> <out dir> <tree>: the main runs, the equiv runs, the trace comparison and T-TEXT; their exit codes in rc.*
    local b="$1" o="$2" tr="$3" tt="$3/releases/R0563_Eon_Interrupt_Sampling/tests/host"
    "$b/t" > "$o/out" 2>&1; echo $? > "$o/rc.t"
    "$b/t_ref" > "$o/out_ref" 2>&1; echo $? > "$o/rc.tr"
    "$b/t" equiv > "$o/eq" 2>&1; echo $? > "$o/rc.e"
    "$b/t_ref" equiv > "$o/eq_ref" 2>&1; echo $? > "$o/rc.er"
    bash "$HERE/run_ipl_diff.sh" "$b/t" "$b/t_ref" > "$o/diff" 2>&1; echo $? > "$o/rc.d"
    mkdir -p "$tt"; cp "$HERE/check_ipl_text.sh" "$tt/"   # T-TEXT on the variant's own tree (D-A3.8 item 3)
    bash "$tt/check_ipl_text.sh" > "$o/text" 2>&1; echo $? > "$o/rc.x"
    grep -q "^check_ipl_text: " "$o/text" || echo 9 > "$o/rc.x"   # it must have run to its verdict
}
variant() {   # <id> <scope: both|new> <description> <edit function> <killer case names...>
    local id="$1" scope="$2" desc="$3" fn="$4"; shift 4
    local d="$W/$id"
    mkdir -p "$d/tree"; cp -r src include reference "$d/tree/"
    "$fn" "$d/tree" || exit 3
    build "$d/tree" "$d/bin" > "$d/build.log" 2>&1 || { echo "build of $id failed:"; tail -5 "$d/build.log"; exit 2; }
    runall "$d/bin" "$d" "$d/tree"
    local r1 r2 re rer rd rx; r1=$(cat "$d/rc.t"); r2=$(cat "$d/rc.tr"); re=$(cat "$d/rc.e"); rer=$(cat "$d/rc.er"); rd=$(cat "$d/rc.d"); rx=$(cat "$d/rc.x")
    local mk rk; mk=$(kills "$d/out" "$d/eq" "$d/diff"); rk=$(kills "$d/out_ref" "$d/eq_ref")
    [ "$rx" != 0 ] && mk=$(echo "$mk T-TEXT" | sed 's/^ //')
    if [ "$id" = M0 ]; then
        [ "$r1$r2$re$rer$rd$rx" = 000000 ] && ok "M0 ($desc): passes in both trees (main, equiv, trace comparison, T-TEXT)" \
          || bad "M0 FAILS (machine $r1, reference $r2, equiv $re/$rer, diff $rd, T-TEXT $rx)"
        rm -rf "$d"; return
    fi
    local k missing=""
    if [ "$scope" = both ]; then
        for k in "$@"; do
            grep -qF "[FAIL] *** $k:" "$d/out" || missing="$missing machine:$k"
            grep -qF "[FAIL] *** $k:" "$d/out_ref" || missing="$missing reference:$k"
        done
        if [ "$r1" != 0 ] && [ "$r2" != 0 ] && [ -z "$missing" ]; then
            ok "$id ($desc): KILLED in both trees by $* (measured, machine: $mk; reference: $rk)"
        else
            bad "$id ($desc) survives or is not killed by the named cases (machine rc $r1, reference rc $r2;$missing; measured machine: $mk; reference: $rk)"
        fi
    else
        for k in "$@"; do
            case " $mk " in *" $k "*) ;; *) missing="$missing $k";; esac
        done
        if [ "$r1" != 0 ] || [ "$re" != 0 ] || [ "$rd" != 0 ] || [ "$rx" != 0 ]; then
            if [ -z "$missing" ]; then ok "$id ($desc): KILLED in the new tree (measured: $mk; predicted $*: all met; the Reference build is unedited: main $r2, equiv $rer)"
            else ok "$id ($desc): KILLED in the new tree (measured: $mk; predicted $*: NOT MET:$missing - recorded; the Reference build is unedited: main $r2, equiv $rer)"; fi
        else
            bad "$id ($desc) SURVIVES in the new tree (main $r1, equiv $re, diff $rd, T-TEXT $rx; predicted $*)"
        fi
    fi
    rm -rf "$d"
}
CH() { echo "$1/src/machine/am_chipset.c $1/reference/src/machine/am_chipset.c"; }
MA() { echo "$1/src/machine/am_machine.c $1/reference/src/machine/am_machine.c"; }
CHH() { echo "$1/include/aminds/am_chipset.h $1/reference/include/aminds/am_chipset.h"; }
NCH() { echo "$1/src/machine/am_chipset.c"; }; RCH() { echo "$1/reference/src/machine/am_chipset.c"; }
NMA() { echo "$1/src/machine/am_machine.c"; }; RMA() { echo "$1/reference/src/machine/am_machine.c"; }

m_none() { :; }
m_l2()   { local f; for f in $(CHH "$1"); do edit "$f" '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u' '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 2u' || return 3; done; }
m_l4()   { local f; for f in $(CHH "$1"); do edit "$f" '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u' '#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 4u' || return 3; done; }
m_rise() { local f; for f in $(CH "$1"); do edit "$f" '        *out_level = ipl_level_of(rq, en);
        return AM_OK;' '        *out_level = ipl_level_of(rq, en);
        if (*out_level > chipset->ipl) { *out_level = chipset->ipl; }   /* MUTANT M3: falls are not held */
        return AM_OK;' || return 3; done; }
SAMPLE_REF='sample = (machine->bus.cpu_req_end == machine->timing.cck) ? machine->bus.cpu_req_cck
                                                                : machine->timing.cck;'
SAMPLE_NEW='sample = (machine->bus.cpu_req_end == machine->timing.cck) ? machine->bus.cpu_req_cck
                                                                    : machine->timing.cck;'
m_pollcck() { edit "$(NMA "$1")" "$SAMPLE_NEW" 'sample = machine->timing.cck;   /* MUTANT M4 */' || return 3; edit "$(RMA "$1")" "$SAMPLE_REF" 'sample = machine->timing.cck;   /* MUTANT M4 */' || return 3; }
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
m_reset() { edit "$(RCH "$1")" '    chipset->ipl_hold_until = 0u;
    chipset->ipl_poll_cck = 0u;
    chipset->ipl_wr_req_mask = 0u;
    chipset->ipl_wr_req_old = 0u;
    chipset->ipl_wr_ena_mask = 0u;
    chipset->ipl_wr_ena_old = 0u;' '    /* MUTANT M8: the window survives the reset */' || return 3
    edit "$(NCH "$1")" '     * deliberately not touched here, as am_bus_reset leaves bus->timing.] */
    chipset->ipl_hold_until = 0u;
    chipset->ipl_wr_req_mask = 0u;
    chipset->ipl_wr_req_old = 0u;
    chipset->ipl_wr_ena_mask = 0u;
    chipset->ipl_wr_ena_old = 0u;' '     * deliberately not touched here, as am_bus_reset leaves bus->timing.] */
    /* MUTANT M8: the window survives the reset */' || return 3; }
m_stamp() { edit "$(NMA "$1")" "$SAMPLE_NEW" 'sample = machine->bus.cpu_req_cck;   /* MUTANT M9: the step-end stamp is not consulted */' || return 3
    edit "$(RMA "$1")" "$SAMPLE_REF" 'sample = machine->bus.cpu_req_cck;   /* MUTANT M9: the step-end stamp is not consulted */' || return 3; }
m_level() { local f; for f in $(CH "$1"); do edit "$f" '    if (dreq == 0u && dena == 0u) {
        return;   /* the write changed no level bit */
    }' '    if (ipl_level_of(intreq_before, intena_before) == ipl_level_of(chipset->intreq, chipset->intena)) {
        return;   /* MUTANT M11: a level-changed test in place of the changed-bit test */
    }' || return 3; done; }
m_store() { edit "$(RCH "$1")" '        *out_level = ipl_level_of(rq, en);
        return AM_OK;' '        *out_level = ipl_level_of(rq, en);
        ((am_chipset_t *)(uintptr_t)chipset)->ipl_poll_cck = sample_cck;   /* MUTANT M12: the read stores */
        return AM_OK;' || return 3
    edit "$(NCH "$1")" '        *out_level = ipl_level_of(rq, en);
        return AM_OK;' '        *out_level = ipl_level_of(rq, en);
        ((am_chipset_t *)(uintptr_t)chipset)->ipl_hold_until = sample_cck;   /* MUTANT M12 (A3 form): the read stores into the sentinel */
        return AM_OK;' || return 3; }
m_clock() { edit "$(RCH "$1")" '    if (chipset->ipl_hold_until <= chipset->ipl_poll_cck) {
        /* a POLL has passed the old window' '    if (chipset->ipl_clock >= chipset->ipl_hold_until) {   /* MUTANT M13: revision 1 clock-based retire */
        /* a POLL has passed the old window' || return 3
    edit "$(NCH "$1")" '    if (chipset->ipl_hold_until == 0u) {
        /* no window open' '    if (chipset->ipl_clock_src->cck >= chipset->ipl_hold_until) {   /* MUTANT M13 (A3 form): the clock-based retire */
        /* no window open' || return 3; }
m_order() { edit "$(RMA "$1")" '    status = am_chipset_ipl_at(&machine->chipset, sample, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }
    status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' '    (void)am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);   /* MUTANT M14: the record before the read */
    status = am_chipset_ipl_at(&machine->chipset, sample, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }
    status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' || return 3
    edit "$(NMA "$1")" '        status = am_chipset_ipl_at(&machine->chipset, sample, &level);
        if (status != AM_OK) {
            return status; /* nothing has moved yet: no time charged, no state touched */
        }
        status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' '        (void)am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);   /* MUTANT M14: the retire before the read */
        status = am_chipset_ipl_at(&machine->chipset, sample, &level);
        if (status != AM_OK) {
            return status; /* nothing has moved yet: no time charged, no state touched */
        }
        status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);' || return 3; }
m_tick() { edit "$(RCH "$1")" '    chipset->ipl_clock = timing->cck;' '    /* MUTANT M15: the clock copy is not stamped */' || return 3
    edit "$(NMA "$1")" '    status = am_chipset_attach_clock(&machine->chipset, &machine->timing);' '    status = AM_OK;   /* MUTANT M15 (A3 form): the clock is not attached */' || return 3; }
# A3's own mutants (spec_delta 3.5), the new tree only
a3_fast()  { edit "$(NMA "$1")" '    if (machine->chipset.ipl_hold_until == 0u) {
        level = machine->chipset.ipl;' '    if (1) {   /* MUTANT A3-1: the fast path ignores the sentinel */
        level = machine->chipset.ipl;' || return 3; }
a3_le()    { edit "$(NMA "$1")" '    if (machine->chipset.ipl_hold_until == 0u) {
        level = machine->chipset.ipl;' '    if (machine->chipset.ipl_hold_until <= machine->timing.cck) {   /* MUTANT A3-2 */
        level = machine->chipset.ipl;' || return 3; }
a3_noret() { edit "$(NMA "$1")" '        status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);
        if (status != AM_OK) {
            return status; /* unreachable after the read above succeeded; no time charged */
        }' '        /* MUTANT A3-3: the slow path without its retire */' || return 3; }
a3_merge() { edit "$(NCH "$1")" '    if (chipset->ipl_hold_until == 0u) {
        /* no window open' '    if (chipset->ipl_hold_until != 0u) {   /* MUTANT A3-4 */
        /* no window open' || return 3; }
a3_skip()  { edit "$(NMA "$1")" '            || memcmp((const unsigned char *)a + r1, (const unsigned char *)b + r1, k0 - r1) != 0
            || memcmp((const unsigned char *)a + k1, (const unsigned char *)b + k1, t0 - k1) != 0) {' '            || memcmp((const unsigned char *)a + r1, (const unsigned char *)b + r1, t0 - r1 + 0u * (k1 - k0)) != 0) {   /* MUTANT A3-5 */' || return 3; }
# D-A3.8's two (item 3): the new machine's derive_ipl edited; T-TEXT must kill both
a3_wrap() { python3 -I - "$(NCH "$1")" <<'PY3' || return 3
import sys, re
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
m = re.search(r"static void derive_ipl\(am_chipset_t \*chipset\)\n\{\n.*?\n\}\n", t, re.S)
if not m or t.count("static void derive_ipl(am_chipset_t *chipset)\n{") != 1: sys.exit(1)
t = t[:m.start()] + "static void derive_ipl(am_chipset_t *chipset)\n{\n    chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);   /* MUTANT A3-7: A3's wrapper restored */\n}\n" + t[m.end():]
open(p, 'w', encoding='utf-8').write(t)
PY3
}
a3_bound() { python3 -I - "$(NCH "$1")" <<'PY3' || return 3
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
i = t.index("static void derive_ipl(am_chipset_t *chipset)\n{"); j = t.index("\n}\n", i)
body = t[i:j]; old = "for (bit = 0u; bit < 14u; bit++) {"
if body.count(old) != 1: sys.exit(1)
t = t[:i] + body.replace(old, "for (bit = 0u; bit < 13u; bit++) {   /* MUTANT A3-8: derive_ipl's loop bound */") + t[j:]
open(p, 'w', encoding='utf-8').write(t)
PY3
}
a3_plus1() { edit "$(NCH "$1")" 'chipset->ipl_clock_src->cck : 0u)' 'chipset->ipl_clock_src->cck + 1u : 0u)   /* MUTANT A3-6 */' || return 3; }

variant M0   both "no edit"                                                            m_none
variant M1   both "L = 2"                                                              m_l2      T1
variant M2   both "L = 4"                                                              m_l4      T3 T6
variant M3   both "rises only: no hold on a fall"                                      m_rise    T2 T6
variant M4   both "the sample is the poll's CCK, never the request"                    m_pollcck T1
variant M5   both "the AUDxDAT site does not note"                                     m_noaud   T11
variant M6   both "the Copper path does not note"                                      m_nocop   T10
variant M7   both "the single old-level slot in place of the masks"                    m_slot    T4
variant M8   both "the window is not cleared by reset"                                 m_reset   T7
variant M9   both "the step-end stamp dropped (a stale request used)"                  m_stamp   T12
variant M11  both "a level-changed test in place of the changed-bit test"              m_level   T5
variant M12  both "am_chipset_ipl_at stores"                                           m_store   T-EQ
variant M13  both "revision 1's clock-based retire restored"                           m_clock   T13
variant M14  both "am_chipset_ipl_polled called before the read"                       m_order   T1
variant M15  both "ipl_clock not stamped (Ref); ipl_clock_src unattached (A3)"                                  m_tick    T14
variant A3-1 new  "the fast path ignores the sentinel (always ipl)"                    a3_fast   T1 T2 T3 T10 T13
variant A3-2 new  "the fast-path test is ipl_hold_until <= timing.cck"                 a3_le     T1 T2
variant A3-3 new  "the slow path without its retire"                                   a3_noret  T13 T-DIFF:RND1 T-EQUIV1
variant A3-4 new  "the merge test != 0"                                                a3_merge  T4 T13
variant A3-5 new  "am_chipset_state_equal without the pointer skip"                    a3_skip   T-EQUIV3
variant A3-6 new  "the clock read is cck + 1"                                          a3_plus1  T1 T3
variant A3-7 new  "derive_ipl is A3's one-line wrapper again (D-A3.8)"                 a3_wrap   T-TEXT
variant A3-8 new  "derive_ipl's loop bound 14u -> 13u (D-A3.8)"                        a3_bound  T-TEXT

if [ $fail = 0 ]; then echo "R0563 MUTANTS: PASS"; else echo "R0563 MUTANTS: FAIL"; fi
exit $fail
