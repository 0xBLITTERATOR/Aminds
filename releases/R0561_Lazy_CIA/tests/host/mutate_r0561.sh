#!/usr/bin/env bash
#
# mutate_r0561.sh - R0561 T3, THE MUTANTS (ADR-0022 Amendment A1 D8 T3, RATIFIED by Francesco 2026-11-15). R0559's runner shape (mutate_r0559.sh,
# read, not edited): each mutant is an edit of a SCRATCH copy of the tree (never the repository), made by pattern (exit 3 if the pattern is
# absent: a vacuous mutant is an error), built incrementally, and read by every instrument T3 names:
#   T1   the CIA suites (test_cia_core, test_machine_cia, test_esync_access, test_disk_sense, test_disk_drive, test_machine_interrupts,
#        test_input_port, test_kbd_cia_integration, test_timing_master_clock);
#   T2   the differential harness against the Frozen Reference (run_cia_diff.sh; this runner's size: R 100 x 300,000, D 20 x 200,000,
#        L 8 x 600,000), observing after every read, write, tick, event and reset, invariants 1-5 asserted;
#   T2m  the machine-level case (a CPU write to CRA / ICR on a line-closing step) against the unchanged machine's barrier golden;
#   M15t M15's test (am_chipset_state_equal on the exact CIAs, the stacked case included);
#   S    tests/check_cia_lazy_structure.sh on the mutant's tree;
#   H    the per-line hash: refexport_new --barriers --barrier-groups, 1,200 fields, on Capricorn One, State of the Art, Workbench 1.3 and
#        Spooky Town, against the UNCHANGED machine's barrier files (oracle barriers), the ROM and the diskettes read in place.
# M0 (a comment-only edit) must pass everything; every other mutant must be caught by at least one instrument; M12 and M20 are predicted
# EQUIVALENT in effect (A1 D8 T3, proved there) and M16 is not an output defect (invariant 3); their rows say what, if anything, sees them.
# [Gate 3, 2026-11-15: the T2 column's grep is fixed after the first full run - its invariant pattern '[^;]*$' could not match the line, which
#  contains ';', so a row read T2() where only the invariants failed; the first run's invariant lines are in docs/gate3_evidence/t3_mutants.txt.]
# Usage: TMPDIR=<outside every work tree> bash mutate_r0561.sh <unchanged-build-dir> <unchanged-src-dir> <work-dir> [mutant ids...]
#   <unchanged-build-dir> holds refexport_new and oracle built from <unchanged-src-dir> (the tree before A1: R0559's code).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "${HERE}/../../../.." && pwd)"
UB="$(cd "${1:?unchanged build dir}" && pwd)"; US="$(cd "${2:?unchanged source dir}" && pwd)"; W="${3:?work dir}"; mkdir -p "${W}"; W="$(cd "${W}" && pwd)"; shift 3
ONLY="${*:-}"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
TITLES="capricorn_one state_of_the_art workbench_13 spooky"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
stages_of() { [ "$1" = spooky ] && return; echo "--stages golden/$1/stages.txt"; }
J="${R0561_J:-3}"
T="${W}/tree"; BD="${W}/build"; OUT="${W}/mutants.txt"
MF="src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_machine.c include/aminds/am_chipset.h"
cd "${REPO}" || exit 2

if [ ! -d "${T}" ]; then
    mkdir -p "${T}"; git -C "${REPO}" archive HEAD | tar -x -C "${T}"
fi
mkdir -p "${W}/pristine"
for f in ${MF}; do [ -f "${W}/pristine/${f//\//__}" ] || cp "${T}/${f}" "${W}/pristine/${f//\//__}"; done
restore() { for f in ${MF}; do cp "${W}/pristine/${f//\//__}" "${T}/${f}"; done; }
restore
cmake -S "${T}" -B "${BD}" -DCMAKE_BUILD_TYPE=Release > "${W}/cfg.log" 2>&1 || { echo "configure failed"; exit 2; }
T1="test_cia_core test_machine_cia test_esync_access test_disk_sense test_disk_drive test_machine_interrupts test_input_port test_kbd_cia_integration test_timing_master_clock"
TGT="aminds_machine aminds_reference refexport_new oracle ${T1} test_cia_lazy_diff test_cia_lazy_diff_ref test_cia_lazy_barrier test_cia_lazy_equal"

