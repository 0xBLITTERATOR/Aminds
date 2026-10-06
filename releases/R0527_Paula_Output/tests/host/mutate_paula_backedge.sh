#!/usr/bin/env bash
#
# R0527 (ADR-0067 Amendment A1; specs/paula_output.md Sec 4) - THE OBSERVATION CHECK'S RULE R15, PROVED BY MUTATION on a scratch tree.
#
#   P01-P35   35 mutants of tests/check_component_observation.sh's R15 (Paula's back-edges, row (8)): each must make the check FAIL with
#             row (8) among the failing lines AND the targeted letter, "R15 (x)", in its message (stronger than R0526's runner, which
#             required the row only);
#   PN1-PN5   negative controls: the real tree passes the check; the unmutated scratch copy passes it; comment-only mentions pass;
#             legitimate edits pass; a scratch tree WITHOUT the root CMakeLists.txt passes.
#
# This is the whole of what "all the runner's mutants killed" means: the 35 listed plus the controls, nothing more (R0524's review, C5:
# a percentage of a list measures only the list). What the check cannot see is A1.D6's P1-P8 and the header of the check.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit whose anchor is not found (or not unique) is an ERROR of the
# runner, never a pass. The repository is never modified: src/hal, src/machine, include/aminds, tools/refexport, the root CMakeLists.txt
# and the scripts are copied into a temporary directory, one mutation at a time, deleted on exit (the conventions of R0526's
# mutate_denise_record.sh, whose small helpers this file re-implements: a script is not a library).
#
# Usage:  bash mutate_paula_backedge.sh <repo-root>
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0527_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0

DEN="src/machine/am_denise.c"
DENH="include/aminds/am_denise.h"
BUS="src/machine/am_bus.c"
MACH="src/machine/am_machine.c"
PAU="src/machine/am_paula.c"
REFX="tools/refexport/refexport.c"
PROFH="include/aminds/am_engine_profile.h"
RPICM="src/hal/rpi4/CMakeLists.txt"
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
# append <file> <text>
append() { printf '\n%s\n' "$2" >> "${T}/$1"; }
# after_first_include <file> <text>: the text on its own line after the file's first #include line
after_first_include() {
    TXT="$2" perl -0777 -i -pe 'BEGIN { $t = $ENV{TXT}; } $c = s/(^[ \t]*#[ \t]*include[^\n]*\n)/$1$t\n/m; die "no #include\n" unless $c;' "${T}/$1" || die "no #include in $1"
}
# perl_edit <file> <perl-code operating on $_ and dying when it did not apply>
perl_edit() { perl -0777 -i -pe "$2" "${T}/$1" || die "edit failed in $1"; }

# kill_check <kind> <label> <script> <pattern-of-failing-line> : the script must exit non-zero with a [FAIL] line matching the pattern
kill_pat() {
    local kind="$1" label="$2" script="$3" pat="$4"
    local out rc ok=1
    out="$(cd "${T}" && bash "${script}" 2>&1)"; rc=$?
    printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | grep -qE "${pat}" || ok=0
    if [ "${kind}" = J ]; then TOTAL=$((TOTAL + 1)); else QTOTAL=$((QTOTAL + 1)); fi
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then
        if [ "${kind}" = J ]; then KILLED=$((KILLED + 1)); else QKILLED=$((QKILLED + 1)); fi
        echo "  killed   ${label} [${script##*/} /${pat}/]"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | cut -c1-230 | sed 's/^/             /'
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, no failing line matching /${pat}/"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[(FAIL|PASS)\]' | cut -c1-160 | sed 's/^/             /'
    fi
    LAST_OUT="${out}"
}
passes() {   # label script
    local out rc
    out="$(cd "${T}" && bash "$2" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then
        echo "  as required  $1: $2 passes"
    else
        BAD=1; echo "  UNEXPECTED   $1: $2 exit ${rc}"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-260 | sed 's/^/             /'
    fi
}
# P <label> <letter>: the check must FAIL, with row (8) among the failing lines and "R15 (<letter>)" in its message
P() { kill_pat J "$1" "${CO}" "^[[:space:]]+\\[FAIL\\] \\(8\\).*R15 \\(${2}\\)"; }

echo "=== R0527: the observation check's R15 (Paula's back-edges), by mutation ==="
echo "--- negative controls"
# PN1: the real tree
out="$(cd "${ROOT}" && bash "${CO}" 2>&1)"; rc=$?
if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  PN1: the real tree passes ${CO}"; else BAD=1; echo "  UNEXPECTED   PN1: the real tree fails ${CO}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-260; fi
# PN2: the unmutated scratch copy
fresh
passes "PN2: the unmutated scratch copy" "${CO}"
# PN3: comment-only mentions
fresh
inject "${BUS}" am_bus_deliver_samples '/* am_paula_process(bus->paula, 0, 0, 0); bus->paula->ring_overflow = 0u; cursor.entry samples_produced ring_w ring_cap aud_flt_bq am_paula_t snapshot = *bus->paula; bus->den_recs[0].pa_n am_paula_state_equal( */'
inject "${MACH}" am_machine_step '/* machine->paula.ring_overflow; machine->paula.cursor.entry; machine->paula.samples_produced; machine->paula.ring_w; am_paula_t *q; am_paula_process( am_paula_sample_at( */'
passes "PN3: comment-only mentions (each of am_paula_process(, ring_overflow, cursor.entry, samples_produced, ring_w, am_paula_t snapshot) in am_bus.c and am_machine.c" "${CO}"
# PN4: legitimate edits
fresh
perl_edit "${BUS}" 's/(static void bus_pa_through\(am_bus_t \*bus, uint64_t last, int deliver\)\n\{.*?\n\}\n)/my $f = $1; $f =~ s{\bp\b}{pau}g; $f/se or die'
edit "${BUS}" 'if (st != AM_OK || pau->cursor.serial == s) return;' 'if (st   !=  AM_OK  ||
            pau->cursor.serial == s) return;'
