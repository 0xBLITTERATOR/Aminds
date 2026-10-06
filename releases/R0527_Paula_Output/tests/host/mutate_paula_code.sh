#!/usr/bin/env bash
#
# R0527 (ADR-0067 Amendment A1; specs/paula_output.md Sec 6) - THE CODE MUTANTS JP01-JP11, each run against the instruments that are claimed
# to kill it, on a scratch tree (copies of src/ and include/; the repository is never modified):
#
#   JP01-JP06  the six reads of the flag deleted one at a time            claimed killer: T-FLAG (S1..S6 respectively)
#   JP07       am_paula_process ignores free_slots (a full ring is overwritten)   claimed: R0519's frozen group (d), "to be confirmed by running it"
#   JP08       Paula's slot guard removed from bus_den_open                claimed: R0519's frozen group (d) and R14 (b) of the check
#   JP09       AM_MACHINE_RESET_DIGESTS set to 64                          claimed: T-RPA3 (the 64-reset case) and R0519's group (c)
#   JP10       the capacity test before the pop removed                    claimed: T-RPA3 (the 65th returns AM_OK) and R0519's group (c)
#   JP11       machine_paula_idle made always true                         NOT claimed: Gate 3 runs it on one title and reports the observed killer;
#                                                                          if none kills it, it is declared SURVIVING
#
# The instruments run per mutant: T-FLAG, T-RPA3 (this release), R0519's test_paula_output (linked against the mutated library; its two
# comparison programmes are the unmutated build's), and, for JP08, check_component_observation.sh on the scratch tree, and, for JP11,
# the exporter on Workbench 1.3 (600 fields) against golden's first 600 F lines. A build failure of an instrument is a kill and is said so
# (T-RPA3's _Static_assert pins AM_MACHINE_RESET_DIGESTS at compile time).
#
# A mutant none of the instruments kills is declared SURVIVING, not omitted (R0524's review, C5).
#
# Usage:  bash mutate_paula_code.sh <repo-root> <build-dir-with-r0519_scenario_new/ref>
# Exit 0 iff every CLAIMED killer killed its mutant and the unmutated control passed every instrument.
set -u
ROOT="$(cd "${1:-.}" && pwd)"; BLD="$(cd "${2:?build dir}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0527_jp.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"; OUT="${WORK}/out"
BAD=0
BUILD_TREE="${ROOT}/releases/R0526_Denise_Record/tests/host/build_tree.sh"
R19="${ROOT}/releases/R0519_Paula_Output/tests/host/test_paula_output.c"
SC_NEW="${BLD}/r0519_scenario_new"; SC_REF="${BLD}/r0519_scenario_ref"
[ -x "${SC_NEW}" ] && [ -x "${SC_REF}" ] || { echo "ERROR: ${SC_NEW} / ${SC_REF} are not built"; exit 2; }
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
edit() {   # <file> <old> <new> : a literal replacement, <old> exactly once
    OLD="$2" NEW="$3" perl -0777 -i -pe 'BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; } $c = () = /\Q$o\E/g; die "anchor found $c time(s), want 1: $o\n" if $c != 1; s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
fresh() { rm -rf "${T}" "${OUT}"; mkdir -p "${T}"; cp -r "${ROOT}/src" "${ROOT}/include" "${ROOT}/tools" "${T}/"; }
# run the instruments on the scratch tree; sets KILL_* ("killed", "build" (build failure = kill), "pass")
run_instruments() {
    local want_ck="$1" want_ex="$2"
    KILL_TF=pass; KILL_TR=pass; KILL_TP=pass; KILL_CK=-; KILL_EX=-
    bash "${BUILD_TREE}" "${T}" "${OUT}" > "${WORK}/lib.log" 2>&1 || { echo "  (the mutated library does not build: $(tail -2 "${WORK}/lib.log" | tr '\n' ' '))"; KILL_TF=build; KILL_TR=build; KILL_TP=build; return; }
    local inc="-I${T}/include" r
    cc -O1 -std=c17 ${inc} "${HERE}/test_paula_flag.c" "${OUT}/libm.a" -o "${OUT}/tf" 2> "${WORK}/tf.log" || KILL_TF=build
    [ "${KILL_TF}" = pass ] && { timeout 120 "${OUT}/tf" > "${WORK}/tf.out" 2>&1; r=$?; [ "${r}" -ne 0 ] && KILL_TF=killed; }
    cc -O1 -std=c17 ${inc} "${HERE}/test_paula_reset_storm.c" "${OUT}/libm.a" -o "${OUT}/tr" 2> "${WORK}/tr.log" || KILL_TR=build
    [ "${KILL_TR}" = pass ] && { timeout 120 "${OUT}/tr" > "${WORK}/tr.out" 2>&1; r=$?; [ "${r}" -ne 0 ] && KILL_TR=killed; }
    cc -O1 -std=c17 ${inc} -DR0519_SCENARIO_NEW="\"${SC_NEW}\"" -DR0519_SCENARIO_REF="\"${SC_REF}\"" "${R19}" "${OUT}/libm.a" -o "${OUT}/tp" 2> "${WORK}/tp.log" || KILL_TP=build
    [ "${KILL_TP}" = pass ] && { timeout 900 "${OUT}/tp" > "${WORK}/tp.out" 2>&1; r=$?; [ "${r}" -ne 0 ] && KILL_TP=killed; }
    if [ "${want_ck}" = 1 ]; then
        mkdir -p "${T}/tests"; cp "${ROOT}/tests/check_component_observation.sh" "${T}/tests/"; cp "${ROOT}/CMakeLists.txt" "${T}/"
        (cd "${T}" && bash tests/check_component_observation.sh > "${WORK}/ck.out" 2>&1); r=$?
        if [ "${r}" -ne 0 ]; then KILL_CK=killed; else KILL_CK=pass; fi
    fi
    if [ "${want_ex}" = 1 ]; then
        bash "${BUILD_TREE}" "${T}" "${OUT}" exporter > "${WORK}/exp.log" 2>&1 || { KILL_EX=build; return; }
        (cd "${ROOT}" && timeout 600 "${OUT}/refexport" --rom /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom --adf /home/francesco/Amiga_Floppy/Wb13_1.adf --fields 600 --stages golden/workbench_13/stages.txt --title workbench_13 --out "${WORK}/ex.out" > /dev/null 2>&1)
        if grep '^F ' "${WORK}/ex.out" 2>/dev/null | cmp -s - <(grep '^F ' "${ROOT}/golden/workbench_13/manifest.txt" | head -600); then KILL_EX=pass; else KILL_EX=killed; fi
    fi
}
report() {   # label claimed-instruments-regex-list
    local label="$1" claimed="$2" ok=1 k any=0 names=""
    for k in TF TR TP CK EX; do
        eval "v=\${KILL_${k}}"
        [ "${v}" = killed ] || [ "${v}" = build ] && { any=1; names="${names} ${k}($v)"; }
    done
    for k in ${claimed}; do eval "v=\${KILL_${k}}"; [ "${v}" = killed ] || [ "${v}" = build ] || ok=0; done
    if [ "${any}" -eq 1 ] && [ "${ok}" -eq 1 ]; then echo "  killed     ${label} - by:${names}"
    elif [ "${any}" -eq 1 ]; then BAD=1; echo "  NOT BY THE CLAIMED KILLER ${label} - killed by:${names}; claimed: ${claimed}"
    elif [ -z "${claimed}" ]; then echo "  SURVIVING  ${label} - no instrument kills it (declared, not omitted)"
    else BAD=1; echo "  SURVIVED   ${label} - claimed killer(s) ${claimed} did not kill it (TF=${KILL_TF} TR=${KILL_TR} TP=${KILL_TP} CK=${KILL_CK} EX=${KILL_EX})"; fi
}
echo "=== R0527: the code mutants JP01-JP11 (spec Sec 6), against T-FLAG (TF), T-RPA3 (TR), R0519's test_paula_output (TP), the check (CK), a title (EX) ==="
echo "--- control: the unmutated tree"
fresh; run_instruments 1 0
if [ "${KILL_TF}" = pass ] && [ "${KILL_TR}" = pass ] && [ "${KILL_TP}" = pass ] && [ "${KILL_CK}" = pass ]; then echo "  as required  the unmutated copy passes T-FLAG, T-RPA3, test_paula_output and the check"; else BAD=1; echo "  UNEXPECTED   the unmutated copy: TF=${KILL_TF} TR=${KILL_TR} TP=${KILL_TP} CK=${KILL_CK}"; fi
echo "--- JP01-JP11"
fresh; edit src/machine/am_bus.c 'if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }' ''; run_instruments 0 0; report "JP01 enter_one_cck's read of the flag deleted (am_bus.c:296)" "TF"
fresh; edit src/machine/am_bus.c '    if (bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
    bus->audio = sink;' '    bus->audio = sink;'; run_instruments 0 0; report "JP02 bus_audio_change's read deleted (am_bus.c:910)" "TF"
fresh; edit src/machine/am_bus.c 'if (bus->paula != NULL && bus->paula->ring_overflow) break;' ''; run_instruments 0 0; report "JP03 am_bus_den_wait's break deleted (am_bus.c:1317)" "TF"
fresh; edit src/machine/am_machine.c '    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;' '    if (machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;'; run_instruments 0 0; report "JP04 am_machine_reset's read of the flag deleted (am_machine.c:259)" "TF"
fresh; edit src/machine/am_machine.c '    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    /* R0520 (ADR-0068 D1): the boundary'"'"'s machine-side duties, on the host' '    if (machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    /* R0520 (ADR-0068 D1): the boundary'"'"'s machine-side duties, on the host'; run_instruments 0 0; report "JP05 am_machine_step's read of the flag deleted (am_machine.c:329)" "TF"
fresh; edit src/machine/am_machine.c '    if (machine->paula.ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
' ''; run_instruments 0 0; report "JP06 am_machine_line_advance's read deleted (am_machine.c:1287)" "TF"
fresh; edit src/machine/am_paula.c 'if (free_slots == 0u) {' 'if (0) {'; run_instruments 0 0; report "JP07 am_paula_process ignores free_slots (a full ring is overwritten)" "TP"
fresh; edit src/machine/am_bus.c 'if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {' 'if (0) {'; run_instruments 1 0; report "JP08 Paula's slot guard removed from bus_den_open (am_bus.c:1226)" "TP CK"
fresh; edit include/aminds/am_machine.h '#define AM_MACHINE_RESET_DIGESTS 128u' '#define AM_MACHINE_RESET_DIGESTS 64u'; run_instruments 0 0; report "JP09 AM_MACHINE_RESET_DIGESTS set to 64 (am_machine.h:94)" "TR TP"
fresh; edit src/machine/am_machine.c 'if (head->reset_only && machine->n_reset_digests + 2u > AM_MACHINE_RESET_DIGESTS) {' 'if (head->reset_only && 0) {'; run_instruments 0 0; report "JP10 the capacity test before the pop removed (am_machine.c:1331-1333)" "TR TP"
fresh; edit src/machine/am_machine.c '    return m->paula.cursor.serial == m->bus.den_serial
        && m->paula.cursor.entry == m->bus.den_recs[m->bus.den_open].pa_n
        && m->paula.samples_produced == m->bus.paula_ring_r;' '    (void)m;
    return 1;'; run_instruments 0 1; report "JP11 machine_paula_idle made always true (Paula never processed at the end of a step)" ""
echo
if [ "${BAD}" -eq 0 ]; then echo "R0527 code mutants: every claimed killer killed its mutant; JP11's outcome is recorded above"; exit 0; fi
echo "R0527 code mutants: a claimed killer did not kill (see above)"; exit 1