# the unchanged machine's barrier files, once
for t in ${TITLES}; do
    if [ ! -s "${W}/base.${t}.bar" ]; then
        # shellcheck disable=SC2046
        ( cd "${US}" && "${UB}/refexport_new" --rom "${ROM}" --adf "$(adf_of "${t}")" --fields 1200 $(stages_of "${t}") --title "${t}" --commit scratch \
            --out "${W}/base.${t}.man" --barriers "${W}/base.${t}.bar" --barrier-groups > /dev/null 2>&1 ) || { echo "the unchanged run of ${t} failed"; exit 2; }
    fi
done

edit() {      # <file> <old> <new> : by pattern, the first occurrence, exit 3 if absent
    python3 -I - "$1" "$2" "$3" <<'PY' || { echo "MUTANT PATTERN ABSENT in $1"; exit 3; }
import sys
f, old, new = sys.argv[1:4]
t = open(f, encoding='utf-8').read()
if old not in t: sys.exit(1)
open(f, 'w', encoding='utf-8').write(t.replace(old, new, 1))
PY
}
C="${T}/src/machine/am_chipset.c"; CI="${T}/src/machine/am_cia.c"; M="${T}/src/machine/am_machine.c"; HD="${T}/include/aminds/am_chipset.h"
EVAL='            cia_lazy_pay(chipset);
            (void)am_cia_e_tick(&chipset->cia_a);
            (void)am_cia_e_tick(&chipset->cia_b);
            cia_lazy_arm(chipset);'
