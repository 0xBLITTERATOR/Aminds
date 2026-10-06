#!/usr/bin/env bash
#
# R0528 (ADR-0072; specs/presentation.md section 2.6) - THE OBSERVATION CHECK'S ROW (17) (R16, R17, R18) AND R14 (AMENDED), PROVED BY MUTATION
# on a scratch tree.
#
#   P01-P35   the specification's mutants, in the form Francesco ratified (Form H): each must make the check FAIL with the named row among
#             the failing lines AND the named rule letter, "R16 (a)", "R17", "R18 (b)", "R14 (a)", in its message. P28, P29 and P33 are
#             Form C's (ks_on_frame, the log's clock word) and are DECLARED not applicable: Form C was not adopted (ADR-0072, Alternatives 13).
#             P34 is run twice (the assignment replaced by NULL; the line deleted - "the same mutant, which must fail the same way").
#   PN1-PN2   controls: the real tree passes the check; a scratch copy with comments containing every forbidden token passes (comment-blind);
#             and the unmutated scratch copy passes (PN2b).
#   PQ1-PQ5   DECLARED, not killable by a check (specification 2.6, section 2.5): the order samples-then-rows, a sink that retains the borrowed
#             pointer, an instrument's value passed to a non-UART consumer through a local, the flops read at every row's append (an
#             equivalent mutant), the marker's parity read at the drain. Printed so that the list is whole; none is run.
#
# This is the whole of what "all the runner's mutants killed" means: the listed mutants plus the controls, nothing more (a percentage of a list
# measures only the list; section 2.5 is what the list does not cover). Every mutant must be KILLED; the unmutated copy must pass FIRST; an
# edit whose anchor is not found (or not unique) is an ERROR of the runner, never a pass. The repository is never modified: src/hal,
# src/machine, include/aminds, tools/refexport, the root CMakeLists.txt and the scripts are copied into a temporary directory, one mutation at
# a time, deleted on exit (the conventions of R0526's and R0527's runners, whose small helpers this file re-implements: a script is not a library).
#
# Usage:  bash mutate_presentation_check.sh <repo-root>      (log: logs/r0528_mutate_presentation_check.log, by the caller's redirection)
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0528_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0

DEN="src/machine/am_denise.c"
BUS="src/machine/am_bus.c"
MACH="src/machine/am_machine.c"
REFX="tools/refexport/refexport.c"
MAIN="src/hal/rpi4/main.c"
GUEST="src/hal/rpi4/guest.c"
FBC="src/hal/rpi4/am_fb_rpi4.c"
ROOTCM="CMakeLists.txt"
CO="tests/check_component_observation.sh"
DS="tests/check_denise_process_structure.sh"
BD="tests/check_bus_discipline.sh"
BL="tests/check_blitter_structure.sh"

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${ROOTCM}" "${T}/${ROOTCM}"
    cp "${ROOT}/${CO}" "${ROOT}/${DS}" "${ROOT}/${BD}" "${ROOT}/${BL}" "${T}/tests/"
}
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }

