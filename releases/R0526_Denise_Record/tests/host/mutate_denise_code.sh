#!/usr/bin/env bash
#
# R0526 (ADR-0066 Amendment A1; specs/denise_record.md Sec 7, "Code mutants") - THE 18 CODE MUTANTS JT01-JT18, each applied to a scratch
# copy of the model and run against the release's instruments:
#
#   unit     test_denise_unit.c   (T-SPSC, T-CONT (a)-(d), T-LUT) compiled against the mutated am_denise.c
#   machine  test_denise_record_machine.c (T-IMM, T-SLOT, T-LEND, T-FULL) linked against the mutated machine library
#   check    tests/check_component_observation.sh (rows (7) and (8): R12-R14, the E-PROF expiry) on the mutated tree
#   build    the compiler (a _Static_assert, or an error the edit causes)
#
# A mutant is KILLED when at least one instrument fails; the table below names the instrument(s) the specification says kill it, and the
# runner requires that one of THEM did (a mutant killed only by an instrument the specification does not name is reported, not counted).
# Mutants the specification declares behaviour-neutral (JT10, JT11) are killed only by T-CONT's direct reads of the cursor: no
# machine behaviour and no rule of the check tells them apart (that is what the amendment says, A1.D8 (vi)).
# JT13's named instrument beside R14 (b) is R0519's frozen T6 (d), which is a CMake-built suite and is not driven from here: R14 (b) is
# what this runner asserts for it (the gap is stated, not hidden).
#
# The repository is never modified: src/machine, src/hal (for the exporter's unit only), include/aminds and the scripts are copied into a
# temporary directory. The orchestrator's four mutations of the Gate 4 plan are JT01, JT02, JT04, JT05.
#
# Usage:  bash mutate_denise_code.sh <repo-root>
# Exit 0 iff the unmutated copy passes every instrument and every mutant is killed by an instrument the specification names.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0526_code.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0; KILLED=0; TOTAL=0
DEN="src/machine/am_denise.c"; DENH="include/aminds/am_denise.h"; BUS="src/machine/am_bus.c"
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }

