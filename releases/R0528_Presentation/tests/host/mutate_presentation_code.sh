#!/usr/bin/env bash
#
# R0528 (specification section 6) - THE CODE MUTANTS the tests are to kill: each is a one-edit scratch copy of src/ include/ tools/, built and run
# against the test the specification names; the test must FAIL. Declared (not killable by any output): the drain order rows-then-samples, the flops
# read at every row's append (an equivalent mutant), the marker's parity read at the drain, the display attach/detach drain removed (no title or test
# drives a sink swap with rows pending), a sink that retains the borrowed pointer.
#
#   JC1  row_r advanced before on_line            - T-FULL (d)         (test_present_unit)
#   JC2  smp_r advanced before on_sample          - T-FULL (d)
#   JC3  draining never cleared                    - T-FULL (the drain stops after the first)
#   JC4  the in-clock branch taken with a log      - T-FULL (a) / T-NOLOG: a second delivery
#   JC5  END_OF_FIELD evaluated at the drain       - T-CASEA / T-STAMP  (stamp_case_a.sh: the F lines)
#   JC6  the Denise latch not cleared at replay end- T-STAMP (unit)     (the stamp spreads to the next row; the RESET-loop ROMs of stamp_case_a.sh cannot see it:
#                                                    a RESET executes in every line there, so a latch left set is set again anyway)
#   JC7  the RESET flag set by RESET_MACHINE       - DECLARED, an equivalent mutant: a RESET_MACHINE entry only ever sits in a reset-only record
#                                                    (am_bus_den_machine_reset_begin), which am_denise_replay hands to am_denise_process_reset_only - no
#                                                    den_apply_entry, no row to stamp - so that case of den_apply_entry is unreachable on both schedules
#                                                    (the specification's section 6 named T-STAMP for it: a finding, notes section 4)
#   JC8  the reset's drain removed                 - T-NOLOG (reset)    (unit; the exporter's output cannot see it: the next step's drain delivers
#                                                    the reset's rows and samples at the same logical point, before any F line - so T-DIFF case (c)
#                                                    does not kill it either, contrary to the specification's section 6: notes section 4)
#
# [R0555 / ADR-0085 D4.4 (RATIFIED by Francesco 2026-11-09), D11 ("R0528's mutate_presentation_code.sh re-run"): the drain behind Denise
# (am_bus_present's AM_CORES branch) repeats the marker test's line, so JC5's second edit matches twice - both are edited (the runner builds
# the OFF machine, where the cores branch is not compiled). Amended where it lives. Was: one match. The base exporter of the re-run is
# the v2.2 tree's own refexport_new (the barrier hash of a v2.2 machine differs from every earlier one, D2.5).]
# Usage: bash mutate_presentation_code.sh <repo-root> <base-exporter> <reference-exporter> <pict_formh>     (log: logs/r0528_mutate_presentation_code.log)
set -u
ROOT="$(cd "${1:-.}" && pwd)"; BX="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"; RX="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"; PF="$(cd "$(dirname "$4")" && pwd)/$(basename "$4")"
HERE="${ROOT}/releases/R0528_Presentation/tests/host"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0528_cmut.XXXXXX")"; trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"; BAD=0; KILLED=0; TOTAL=0
ID="${ROOT}/build-r0528/generated/build_identity"
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
fresh() { rm -rf "${T}"; mkdir -p "${T}"; cp -r "${ROOT}/src" "${ROOT}/include" "${ROOT}/tools" "${T}/"; }
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
MSRC=$(cd "${ROOT}/src/machine" && ls am_cpu.c am_memory.c am_timing.c am_chipset.c am_denise.c am_paula.c am_cia.c am_kbd_model.c am_pointing_model.c am_drive.c am_bus.c am_machine.c)
build_unit() { ( cd "${T}/src/machine" && cc -O1 -std=c17 -I"${T}/include" -I"${HERE}" -o "${WORK}/unit" ${MSRC} "${HERE}/test_present_unit.c" ) >"${WORK}/unit.log" 2>&1 || { tail -5 "${WORK}/unit.log"; die "the unit-test build failed"; }; }
build_rx() { ( cd "${T}" && cc -O1 -std=c17 -DRX_NEW_MACHINE=1 -I"${T}/include" -I"${T}/tools/refexport" -I"${ID}" -o "${WORK}/rxnew" tools/refexport/refexport.c tools/refexport/refexport_main.c src/hal/am_input_record.c $(for f in ${MSRC}; do echo src/machine/$f; done) -lm ) >"${WORK}/rx.log" 2>&1 || { tail -5 "${WORK}/rx.log"; die "the exporter build failed"; }; }
verdict() {   # label rc-nonzero-means-killed
    TOTAL=$((TOTAL + 1))
    if [ "$2" -ne 0 ]; then KILLED=$((KILLED + 1)); echo "  killed   $1"; else BAD=1; echo "  SURVIVED $1"; fi
}
unit_kill() { build_unit; "${WORK}/unit" > "${WORK}/unit.out" 2>&1; local rc=$?; grep "FAIL" "${WORK}/unit.out" | head -2 | cut -c1-200 | sed 's/^/             /'; verdict "$1" $rc; }
stamp_kill() { build_rx; ( bash "${HERE}/stamp_case_a.sh" "${RX}" "${BX}" "${WORK}/rxnew" "${PF}" "${WORK}/stamp" > "${WORK}/stamp.out" 2>&1 ); local rc=$?; grep -E "^nops.*(\*\*\*|FAIL)|FAIL" "${WORK}/stamp.out" | head -2 | cut -c1-200 | sed 's/^/             /'; verdict "$1" $rc; }
diff_kill() { build_rx; ( bash "${HERE}/diff_titles.sh" "${BX}" "${WORK}/rxnew" "${WORK}/tdiff" "${ROOT}/releases/R0522_Board_Hash/tests/host/t7b_script.txt" > "${WORK}/diff.out" 2>&1 ); local rc=$?; grep -E "DIFFERENT" "${WORK}/diff.out" | head -2 | cut -c1-200 | sed 's/^/             /'; verdict "$1" $rc; }

