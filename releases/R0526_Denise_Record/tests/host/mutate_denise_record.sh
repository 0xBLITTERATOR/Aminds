#!/usr/bin/env bash
#
# R0526 (ADR-0066 Amendment A1; specs/denise_record.md Sec 6.6) - THE OBSERVATION CHECK'S RULES R12-R14, THE E-PROF EXPIRY AND THE
# AMENDED ASSERTIONS, PROVED BY MUTATION on a scratch tree.
#
#   J01-J40, JE1, JE2   42 mutants of tests/check_component_observation.sh: each must make it FAIL, with the targeted row's number
#                       among the failing lines (R0524's M24 required it);
#   JQ1-JQ8             8 mutants of the amended assertions: check_denise_process_structure.sh (5)(9) and (7), check_bus_discipline.sh
#                       (5), and the size assertions (main.c:212, test_disk_drive.c:1405 and :1417): each must fail the named check;
#   JN1-JN5             negative controls: the real tree passes the check; the unmutated scratch copy passes the three scripts; comment-
#                       only mentions pass; legitimate edits pass; a scratch tree WITHOUT the root CMakeLists.txt passes (the three older
#                       runners' scratch trees do not copy it).
#
# This is the whole of what "all the runner's mutants killed" means: the 42 + 8 listed, nothing more (R0524's review, C5: a percentage of
# a list measures only the list). What the check cannot see is the amendment's A1.D8 (i)-(viii) and the header of the check.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit whose anchor is not found (or not unique) is an ERROR of the
# runner, never a pass. The repository is never modified: src/hal, src/machine, include/aminds, tools/refexport, the root CMakeLists.txt
# and the scripts are copied into a temporary directory, one mutation at a time, deleted on exit (the conventions of R0524's
# mutate_component_observation.sh, whose small helpers this file re-implements: a script is not a library).
#
# Usage:  bash mutate_denise_record.sh <repo-root>
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0526_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0
QKILLED=0; QTOTAL=0

DEN="src/machine/am_denise.c"
DENH="include/aminds/am_denise.h"
BUS="src/machine/am_bus.c"
MACH="src/machine/am_machine.c"
PAU="src/machine/am_paula.c"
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
J() { kill_pat J "$1" "${CO}" "^[[:space:]]+\\[FAIL\\] \\(${2}\\)"; }
J7() { J "$1" 7; }
J8() { J "$1" 8; }

echo "=== R0526: the observation check's R12-R14, the E-PROF expiry and the amended assertions, by mutation ==="
echo "--- negative controls"
# JN1: the real tree
for s in "${CO}" "${DS}" "${BD}"; do
    out="$(cd "${ROOT}" && bash "${s}" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  JN1: the real tree passes ${s}"; else BAD=1; echo "  UNEXPECTED   JN1: the real tree fails ${s}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-260; fi