mut() {   # mut <id>: apply mutant <id> to the scratch tree
    case "$1" in
    M0)  edit "$C" "/* the EVALUATED E tick (O1)" "/* mutant M0, a comment - the EVALUATED E tick (O1)";;
    M1)  edit "$C" "chipset->cia_lazy_left = (h - 1u < AM_CIA_LAZY_CAP) ? h - 1u : AM_CIA_LAZY_CAP;" "chipset->cia_lazy_left = (h - 1u < AM_CIA_LAZY_CAP) ? h : AM_CIA_LAZY_CAP;";;
    M2)  edit "$CI" "&& ((cia->icr_mask & AM_CIA_ICR_TA) != 0u || b_chained_enabled)) {" "&& ((cia->icr_mask & AM_CIA_ICR_TA) != 0u || (0 && b_chained_enabled))) {";;
    M3)  edit "$CI" "&& (cia->icr_mask & AM_CIA_ICR_TB) != 0u) {" "&& (cia->icr_mask & AM_CIA_ICR_TB) != 0u && 0) {";;
    M4)  edit "$CI" "best = (uint32_t)cia->ta.counter + 1u;" "best = (uint32_t)cia->ta.counter;"
         edit "$CI" "uint32_t tb = (uint32_t)cia->tb.counter + 1u;" "uint32_t tb = (uint32_t)cia->tb.counter;";;
    M5)  edit "$C" "    cia_lazy_pay(chipset);
    return am_cia_read(" "    return am_cia_read(";;
    M6)  edit "$C" "    cia_lazy_pay(chipset);
    status = am_cia_write(" "    status = am_cia_write(";;
    M7)  edit "$C" "    cia_lazy_pay(chipset);
    status = am_cia_write((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, value);" "    status = am_cia_write((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, value);
    cia_lazy_pay(chipset);";;
    M8)  edit "$C" "    cia_lazy_arm(chipset);
    return status;" "    return status;";;
    M9)  edit "$C" "    am_cia_advance(&chipset->cia_b, chipset->cia_lazy_debt);
    chipset->cia_lazy_debt = 0u;" "    am_cia_advance(&chipset->cia_b, chipset->cia_lazy_debt);";;
    M10) edit "$CI" "cia->ta.counter = (uint16_t)(cia->ta.counter - n);" "cia->ta.counter = (uint16_t)(cia->ta.counter - (n - 1u));"
         edit "$CI" "cia->tb.counter = (uint16_t)(cia->tb.counter - n);" "cia->tb.counter = (uint16_t)(cia->tb.counter - (n - 1u));";;
    M11) edit "$CI" "            cia->ta.pb_pulse = 0u;
            cia->tb.pb_pulse = 0u;
            return;" "            return;";;
    M12) edit "$C" "    chipset->cia_lazy_debt = 0u;
    chipset->cia_lazy_left = 0u;
    return status;" "    return status;";;
    M13) edit "$M" "        hash_cia(&h, &cia_a_exact);
        hash_cia(&h, &cia_b_exact);" "        hash_cia(&h, &cs->cia_a);
        hash_cia(&h, &cs->cia_b);";;
    M14) edit "$C" "    am_cia_advance(out, chipset->cia_lazy_debt);
    return AM_OK;" "    return AM_OK;";;
    M15) edit "$M" "    for (which = 0u; which < 2u; which++) {
        am_cia_t xa;
        am_cia_t xb;

        if (am_chipset_cia_exact(a, which, &xa) != AM_OK || am_chipset_cia_exact(b, which, &xb) != AM_OK) return 0;
        if (memcmp(&xa, &xb, sizeof xa) != 0) return 0;
    }" "    (void)which;   /* mutant M15: the exact CIA comparison dropped */";;
    M16) edit "$HD" "#define AM_CIA_LAZY_CAP 255u" "#define AM_CIA_LAZY_CAP 65535u";;
    M17) edit "$C" "am_cia_port_b_pin(&cia_b_exact, 7u)" "am_cia_port_b_pin(&chipset->cia_b, 7u)";;
    M18) edit "$C" "${EVAL}" "            cia_lazy_arm(chipset);
            cia_lazy_pay(chipset);
            (void)am_cia_e_tick(&chipset->cia_a);
            (void)am_cia_e_tick(&chipset->cia_b);";;
    M19) edit "$CI" "&& ((cia->icr_mask & AM_CIA_ICR_TA) != 0u || b_chained_enabled)) {" "&& ((cia->icr_mask & AM_CIA_ICR_TB) != 0u || b_chained_enabled)) {";;
    M20) edit "$C" "${EVAL}" "            (void)am_cia_e_tick(&chipset->cia_a);
            (void)am_cia_e_tick(&chipset->cia_b);
            cia_lazy_pay(chipset);
            cia_lazy_arm(chipset);";;
    *) echo "unknown mutant $1"; exit 2;;
    esac
}
desc() {
    case "$1" in
    M0) echo "control: a comment-only change";; M1) echo "the horizon left = H (the event tick skipped)";;
    M2) echo "the horizon ignores the chain feed";; M3) echo "the horizon ignores Timer B on E";; M4) echo "the horizon uses counter, not counter + 1";;
    M5) echo "no payment at a CPU read";; M6) echo "no payment at a CPU write";; M7) echo "the payment after the write";; M8) echo "no re-arm after a write";;
    M9) echo "the payment leaves the debt";; M10) echo "the pure run subtracts one too few";; M11) echo "the pure run leaves pb_pulse";;
    M12) echo "reset leaves both fields";; M13) echo "the hash reads the stored CIAs";; M14) echo "am_chipset_cia_exact ignores the debt";;
    M15) echo "am_chipset_state_equal drops the exact CIA comparison";; M16) echo "the cap raised to 65,535";;
    M17) echo "PB7 read on the stored CIA-B in am_chipset_disk_drive_pins";; M18) echo "the horizon armed before the payment and the tick";;
    M19) echo "the horizon keyed on the wrong mask bit (TA against TB's)";; M20) echo "the evaluated tick before the payment";;
    esac
}
IDS="M0 M1 M2 M3 M4 M5 M6 M7 M8 M9 M10 M11 M12 M13 M14 M15 M16 M17 M18 M19 M20"
[ -n "${ONLY}" ] && IDS="${ONLY}"
echo "# R0561 mutants ($(date -u +%Y-%m-%dT%H:%MZ)): T1 CIA suites, T2 harness (R 100 x 300,000, D 20 x 200,000, L 8 x 600,000), T2m machine-level case, M15t, S structural check, H per-line hash (1,200 fields x 4 titles)" | tee -a "${OUT}"
for id in ${IDS}; do
    restore
    mut "${id}"
    if ! cmake --build "${BD}" -j"${J}" --target ${TGT} > "${W}/${id}.build.log" 2>&1; then
        echo "${id} | $(desc "${id}") | BUILD FAILED: $(grep -m1 -E 'error' "${W}/${id}.build.log")" | tee -a "${OUT}"; continue
    fi
    k=""
    t1=""; for x in ${T1}; do ( cd "${T}" && "${BD}/${x}" > "${W}/${id}.${x}.out" 2>&1 ) || t1="${t1} ${x}"; done
    [ -n "${t1}" ] && k="${k} T1(${t1# })"
    bash "${T}/releases/R0561_Lazy_CIA/tests/host/run_cia_diff.sh" "${BD}/test_cia_lazy_diff" "${BD}/test_cia_lazy_diff_ref" "${W}/${id}.t2" 100 300000 20 200000 8 600000 > "${W}/${id}.t2.out" 2>&1 \
        || k="${k} T2($({ grep -oE 'family [RDL]: the traces differ|L seed [0-9]+: the cap' "${W}/${id}.t2.out" | sort -u; grep -oE 'invariant violations: .*' "${W}/${id}.t2.out" | grep -v 'I1 0, I2 0, I3 0, I4 0, I5 0; D3 arm formula 0' | sed 's/^invariant violations: /inv. /'; } | tr '\n' ';' | sed 's/;$//'))"
    "${BD}/test_cia_lazy_barrier" "${T}/releases/R0561_Lazy_CIA/tests/host/r0561_cia_barriers.golden" > "${W}/${id}.t2m.out" 2>&1 \
        || k="${k} T2m($(grep -oE '\[FAIL\] \([CI] [0-9]\)( barrier [0-9])?' "${W}/${id}.t2m.out" | sed 's/\[FAIL\] //' | tr -d '()' | sort -u | tr '\n' ',' | sed 's/,$//'))"
    "${BD}/test_cia_lazy_equal" > "${W}/${id}.m15.out" 2>&1 || k="${k} M15t($(grep -oE '\[FAIL\] E[0-9]' "${W}/${id}.m15.out" | sed 's/\[FAIL\] //' | sort -u | tr '\n' ',' | sed 's/,$//'))"
    R0561_CHECK_ROOT="${T}" bash "${T}/tests/check_cia_lazy_structure.sh" > "${W}/${id}.s.out" 2>&1 || k="${k} S($(grep -c '\[FAIL\]' "${W}/${id}.s.out") clauses)"
    h=""
    for t in ${TITLES}; do
        # shellcheck disable=SC2046
        ( cd "${T}" && "${BD}/refexport_new" --rom "${ROM}" --adf "$(adf_of "${t}")" --fields 1200 $(stages_of "${t}") --title "${t}" --commit scratch \
            --out "${W}/m.${t}.man" --barriers "${W}/m.${t}.bar" --barrier-groups > /dev/null 2>&1 )
        ob=$("${UB}/oracle" barriers --a "${W}/base.${t}.bar" --b "${W}/m.${t}.bar" 2>&1 | tail -1)
        case "${ob}" in *PASS*) ;; *) h="${h} ${t}@$(printf '%s' "${ob}" | grep -oE 'barrier [0-9]+' | head -1 | tr -d 'barier ')";; esac
        rm -f "${W}/m.${t}.bar"
    done
    [ -n "${h}" ] && k="${k} H(${h# })"
    rm -rf "${W}/${id}.t2"
    if [ "${id}" = M0 ]; then
        [ -z "${k}" ] && v="PASSES every instrument (control)" || v="FAILS:${k} - the instruments are not sound"
    elif [ "${id}" = M12 ] || [ "${id}" = M20 ] || [ "${id}" = M16 ]; then
        [ -z "${k}" ] && v="no instrument sees it (predicted: equivalent in effect / not an output defect)" || v="seen by:${k}"
    else
        [ -n "${k}" ] && v="KILLED by:${k}" || v="SURVIVES every instrument - equivalent, or a defect of the instruments"
    fi
    echo "${id} | $(desc "${id}") | ${v}" | tee -a "${OUT}"
done
restore