edit "${BUS}" 'if (bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }' 'if (bus->paula != NULL   &&
        bus->paula->ring_overflow)   {
        return AM_ERROR_CAPACITY;
    }'
edit "${BUS}" '    /* R0519 (ADR-0067 D3): Paula'"'"'s sticky ring-overflow flag, raised only by' '    /* r0527: a comment between the TAP and the flag read */
    /* R0519 (ADR-0067 D3): Paula'"'"'s sticky ring-overflow flag, raised only by'
append "${PAU}" 'static int r0527_ok(const am_den_record_t *rec) { return rec != NULL; }'
passes "PN4: legitimate edits (the local p of bus_pa_through renamed; whitespace inside the status condition and inside a flag read's condition; a comment between the TAP and the flag read; a new const-record function in am_paula.c)" "${CO}"
# PN5: no root CMakeLists.txt
fresh; rm -f "${T}/${ROOTCM}"
passes "PN5: a scratch tree WITHOUT the root CMakeLists.txt" "${CO}"

echo "--- P01-P35: mutants of check_component_observation.sh's R15"
# (a) the callers
fresh; inject "${BUS}" am_bus_deliver_samples '(void)am_paula_process(bus->paula, NULL, 0u, 0u);'; P "P01 (8) R15 (a): a second call of am_paula_process( in am_bus_deliver_samples" a
fresh; inject "${MACH}" am_machine_step '(void)am_paula_process(&machine->paula, NULL, 0u, 0u);'; P "P02 (8) R15 (a): am_paula_process( called in am_machine_step" a
fresh; inject "${BUS}" am_bus_deliver_samples '(void)am_paula_ring_free(bus->paula, 0u);'; P "P03 (8) R15 (a): a second call of am_paula_ring_free( in am_bus_deliver_samples" a
fresh; inject "${BUS}" bus_pa_through '(void)am_paula_sample_at(bus->paula, 0u, NULL);'; P "P04 (8) R15 (a): am_paula_sample_at( called in bus_pa_through" a
fresh; inject "${BUS}" bus_den_open 'bus_pa_through(bus, 0u, 0);'; P "P05 (8) R15 (a): a fourth caller of bus_pa_through( - bus_den_open" a
fresh; inject "${BUS}" am_bus_den_defer 'am_bus_paula_sync(bus);'; P "P06 (8) R15 (a): a fifth caller of am_bus_paula_sync( - am_bus_den_defer" a
fresh; edit "${MACH}" '    am_bus_paula_sync(&machine->bus);
    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;' '    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;'; P "P07 (8) R15 (a): am_bus_paula_sync( removed from am_machine_reset (a listed caller gone: STALE)" a
fresh; inject "${BUS}" am_bus_den_wait 'am_bus_deliver_samples(bus);'; P "P08 (8) R15 (a): a fourth caller of am_bus_deliver_samples( - am_bus_den_wait" a
# (b) the reads
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus->paula->cursor.entry;'; P "P09 (8) R15 (b): bus->paula->cursor.entry read in am_bus_deliver_samples" b
fresh; inject "${MACH}" am_machine_step '(void)machine->paula.samples_produced;'; P "P10 (8) R15 (b): machine->paula.samples_produced read in am_machine_step" b
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus->paula->cursor.serial;'; P "P11 (8) R15 (b): bus->paula->cursor.serial read in am_bus_deliver_samples" b
fresh; inject "${BUS}" am_bus_den_defer '(void)bus->paula->ring_overflow;'; P "P12 (8) R15 (b): a seventh read of the flag in am_bus_den_defer" b
fresh; edit "${MACH}" '    am_bus_paula_sync(&machine->bus);
    if (machine->paula.ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
' '    am_bus_paula_sync(&machine->bus);
'; P "P13 (8) R15 (b): the flag read in am_machine_line_advance deleted (a listed read gone: STALE)" b
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus->paula->ring_cap;'; P "P14 (8) R15 (b): bus->paula->ring_cap named in am_bus.c" b
fresh; inject "${MACH}" am_machine_step '(void)machine->paula.ring_w;'; P "P15 (8) R15 (b): machine->paula.ring_w named in am_machine.c" b
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus->paula->aud_flt_bq[0][0][0];'; P "P16 (8) R15 (b): bus->paula->aud_flt_bq[0][0][0] named in am_bus.c" b
fresh; inject "${BUS}" am_bus_deliver_samples '(void)bus->paula->ring[0];'; P "P17 (8) R15 (b): bus->paula->ring[0] named in am_bus.c" b
# (c) a read of the flag is a failure or a stop; one writer
fresh; edit "${BUS}" 'if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }' 'if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_OK;
    }'; P "P18 (8) R15 (c): enter_one_cck's flag read: the controlled statement changed to return AM_OK;" c
fresh; edit "${BUS}" 'if (bus->paula != NULL && bus->paula->ring_overflow) break;' 'if (bus->paula != NULL && bus->paula->ring_overflow) continue;'; P "P19 (8) R15 (c): am_bus_den_wait's break; replaced by continue;" c
fresh; inject "${BUS}" bus_audio_change 'bus->paula->ring_overflow = 0u;'; P "P20 (8) R15 (c): the bus clears the flag (bus->paula->ring_overflow = 0u; in bus_audio_change)" c
fresh; inject "${PAU}" am_paula_test_shrink_ring 'p->ring_overflow = 1u;'; P "P21 (8) R15 (c): a second writer of the flag in the unit (am_paula_test_shrink_ring)" c
fresh; inject "${BUS}" enter_one_cck 'bus->den_closed_overflow |= bus->paula->ring_overflow;'; P "P22 (8) R15 (c): the flag used as a value in enter_one_cck" c
# (d) order
fresh; edit "${BUS}" 'if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;' 'return AM_OK;'; inject "${BUS}" enter_one_cck 'if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) { return AM_ERROR_CAPACITY; }'; P "P23 (8) R15 (d): enter_one_cck's flag read moved before the am_pa_record_append( call" d
# (e) the record, as Paula's unit reads it
fresh; inject "${PAU}" am_paula_process '(void)rec->reset_only;'; P "P24 (8) R15 (e): rec->reset_only read added in am_paula_process" e
fresh; edit "${PAU}" 'if (rec->closed && p->cursor.entry >= rec->pa_n) {' 'if (p->cursor.entry >= rec->pa_n) {'; P "P25 (8) R15 (e): rec->closed && removed from am_paula_process's final condition (a listed member gone)" e
fresh; inject "${PAU}" am_pa_record_close '(void)rec->digest;'; P "P26 (8) R15 (e): rec->digest read added in am_pa_record_close" e
# (f) the record's Paula list, named outside the unit
fresh; inject "${BUS}" bus_audio_change '(void)bus->den_recs[0].pa_n;'; P "P27 (8) R15 (f): bus->den_recs[0].pa_n read in bus_audio_change" f
fresh; inject "${MACH}" am_machine_reset '(void)machine->bus.den_recs[0].pa[0].kind;'; P "P28 (8) R15 (f): machine->bus.den_recs[0].pa[0].kind read in am_machine_reset" f
# (g) the type
fresh; inject "${BUS}" am_bus_deliver_samples 'am_paula_t snapshot = *bus->paula; (void)snapshot;'; P "P29 (8) R15 (g): am_paula_t snapshot = *bus->paula; (a whole-struct copy) in am_bus_deliver_samples" g
fresh; inject "${MACH}" am_machine_step 'am_paula_t *q = &machine->paula; (void)q;'; P "P30 (8) R15 (g): am_paula_t *q = &machine->paula; in am_machine_step" g
# (b) beyond am_bus.c / am_machine.c, and (a)'s closed-world family
fresh; edit "${REFX}" '    memset(s, 0, sizeof *s); s->opt = opt; s->out = out;' '    memset(s, 0, sizeof *s); s->opt = opt; s->out = out;
    if (s->m.paula.ring_overflow) return 3;'; P "P31 (8) R15 (b): a read of Paula's flag in rx_run of tools/refexport/refexport.c" b
fresh; inject "${MACH}" am_machine_step '(void)am_paula_state_equal(&machine->paula, &machine->paula);'; P "P32 (8) R15 (a): a caller of am_paula_state_equal( (the unit's surface beyond the listed tokens)" a
# (h) the status of am_paula_process
fresh; edit "${BUS}" 'if (st != AM_OK || p->cursor.serial == s) return;' 'if (p->cursor.serial == s) return;'; P "P33 (8) R15 (h): bus_pa_through's status test dropped" h
fresh; edit "${BUS}" 'if (st != AM_OK || p->cursor.serial == s) return;' 'if (st != AM_OK || p->cursor.serial == s) { bus->chipset->den_record_overflow = 1u; return; }'; P "P34 (8) R15 (h): the status used to raise den_record_overflow (Alternative 2's form)" h
fresh; edit "${BUS}" '        if (st != AM_OK || p->cursor.serial == s) return;' '        if (st == AM_ERROR_CAPACITY) bus->den_closed_overflow = 1u;
        if (st != AM_OK || p->cursor.serial == s) return;'; P "P35 (8) R15 (h): a second read of the status in bus_pa_through" h

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 35 ]; then
    echo "ALL KILLED (35 P-mutants, each on its letter), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 35)"
exit 1