echo "=== R0528: the code mutants of specification section 6, by the tests that must kill them ==="
echo "--- control: the unmutated scratch tree passes the unit test and T-DIFF (c)"
fresh; build_unit; "${WORK}/unit" > "${WORK}/unit.out" 2>&1 && echo "  as required  the unmutated unit test passes: $(tail -1 "${WORK}/unit.out")" || { BAD=1; echo "  UNEXPECTED   the unmutated unit test fails"; }
build_rx; bash "${HERE}/diff_titles.sh" "${BX}" "${WORK}/rxnew" "${WORK}/tdiff0" "${ROOT}/releases/R0522_Board_Hash/tests/host/t7b_script.txt" > "${WORK}/diff0.out" 2>&1 && echo "  as required  the unmutated exporter is byte-identical on T-DIFF (c)" || { BAD=1; echo "  UNEXPECTED   the unmutated exporter differs on T-DIFF (c)"; }
echo "--- mutants"
fresh; edit src/machine/am_bus.c '        const am_pres_row_t *slot = &log->rows[log->row_r & (AM_PRES_ROWS - 1u)];
        am_display_line_t line;' '        const am_pres_row_t *slot = &log->rows[log->row_r & (AM_PRES_ROWS - 1u)];
        am_display_line_t line;
        log->row_r++;'; edit src/machine/am_bus.c '        log->row_r++;
    }
    log->draining = 0u;' '    }
    log->draining = 0u;'; unit_kill "JC1  row_r advanced before on_line (T-FULL (d))"
fresh; edit src/machine/am_bus.c '        if (bus->audio != NULL && bus->audio->on_sample != NULL) bus->audio->on_sample(bus->audio->ctx, s->left, s->right);
        log->smp_r++;' '        log->smp_r++;
        if (bus->audio != NULL && bus->audio->on_sample != NULL) bus->audio->on_sample(bus->audio->ctx, s->left, s->right);'; unit_kill "JC2  smp_r advanced before on_sample (T-FULL (d))"
fresh; edit src/machine/am_bus.c '    log->draining = 0u;
}' '}'; unit_kill "JC3  draining never cleared (T-FULL)"
fresh; edit src/machine/am_bus.c 'am_denise_ring_release(bus->denise); continue; }' 'am_denise_ring_release(bus->denise); }'; unit_kill "JC4  the in-clock branch taken with a log - a second delivery (T-FULL (a), T-NOLOG)"
fresh; edit src/machine/am_bus.c '    if (bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {
        slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);' '    if (bus->display->on_frame != NULL) {
        slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);'; edit src/machine/am_bus.c '        if ((slot->flags & AM_PRES_F_END_OF_FIELD) != 0u && bus->display != NULL && bus->display->on_frame != NULL) {' '        if ((slot->flags & AM_PRES_F_END_OF_FIELD) != 0u && bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display != NULL && bus->display->on_frame != NULL) {' 2; stamp_kill "JC5  END_OF_FIELD evaluated at the drain instead of the append (T-CASEA / T-STAMP: the F lines move)"
fresh; edit src/machine/am_denise.c '    den->reset_instr_seen = 0u;   /* R0528: cleared at the replay'"'"'s end' '    /* mutant: not cleared */ (void)0;   /* R0528: cleared at the replay'"'"'s end'; unit_kill "JC6  the Denise latch not cleared at the replay's end (T-STAMP unit: the stamp spreads to the next row)"
echo "  declared JC7: the RESET flag set by RESET_MACHINE - an equivalent mutant (a RESET_MACHINE entry sits only in a reset-only record, which produces no row and never reaches den_apply_entry)"
fresh; edit src/machine/am_machine.c '    if (status == AM_OK) {
        am_bus_present(&machine->bus);   /* R0528 (ADR-0072 D3 (b)): after the capacity check, before the return: a failed reset drains nothing */
    }' '    (void)0;'; unit_kill "JC8  the reset's drain removed (T-NOLOG (reset), unit)"
echo "--- declared, not killable by any output: the drain order rows-then-samples; the flops read at every row's append (equivalent); the marker's parity read at the drain; the display attach/detach drain removed; a sink that retains the pointer"
echo
echo "code mutants: ${KILLED} of ${TOTAL} killed"
[ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 7 ] && { echo "ALL KILLED (JC1-JC6 and JC8 = 7; JC7 declared equivalent), the control as required"; exit 0; }
echo "FAILED: a control or a mutant did not behave as required"; exit 1