done
# JN2: the unmutated scratch copy
fresh
for s in "${CO}" "${DS}" "${BD}"; do passes "JN2: the unmutated scratch copy" "${s}"; done
# JN3: comment-only mentions
fresh
inject "${BUS}" am_bus_deliver_rows '/* am_denise_ring_release(bus->denise); on_line( on_frame( am_denise_ring_peek( replayed_n replayed_hpos valid ring_overflow ring_w ring_r cont_serial */'
inject "${DEN}" am_denise_ring_release '/* replayed_n replayed_hpos valid; den->ring_w++; den->ring_r++; den->ring_overflow = 1u; den->cont_n = 0u; (am_den_record_t *)rec; memset(rec, 0, 1); */'
inject "${MACH}" am_machine_step '/* machine->denise.ring_overflow; ring_w ring_r valid */'
append "${DENH}" '/* replayed_n valid ring_overflow am_denise_ring_pop AM_ENGINE_PROFILE */'
passes "JN3: comment-only mentions (the ring's words, the retired names, a cast, a write) in the bus, Denise, the machine and the header" "${CO}"
# JN4: legitimate edits
fresh
append "${DEN}" 'static void r0526_ok1(const am_den_record_t *rec) { (void)rec; }
static void r0526_ok2(const struct am_den_record *rec) { (void)rec; }'
perl_edit "${DEN}" 's/(static void den_fold\(am_denise_t \*den, uint64_t serial\)\n\{\n    unsigned b;)/$1\n    unsigned r0526_local = 0u; (void)r0526_local;/ or die'
edit "${BUS}" 'if (bus->den_n_pending != 0u && next == bus->den_pending) {' 'if (bus->den_n_pending   !=  0u
            &&   next == bus->den_pending) {'
passes "JN4: legitimate edits (two more const record functions, one per spelling; a new local; whitespace and a line break inside a slot guard's condition)" "${CO}"
# JN5: no root CMakeLists.txt
fresh; rm -f "${T}/${ROOTCM}"
passes "JN5: a scratch tree WITHOUT the root CMakeLists.txt" "${CO}"

echo "--- J01-J40, JE1, JE2: mutants of check_component_observation.sh"
fresh; edit "${DEN}" 'am_status_t am_denise_replay(am_denise_t *den, const am_den_record_t *rec)' 'am_status_t am_denise_replay(am_denise_t *den, am_den_record_t *rec)'; J7 "J01 (7) R12 (a): am_denise_replay's record parameter loses const"
fresh; edit "${DEN}" 'am_status_t am_denise_continue(am_denise_t *den, const am_den_record_t *rec, unsigned upto_hpos)' 'am_status_t am_denise_continue(am_denise_t *den, am_den_record_t *rec, unsigned upto_hpos)'; J7 "J02 (7) R12 (a): am_denise_continue's loses const"
fresh; edit "${DEN}" 'static void den_replay_range(am_denise_t *den, const am_den_record_t *rec,' 'static void den_replay_range(am_denise_t *den, am_den_record_t *rec,'; J7 "J03 (7) R12 (a): den_replay_range's loses const"
fresh; edit "${DEN}" 'static void den_apply_entry(am_denise_t *den, const am_den_record_t *rec, const am_den_entry_t *e)' 'static void den_apply_entry(am_denise_t *den, am_den_record_t *rec, const am_den_entry_t *e)'; J7 "J04 (7) R12 (a): den_apply_entry's loses const"
fresh; edit "${DEN}" 'void am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec)
{' 'void am_denise_process_reset_only(am_denise_t *den, am_den_record_t *rec)
{'; J7 "J05 (7) R12 (a): am_denise_process_reset_only's loses const"
fresh; edit "${DEN}" 'void am_den_record_close(am_den_record_t *rec)
{' 'void am_den_record_close(const am_den_record_t *rec)
{'; J7 "J06 (7) R12 (b): am_den_record_close made const (a listed writer without a writable record)"
fresh; perl_edit "${DEN}" 's/\bam_den_record_open\b/am_den_record_open_r0526/g or die'; J7 "J07 (7) R12 (b): am_den_record_open renamed (the list's entry has no function)"
fresh; inject "${DEN}" den_apply_entry '(void)(am_den_record_t *)rec;'; J7 "J08 (7) R12 (c): a (am_den_record_t *)rec cast inserted in den_apply_entry"
fresh; inject "${DEN}" am_denise_replay 'memset(&rec->digest, 0, 8);'; J7 "J09 (7) R12 (c): memset(&rec->digest, 0, 8); inserted in am_denise_replay"
fresh; append "${DEN}" 'static void den_x(am_den_record_t *rec) { (void)rec; }'; J7 "J10 (7) R12 (a): a new non-const record function in am_denise.c"
fresh; edit "${DENH}" '    uint64_t digest;          /* FNV-1a over the entries by named field, at close  */' '    uint16_t replayed_n;
    uint64_t digest;          /* FNV-1a over the entries by named field, at close  */'; J7 "J11 (7) R12 (d): the member replayed_n reintroduced in am_den_record_t"
fresh; edit "${PAU}" 'am_status_t am_paula_process(am_paula_t *p, const am_den_record_t *rec,' 'am_status_t am_paula_process(am_paula_t *p, am_den_record_t *rec,'; J8 "J12 (8) R12 (a): am_paula_process's loses const"
fresh; edit "${PAU}" 'void am_pa_record_close(am_den_record_t *rec)' 'void am_pa_record_close(const am_den_record_t *rec)'; J8 "J13 (8) R12 (b): am_pa_record_close made const"
fresh; inject "${PAU}" am_paula_process 'memset(rec, 0, 1);'; J8 "J14 (8) R12 (c): memset(rec, 0, 1); inserted in am_paula_process"
fresh; append "${PAU}" 'static void r0526_pa(am_den_record_t *rec) { (void)rec; }'; J8 "J15 (8) R12 (a): a new non-const record function in am_paula.c"
fresh; perl_edit "${PAU}" 's/am_status_t am_paula_test_append\(am_den_record_t \*rec, uint8_t kind, uint8_t hpos,\n[^\n]*\n\{\n[^\n]*\n\}\n//s or die'; J8 "J16 (8) R12 (b): am_paula_test_append deleted"
fresh; after_first_include "${DEN}" 'static int r0526_second;'; J7 "J17 (7) R3: a file-scope static int added to am_denise.c"
fresh; edit "${DEN}" 'static const uint16_t g_clx_hits_lut[64] = {' 'static uint16_t g_clx_hits_lut[64] = {'; J7 "J18 (7) R3: const removed from g_clx_hits_lut"
fresh; inject "${DEN}" den_collide_rebuild 'static int r0526_ready;'; J7 "J19 (7) R7: a function-local static added to den_collide_rebuild"
fresh; inject "${DEN}" am_denise_ring_release 'den->ring_w++;'; J7 "J20 (7) R13 (a): ring_w++ added to am_denise_ring_release"
fresh; inject "${DEN}" am_denise_replay 'den->ring_r++;'; J7 "J21 (7) R13 (b): den->ring_r++ added to am_denise_replay"
fresh; inject "${DEN}" am_denise_ring_release 'den->ring[0].valid = 0u;'; edit "${DENH}" 'typedef struct am_den_row {
' 'typedef struct am_den_row {
    uint8_t  valid;
'; J7 "J22 (7) R13 (c): valid written in am_denise_ring_release (and the member restored)"
fresh; edit "${DEN}" 'int am_denise_ring_peek(const am_denise_t *den, am_display_line_t *out)' 'int am_denise_ring_peek(am_denise_t *den, am_display_line_t *out)'; J7 "J23 (7) R13 (d): am_denise_ring_peek's den loses const"
fresh; inject "${DEN}" am_denise_replay '(void)den->ring_r;'; J7 "J24 (7) R13 (e): a second den->ring_r read added to am_denise_replay"
fresh; inject "${DEN}" am_denise_ring_release 'den->ring_overflow = 1u;'; J7 "J25 (7) R13 (f): den->ring_overflow = 1u added to am_denise_ring_release"
fresh; inject "${DEN}" den_fold 'den->cont_n = 0u;'; J7 "J26 (7) R13 (g): den->cont_n = 0u added to den_fold"
fresh; edit "${BUS}" '    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;
' ''; inject "${BUS}" am_bus_deliver_rows 'if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;'; J7 "J27 (7) R13 (h): bus_den_process no longer reads the flag; am_bus_deliver_rows does"
fresh; inject "${MACH}" am_machine_step '(void)machine->denise.ring_overflow;'; J7 "J28 (7) R13 (h): am_machine_step reads machine->denise.ring_overflow as well"
fresh; edit "${BUS}" '    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;' '    { am_denise_t *d = bus->denise; if (d->ring_overflow) bus->chipset->den_record_overflow = 1u; }'; J7 "J29 (7) R13 (h): the flag read through an alias (am_denise_t *d = bus->denise)"
fresh; inject "${BUS}" bus_den_process '(void)bus->denise->ring_w;'; J7 "J30 (7) R13 (i): bus->denise->ring_w named in am_bus.c"
fresh; perl_edit "${BUS}" 's/(        am_denise_ring_release\(bus->denise\);[^\n]*\n)//s or die; s/(        if \(deliver && bus->display->on_line != NULL\) bus->display->on_line\(bus->display->ctx, &line\);)/        am_denise_ring_release(bus->denise);\n$1/ or die'; J7 "J31 (7) R14 (a): am_denise_ring_release called before on_line"
fresh; perl_edit "${BUS}" 's/(        am_denise_ring_release\(bus->denise\);[^\n]*\n)//s or die; s/(            bus->display->on_frame\(bus->display->ctx\);\n        \}\n)/$1        am_denise_ring_release(bus->denise);\n/ or die'; J7 "J32 (7) R14 (a): am_denise_ring_release called after on_frame"
fresh; edit "${BUS}" '        am_denise_ring_release(bus->denise);   /* the slot is the sink'"'"'s for the call only; released before on_frame */' '        am_denise_ring_release(bus->denise);   /* the slot is the sink'"'"'s for the call only; released before on_frame */
        am_denise_ring_release(bus->denise);'; J7 "J33 (7) R14 (a): a second am_denise_ring_release call in am_bus_deliver_rows"
fresh; edit "${BUS}" '        if (deliver && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);' '        if (deliver && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);
        (void)am_denise_ring_peek(bus->denise, &line);'; J7 "J34 (7) R14 (a): am_denise_ring_peek called a second time, after on_line"
fresh; edit "${BUS}" 'if (bus->den_n_pending != 0u && next == bus->den_pending) {' 'if (0) {'; J7 "J35 (7) R14 (b): Denise's slot guard deleted from bus_den_open"
fresh; edit "${BUS}" 'if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {' 'if (0) {'; J7 "J36 (7) R14 (b): Paula's slot guard deleted from bus_den_open"
fresh; edit "${BUS}" 'Denise has not processed (ADR-0066 R-DN1) - the step fails */
        bus->chipset->den_record_overflow = 1u;' 'Denise has not processed (ADR-0066 R-DN1) - the step fails */
        (void)0;'; J7 "J37 (7) R14 (b): the guard's block no longer raises den_record_overflow"
fresh; perl_edit "${DEN}" 's/#ifdef AM_ENGINE_PROFILE\n(\s*am_engine_prof_quiet_clocks[^\n]*\n)#endif\n/$1/ or die'; J7 "J38 (7) E-PROF (b): the #ifdef AM_ENGINE_PROFILE / #endif around the am_engine_prof_quiet_clocks += statement deleted"
fresh; edit "${PROFH}" 'AM_ENGINE_PROF_BEGIN(id, cls_expr)
#define AM_ENGINE_PROF_END(id)
' 'AM_ENGINE_PROF_BEGIN(id, cls_expr) (void)0;
#define AM_ENGINE_PROF_END(id)
'; J7 "J39 (7) E-PROF (a): AM_ENGINE_PROF_BEGIN made non-empty in the non-profile branch of the header"
fresh; edit "${DEN}" 'am_status_t am_denise_replay(am_denise_t *den, const am_den_record_t *rec)' 'am_status_t am_denise_replay(am_denise_t *den, struct am_den_record *rec)'; J7 "J40 (7) R12 (a): am_denise_replay's record respelled struct am_den_record * (non-const) - the spelling the first census missed"
fresh; append "${RPICM}" 'target_sources(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/src/machine/am_engine_profile.c)'; J7 "JE1 (7) E-PROF (c): am_engine_profile.c added to a target_sources outside the option's block"
fresh; append "${ROOTCM}" 'add_compile_definitions(AM_ENGINE_PROFILE)'; J7 "JE2 (7) E-PROF (d): add_compile_definitions(AM_ENGINE_PROFILE) added to the root CMakeLists.txt"

echo "--- JQ1-JQ8: mutants of the amended assertions"
Q() { kill_pat Q "$1" "$2" "$3"; }
fresh; edit "${DS}" ' rows_dropped ring_overflow cont_serial' ' rows_dropped cont_serial'; Q "JQ1 (5)(9): ring_overflow removed from the except list (a field without a reset line)" "${DS}" '^[[:space:]]+\[FAIL\] \(5\)\(9\)'
fresh; edit "${DS}" ' ring_overflow cont_serial cont_hpos' ' ring_overflow cont_hpos'; Q "JQ2 (5)(9): cont_serial removed from the except list" "${DS}" '^[[:space:]]+\[FAIL\] \(5\)\(9\)'
fresh; perl_edit "${DENH}" 's/^void am_denise_ring_release\(am_denise_t \*den\);\n//m or die'; Q "JQ3 (7): the am_denise_ring_release declaration removed from am_denise.h" "${DS}" '^[[:space:]]+\[FAIL\] \(7\)'
fresh; perl_edit "${DENH}" 's/^int am_denise_ring_peek\(const am_denise_t \*den, am_display_line_t \*out\);\n//m or die'; Q "JQ4 (7): the am_denise_ring_peek declaration removed from am_denise.h" "${DS}" '^[[:space:]]+\[FAIL\] \(7\)'
fresh; inject "${MACH}" am_machine_step 'am_denise_ring_release(&machine->denise);'; Q "JQ5: am_denise_ring_release( called in am_machine.c" "${BD}" 'display-sink boundary'
fresh; inject "${MACH}" am_machine_step '(void)am_denise_ring_peek(&machine->denise, 0);'; Q "JQ6: am_denise_ring_peek( called in am_machine.c" "${BD}" 'display-sink boundary'
fresh; inject "${BUS}" bus_den_process '(void)am_denise_ring_pop(bus->denise, 0);'; Q "JQ7: a call to am_denise_ring_pop( reintroduced in am_bus.c" "${BD}" 'display-sink boundary'
# JQ8: a member added to am_denise_t moves sizeof(am_machine_t): the three assertions that pin it (main.c:212's _Static_assert and
# test_disk_drive.c:1405 and :1417's CHECKs) carry the number, which is EXTRACTED from the repository's files, not retyped here.
{
    fresh
    edit "${DENH}" '    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;
} am_denise_t;' '    uint64_t cont_serial; int16_t cont_hpos; uint16_t cont_n;
    uint64_t r0526_extra;
} am_denise_t;'
    n_main=$(grep -oE '_Static_assert\(sizeof\(am_machine_t\) == [0-9]+u' "${ROOT}/src/hal/rpi4/main.c" | grep -oE '[0-9]+' | tail -1)
    n_t1=$(grep -oE 'CHECK\(sizeof\(am_machine_t\) == [0-9]+u' "${ROOT}/tests/machine/test_disk_drive.c" | grep -oE '[0-9]+' | tail -1)
    n_t2=$(grep -oE 'sizeof\(am_machine_t\) == [0-9]+u,   /\* R0526' "${ROOT}/tests/machine/test_disk_drive.c" | grep -oE '[0-9]+' | head -1)
    [ -n "${n_main}" ] && [ -n "${n_t1}" ] && [ -n "${n_t2}" ] || die "JQ8: a size assertion was not found in main.c or test_disk_drive.c"
    printf '#include <stdio.h>\n#include "aminds/am_machine.h"\nint main(void){printf("%%zu\\n", sizeof(am_machine_t));return 0;}\n' > "${WORK}/probe.c"
    cc -std=c17 -I"${T}/include" "${WORK}/probe.c" -o "${T}/probe" 2>"${T}/probe.err" || die "JQ8: the probe did not build: $(cat "${T}/probe.err")"
    sz=$("${T}/probe")
    QTOTAL=$((QTOTAL + 1))
    printf '#include "aminds/am_machine.h"\n_Static_assert(sizeof(am_machine_t) == %su, "main.c:212 as extracted");\nint main(void){return 0;}\n' "${n_main}" > "${WORK}/build_kill.c"
    if ! cc -std=c17 -I"${T}/include" "${WORK}/build_kill.c" -o "${T}/build_kill" 2>/dev/null && [ "${sz}" != "${n_main}" ] && [ "${sz}" != "${n_t1}" ] && [ "${sz}" != "${n_t2}" ]; then
        QKILLED=$((QKILLED + 1))
        echo "  killed   JQ8: a member added to am_denise_t makes sizeof(am_machine_t) ${sz}; main.c:212's _Static_assert (${n_main}) fails to build (a build-time kill) and test_disk_drive.c:1405 (${n_t1}) and :1417 (${n_t2}) fail at run time (a run-time kill)"
    else
        BAD=1; echo "  SURVIVED JQ8: sizeof ${sz} against ${n_main} / ${n_t1} / ${n_t2}"
    fi
    # the unmutated tree's figure equals the three (the figures are asserted, not predicted)
    fresh
    cc -std=c17 -I"${T}/include" "${WORK}/probe.c" -o "${T}/probe" 2>/dev/null || die "JQ8: the unmutated probe did not build"
    sz0=$("${T}/probe")
    if [ "${sz0}" = "${n_main}" ] && [ "${sz0}" = "${n_t1}" ] && [ "${sz0}" = "${n_t2}" ]; then echo "  as required  JQ8's control: the unmutated tree's sizeof(am_machine_t) is ${sz0}, the figure all three assertions carry"; else BAD=1; echo "  UNEXPECTED   JQ8's control: sizeof ${sz0} against ${n_main} / ${n_t1} / ${n_t2}"; fi
}

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed; the amended assertions: ${QKILLED} of ${QTOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 42 ] && [ "${QTOTAL}" -eq 8 ]; then
    echo "ALL KILLED (42 + 8 = 50), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 42 + 8)"
exit 1