bash "${HERE}/extract_lut_builder.sh" "${ROOT}/reference/src/machine/am_chipset.c" "${WORK}/lut.inc" > "${WORK}/lut.txt" || die "the builder was not extracted"
LUTSHA=$(grep -oE 'R0526_BUILDER_SHA256 "[0-9a-f]{64}"' "${WORK}/lut.inc" | grep -oE '[0-9a-f]{64}')

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/CMakeLists.txt" "${T}/CMakeLists.txt"
    cp "${ROOT}/tests/check_component_observation.sh" "${T}/tests/"
}
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
edit_first() {   # <file> <old> <new>: the first occurrence only (the old text must occur at least once)
    OLD="$2" NEW="$3" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; }
        $c = s/\Q$o\E/$n/; die "anchor not found: $o\n" unless $c;' "${T}/$1" || die "an anchor did not match in $1"
}
inject() {
    FN="$2" STMT="$3" perl -0777 -i -pe '
        BEGIN { $f = $ENV{FN}; $s = $ENV{STMT}; }
        $c = () = /^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{/mg;
        die "function $f found $c time(s), want 1\n" if $c != 1;
        s/(^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{)/$1\n    $s/m;' "${T}/$1" || die "function $2 not found in $1"
}
perl_edit() { perl -0777 -i -pe "$2" "${T}/$1" || die "edit failed in $1"; }

# run the instruments on ${T}; sets KILLERS (a space-separated subset of: build unit machine check)
instruments() {
    KILLERS=""
    local B="${WORK}/b"
    rm -rf "${B}"; mkdir -p "${B}"
    if ! bash "${HERE}/build_tree.sh" "${T}" "${B}" > "${B}/lib.log" 2>&1; then KILLERS="build"; return; fi
    if ! cc -std=c17 -O2 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -DR0526_LUT_BUILDER_INC="\"${WORK}/lut.inc\"" -DR0526_LUT_BUILDER_SHA256="\"${LUTSHA}\"" \
            -I"${T}/src/machine" -I"${T}/include" "${HERE}/test_denise_unit.c" -o "${B}/unit" > "${B}/unit.log" 2>&1; then KILLERS="${KILLERS} build"
    elif ! timeout 120 "${B}/unit" > "${B}/unit.out" 2>&1; then KILLERS="${KILLERS} unit"; fi   # a hang (a ring that never empties) is a kill, as a failure is
    if ! cc -std=c17 -O2 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -I"${T}/include" -I"${HERE}" "${HERE}/test_denise_record_machine.c" "${B}/libm.a" -o "${B}/machine" > "${B}/machine.log" 2>&1; then KILLERS="${KILLERS} build"
    elif ! timeout 120 "${B}/machine" > "${B}/machine.out" 2>&1; then KILLERS="${KILLERS} machine"; fi
    if ! (cd "${T}" && timeout 120 bash tests/check_component_observation.sh > "${B}/check.out" 2>&1); then KILLERS="${KILLERS} check"; fi
    KILLERS="$(echo ${KILLERS})"
}
# JT <label> <expected instruments, alternatives separated by '|'>
JT() {
    local label="$1" want="$2" ok=0 w
    instruments
    TOTAL=$((TOTAL + 1))
    for w in ${want//|/ }; do case " ${KILLERS} " in *" ${w} "*) ok=1;; esac; done
    if [ "${ok}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  killed   ${label}: by [${KILLERS}] (the specification names ${want})"
    else BAD=1; echo "  SURVIVED ${label}: killers [${KILLERS:-none}], the specification names ${want}"; fi
}

# R0541 (ADR-0080 D3.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; specs/denise_core1_host.md 8.2 lists this
# runner among the older assertions amended where they live): am_denise_process_reset_only's last store is replayed_serial's release under
# AM_CORES and the plain store under #else, so the line after the cursor's clear is now "#ifdef AM_CORES"; JT11's and JT18's anchors end on
# that line instead of the plain store. The mutation itself is unchanged (the clear removed, or made unconditional), and the runner builds
# the OFF form, where the edited text is the same statement sequence as before.
echo "=== R0526: the 18 code mutants JT01-JT18, against the unit test, the machine test and the check ==="
fresh; instruments
if [ -z "${KILLERS}" ]; then echo "  as required  the unmutated copy passes every instrument (the unit test, the machine test, the check)"; else BAD=1; echo "  UNEXPECTED   the unmutated copy is killed by [${KILLERS}]"; cat "${WORK}/b/"*.out 2>/dev/null | grep FAIL | head; fi

fresh; inject "${DEN}" am_denise_replay '((am_den_record_t *)rec)->digest ^= 1u;'; JT "JT01 am_denise_replay stores digest ^= 1u into the closed record through a cast" "machine|unit|check"
fresh; perl_edit "${BUS}" 's/(        am_denise_ring_release\(bus->denise\);[^\n]*\n)//s or die; s/(        if \(deliver && bus->display->on_line != NULL\) bus->display->on_line\(bus->display->ctx, &line\);)/        am_denise_ring_release(bus->denise);\n$1/ or die'; JT "JT02 release before on_line" "machine|check"
fresh; perl_edit "${BUS}" 's/(        am_denise_ring_release\(bus->denise\);[^\n]*\n)//s or die; s/(            bus->display->on_frame\(bus->display->ctx\);\n        \}\n)/$1        am_denise_ring_release(bus->denise);\n/ or die'; JT "JT03 release after on_frame" "machine|check"
fresh; edit "${DEN}" 'DEN_CLX_PAIR(i, 2, 3, AM_CHIPSET_CLXDAT_SP45_SP67)))' 'DEN_CLX_PAIR(i, 2, 3, AM_CHIPSET_CLXDAT_SP45_SP67) | 1u))'; JT "JT04 one bit of g_clx_hits_lut edited" "unit"
fresh; edit "${DEN}" 'if (den->ring_w - den->ring_r >= AM_DEN_RING) {' 'if (0) {'; JT "JT05 the full-ring guard removed (a full ring overwrites)" "unit|check"
fresh; inject "${DEN}" am_denise_ring_peek '((am_denise_t *)den)->ring_r++;'; JT "JT06 am_denise_ring_peek releases" "unit|check"
fresh; edit_first "${DEN}" 'if (den->cont_serial == rec->serial) { ch = den->cont_hpos; cn = den->cont_n; }' 'if (1) { ch = den->cont_hpos; cn = den->cont_n; }'; JT "JT07 the cursor's key test dropped (in the replay)" "unit"
fresh; edit "${BUS}" '    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;
' ''; JT "JT08 bus_den_process does not read the flag" "machine|check"
fresh; inject "${DEN}" am_denise_reset 'den->ring_overflow = 0u;'; JT "JT09 am_denise_reset clears ring_overflow" "unit|check"
fresh; inject "${DEN}" am_denise_reset 'den->cont_serial = 0u;'; JT "JT10 am_denise_reset clears the cursor (behaviour-neutral: killed only by T-CONT (d)'s direct assertion)" "unit|check"
fresh; edit "${DEN}" '    if (den->cont_serial == rec->serial) { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }
#ifdef AM_CORES' '#ifdef AM_CORES'; JT "JT11 am_denise_process_reset_only does not clear the cursor (behaviour-neutral: killed only by T-CONT (c))" "unit"
fresh; edit "${BUS}" 'if (bus->den_n_pending != 0u && next == bus->den_pending) {' 'if (0) {'; JT "JT12 Denise's slot guard removed from bus_den_open" "machine|check"
fresh; edit "${BUS}" 'if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {' 'if (0) {'; JT "JT13 Paula's slot guard removed (R0519's frozen T6 (d), a CMake suite, is not driven here: R14 (b) is asserted)" "check"
fresh; edit "${DEN}" 'if (den != NULL && den->ring_r != den->ring_w) den->ring_r++;' 'if (den != NULL) den->ring_r++;'; JT "JT14 release unguarded on an empty ring" "unit"
fresh; edit "${DENH}" '#define AM_DEN_RING      2u ' '#define AM_DEN_RING      3u '; JT "JT15 AM_DEN_RING set to 3 (the _Static_assert, at build)" "build"
fresh; edit "${DEN}" 'den->rows_dropped++; den->ring_overflow = 1u;' 'den->ring_overflow = 1u;'; JT "JT16 rows_dropped not incremented in the full-ring case" "unit"
fresh; edit "${DEN}" '    if (den->cont_serial == rec->serial) { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }   /* consumed' '    { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }   /* consumed'; JT "JT17 am_denise_replay clears the cursor unconditionally" "unit"
fresh; edit "${DEN}" '    if (den->cont_serial == rec->serial) { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }
#ifdef AM_CORES' '    { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }
#ifdef AM_CORES'; JT "JT18 am_denise_process_reset_only clears the cursor unconditionally" "unit"

echo
echo "code mutants: ${KILLED} of ${TOTAL} killed by an instrument the specification names"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 18 ]; then echo "ALL KILLED (18), the unmutated copy passes"; exit 0; fi
echo "FAILED: a mutant survived, or the unmutated copy fails, or the count is not 18"
exit 1