# edit <file> <old> <new> [count]: a literal replacement; <old> must occur exactly <count> times (default 1)
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
# inject <file> <function> <statement>: the statement becomes the first statement of the function's body
inject() {
    FN="$2" STMT="$3" perl -0777 -i -pe '
        BEGIN { $f = $ENV{FN}; $s = $ENV{STMT}; }
        $c = () = /^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{/mg;
        die "function $f found $c time(s), want 1\n" if $c != 1;
        s/(^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{)/$1\n    $s/m;' "${T}/$1" || die "function $2 not found in $1"
}

kill_pat() {
    local label="$1" script="$2" pat="$3"
    local out rc ok=1
    out="$(cd "${T}" && bash "${script}" 2>&1)"; rc=$?
    printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | grep -qE "${pat}" || ok=0
    TOTAL=$((TOTAL + 1))
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then
        KILLED=$((KILLED + 1))
        echo "  killed   ${label}"
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, no failing line matching /${pat}/"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[(FAIL|PASS)\]' | cut -c1-200 | sed 's/^/             /'
    fi
}
passes() {   # label script
    local out rc
    out="$(cd "${T}" && bash "$2" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then
        echo "  as required  $1: $2 passes"
    else
        BAD=1; echo "  UNEXPECTED   $1: $2 exit ${rc}"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-300 | sed 's/^/             /'
    fi
}
# P <label> <row> <rule>: the check must FAIL, with row <row> among the failing lines and "<rule>" in its message
P() { kill_pat "$1" "${CO}" "^[[:space:]]+\\[FAIL\\] \\($2\\).*$3"; }

echo "=== R0528: the observation check's row (17) - R16, R17, R18 - and the amended R14, by mutation ==="
echo "--- controls"
out="$(cd "${ROOT}" && bash "${CO}" 2>&1)"; rc=$?
if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  PN1: the real tree passes ${CO} (R17 by object is what lets it pass: the members the row shares with other structures)"; else BAD=1; echo "  UNEXPECTED   PN1: the real tree fails ${CO}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-300; fi
fresh
passes "PN2b: the unmutated scratch copy" "${CO}"
fresh
CMT='/* ->on_line( ->on_frame( ->on_sample( am_bus_present( bus_pres_make_room( bus->pres->row_r = 0u; log->smp_w++; draining g_machine m->timing.cck = 0; am_machine_present_start( gov_field_paced( ks_on_frame g_fb_sink.on_frame = NULL; am_pres_row_t reset_instr_seen = 1u; flags */'
inject "${BUS}" am_bus_deliver_rows "${CMT}"; inject "${BUS}" enter_one_cck "${CMT}"; inject "${MACH}" am_machine_line_barriers "${CMT}"
inject "${MAIN}" ks_field "${CMT}"; inject "${MAIN}" gov_arm_instrument "${CMT}"; inject "${MAIN}" ks_on_status "${CMT}"; inject "${GUEST}" guest_run_kickstart "${CMT}"; inject "${DEN}" am_denise_reset "${CMT}"
passes "PN2: comments containing every forbidden token, in the functions the rules read (comment-blind)" "${CO}"

echo "--- P01-P35: mutants of check_component_observation.sh's row (17) and R14"
# R16 (a) - where a sink is called
fresh; inject "${BUS}" enter_one_cck 'if (bus->display != NULL && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, NULL);'; P "P01 (17) R16 (a): a sink call back in the clock - on_line in enter_one_cck" 17 'R16 \(a\)'
fresh; inject "${MACH}" am_machine_reset 'if (machine->bus.audio != NULL) machine->bus.audio->on_sample(machine->bus.audio->ctx, 0, 0);'; P "P02 (17) R16 (a): on_sample called in am_machine_reset" 17 'R16 \(a\)'
# R16 (b) - where the drain is called
fresh; inject "${BUS}" enter_one_cck 'am_bus_present(bus);'; P "P03 (17) R16 (b): am_bus_present( added in enter_one_cck" 17 'R16 \(b\)'
fresh; inject "${MACH}" am_machine_line_barriers 'am_bus_present(&machine->bus);'; P "P04 (17) R16 (b): am_bus_present( added in am_machine_line_barriers" 17 'R16 \(b\)'
fresh; edit "${MACH}" '(C-PRES-ERR). */
    am_bus_present(&machine->bus);' '(C-PRES-ERR). */'; P "P05 (17) R16 (b): the drain call removed from am_machine_step" 17 'R16 \(b\)'
# R16 (c) - the inline call has one source
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus_pres_make_room(bus, 0);'; P "P06 (17) R16 (c): a third caller of bus_pres_make_room( (am_bus_deliver_samples)" 17 'R16 \(c\)'
# R16 (d) - the in-clock branches are guarded
fresh; edit "${BUS}" 'else bus->audio->on_sample(' 'bus->audio->on_sample('; P "P07 (17) R16 (d): the else removed in am_bus_deliver_samples (both branches call)" 17 'R16 \(d\)'
fresh; edit "${BUS}" 'am_denise_ring_release(bus->denise); continue; }' 'am_denise_ring_release(bus->denise); }'; P "P08 (17) R16 (d) ALONE: the continue; removed from the log branch of am_bus_deliver_rows (the token order is unchanged, so R14 cannot see it)" 17 'R16 \(d\)'
out8="$(cd "${T}" && bash "${CO}" 2>&1)"; if printf '%s\n' "${out8}" | grep -E '^[[:space:]]+\[FAIL\]' | grep -vqE '^[[:space:]]+\[FAIL\] \(17\)'; then BAD=1; echo "  UNEXPECTED   P08: another row failed too - R16 (d) was to be the ONLY failure"; else echo "  as required  P08: row (17) alone fails (R14 cannot see it)"; fi
# R16 (e) - the closed list of attach sites, and the log's attachment
fresh; inject "${MAIN}" kernel_main '(void)am_machine_attach_audio_sink(&g_machine, &g_audio_sink);'; P "P09 (17) R16 (e): a twelfth sink attach site (kernel_main)" 17 'R16 \(e\)'
fresh; edit "${REFX}" '(void)am_machine_present_start(&s->m, &g_plog);   /* R0528 (ADR-0072 D1): after both sinks are attached */' ''; P "P10 (17) R16 (e): am_machine_present_start( removed from rx_run" 17 'R16 \(e\)'
# R16 (f) - the refusals exist
fresh; edit "${BUS}" '    if (bus != NULL && bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;' ''; P "P11 (17) R16 (f): the refusal removed from am_bus_den_defer" 17 'R16 \(f\)'
# R16 (g) - the board's field work
fresh; edit "${MAIN}" '    gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);
    kbd_input_poll();' '    gov_field_paced(ctx);
    kbd_input_poll();'; P "P12 (17) R16 (g): gov_field_paced(ctx); restored in ks_field" 17 'R16 \(g\)'
# R17 - the writers of the log, by object
fresh; inject "${BUS}" bus_pres_push_row 'bus->pres->row_r = 0u;'; P "P13 (17) R17: a second writer of row_r (in bus_pres_push_row)" 17 'R17'
fresh; inject "${BUS}" am_bus_present 'bus->pres->smp_w = 0u;'; P "P14 (17) R17: smp_w written in am_bus_present" 17 'R17'
fresh; inject "${BUS}" am_bus_present 'bus->pres->inline_drains++;'; P "P15 (17) R17: inline_drains++ in am_bus_present" 17 'R17'
fresh; inject "${DEN}" am_denise_reset 'den->reset_instr_seen = 0u;'; P "P16 (17) R17: reset_instr_seen = 0u; added in am_denise_reset" 17 'R17'
fresh; inject "${BUS}" am_bus_deliver_rows '{ am_pres_row_t *row = &bus->pres->rows[0]; row->flags = 0u; }'; P "P17 (17) R17: a log row's flags written in the bus outside bus_pres_push_row" 17 'R17'
fresh; inject "${BUS}" am_bus_deliver_rows 'if (bus->pres != NULL && bus->pres->draining) { }'; P "P18 (17) R17: draining read in am_bus_deliver_rows" 17 'R17'
# R18 - the driver's reads
fresh; edit "${GUEST}" '            uint64_t d_cck = m->timing.cck - mark_cck;' '            uint64_t d_cck = m->timing.cck - mark_cck;
            m->timing.cck = 0u;'; P "P19 (17) R18 (b): an instrument writes - m->timing.cck = 0u; in the status block" 17 'R18 \(b\)'
fresh; edit "${GUEST}" '            uint64_t d_cck = m->timing.cck - mark_cck;' '            uint64_t d_cck = m->timing.cck - mark_cck;
            put_dec_width((uint64_t)m->cpu.sr, 0);'; P "P20 (17) R18 (a): a new live read - m->cpu.sr printed in the status block" 17 'R18 \(a\)'
fresh; edit "${GUEST}" '            uint64_t d_cck = m->timing.cck - mark_cck;' '            uint64_t d_cck = m->timing.cck - mark_cck;
            put_dec_width(m->timing.cck, 0);'; P "P21 (17) R18 (a): a second site of an existing path - m->timing.cck printed once more" 17 'R18 \(a\)'
fresh; edit "${GUEST}" '            uint64_t d_cck = m->timing.cck - mark_cck;' '            uint64_t d_cck = m->timing.cck - mark_cck;
            ks_put_hex((uint32_t)(uintptr_t)&m->drive, 8);'; P "P22 (17) R18 (b): &m->drive passed to a function in the status block" 17 'R18 \(b\)'
fresh; inject "${MAIN}" ks_on_status '(void)g_machine.timing.cck;'; P "P23 (17) R18 (c): ks_on_status reads g_machine.timing.cck" 17 'R18 \(c\)'
# R14 (row (7)) - the amended order
fresh; edit "${BUS}" '    while (am_denise_ring_peek(bus->denise, &line)) {
        int deliver' '    bus_pres_push_row(bus, &line);
    while (am_denise_ring_peek(bus->denise, &line)) {
        int deliver'; P "P24 (7) R14 (a): peek and push swapped in am_bus_deliver_rows (a push before the peek)" 7 'R14 \(a\)'
fresh; edit "${BUS}" 'am_denise_ring_release(bus->denise);   /* the slot is the sink'"'"'s for the call only; released before on_frame */' ''; P "P25 (7) R14 (a): the second am_denise_ring_release( removed" 7 'R14 \(a\)'
fresh; inject "${BUS}" am_bus_present 'if (bus->display != NULL && bus->display->on_frame != NULL) bus->display->on_frame(bus->display->ctx);'; P "P26 (7) R14 (a): am_bus_present calls on_frame before on_line" 7 'R14 \(a\)'
# R16 (h)
fresh; inject "${MAIN}" gov_arm_instrument '(void)g_machine.timing.cck;'; P "P27 (17) R16 (h): a machine read in the governor's body (g_machine.timing.cck in gov_arm_instrument)" 17 'R16 \(h\)'
echo "  declared P28 (Form C: ks_on_frame reads g_machine.timing.cck), P29 (Form C: clock written in bus_pres_push_row), P33 (Form C: the g_fb_sink.on_frame = ks_on_frame assignment removed): not applicable - Form C was not adopted"
# R18 (e)
fresh; edit "${GUEST}" '                g_ks_key_line = m->timing.vpos;' '                g_ks_key_line = m->timing.vpos;
                g_ks_key_line = 1u;'; P "P30 (17) R18 (e): a second assignment to g_ks_key_line in guest_run_kickstart" 17 'R18 \(e\)'
fresh; edit "${GUEST}" '            uint64_t d_cck = m->timing.cck - mark_cck;' '            uint64_t d_cck = m->timing.cck - mark_cck;
            g_ks_cck = m->timing.cck;'; P "P31 (17) R18 (e): an m-> read assigned to a file-scope word (g_ks_cck = m->timing.cck;)" 17 'R18 \(e\)'
# R16 (g) - Form H
fresh; edit "${MAIN}" 'gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);' 'gov_field_at(g_machine.timing.lace, g_pres_log.field_lof, g_machine.timing.cck);'; P "P32 (17) R16 (g): Form H, ks_field's call takes g_machine.timing.lace instead of the log's parity" 17 'R16 \(g\)'
fresh; edit "${MAIN}" 'gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck);' 'gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck + (g_machine.timing.frame & 0u));'; P "P32b (17) R16 (g): Form H, ks_field's call gains a second timing read" 17 'R16 \(g\)'
fresh; edit "${FBC}" 's.on_frame = fb_on_frame;' 's.on_frame = NULL;'; P "P34 (17) R16 (g) (i): s.on_frame = fb_on_frame; replaced by s.on_frame = NULL; in am_fb_rpi4_sink" 17 'R16 \(g\) \(i\)'
fresh; edit "${FBC}" '    s.on_frame = fb_on_frame;' ''; P "P34b (17) R16 (g) (i): the line deleted (the same mutant, failing the same way)" 17 'R16 \(g\) \(i\)'
fresh; edit "${MAIN}" '        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        guest_set_present_log' '        g_fb_sink = am_fb_rpi4_sink(&g_fb);
        g_fb_sink.on_frame = NULL;
        g_audio_sink = am_audio_rpi4_sink(&g_audio);
        guest_set_present_log'; P "P35 (17) R16 (g) (ii): g_fb_sink.on_frame = NULL; added after the Kickstart's g_fb_sink = am_fb_rpi4_sink(&g_fb);" 17 'R16 \(g\) \(ii\)'

echo "--- declared, not killable by a check (specification 2.6 and 2.5)"
echo "  declared PQ1: the order samples-then-rows swapped in am_bus_present - matters only to the board's controller sample point; no output of the host sees it (sitting)"
echo "  declared PQ2: a sink that retains the borrowed pointer - the contract is the header's text (2.5 (2))"
echo "  declared PQ3: an instrument's value passed to a non-UART consumer through a local - class (I)'s destination is pinned by statement shape only (2.5 (3))"
echo "  declared PQ4: the flops read at every row's append instead of the marker's only - an equivalent mutant (the drain stores them only for a marker)"
echo "  declared PQ5: the marker's parity read at the drain - equal output unless a LACE write falls between a wrap and the step's end (0 in 30,800 wraps; 2.5 (11))"

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 34 ]; then
    echo "ALL KILLED (P01-P27, P30-P32 with P32b, P34 with P34b and P35 = 34 runs; P28, P29, P33 declared not applicable; PQ1-PQ5 declared), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 34)"
exit 1
