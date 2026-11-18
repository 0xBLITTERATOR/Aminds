#!/usr/bin/env bash
#
# R0529 (ADR-0071 D11, D12; specs/swap_interval.md Sec 4.4) - THE OBSERVATION CHECK'S ROW (16) AND THE AMENDED AND NEW ASSERTIONS OF
# ROW (13) (R10 (f), (h), (i) amended; (k)-(o) new), PROVED BY MUTATION on a scratch tree.
#
#   S01-S29  mutants of tests/check_component_observation.sh: each must make it FAIL, with the targeted row's number among the
#            failing lines (the runner asserts the row's number, as R0524's M24 required). S01-S27 are the specification's;
#            S28 and S29 are two further mutants added at Gate 3 (the header's compile-time assertion; the refusal's busy test);
#   N1-N3    negative controls: the real tree passes, a comment that names a forbidden identifier passes (comment-blind), a
#            one-line function in the unit ends where its braces balance.
#
# Honest gaps, listed so that "100 % of the runner's mutants killed" is read against them: no mutant covers (a)-(g) of the
# specification's 4.3 (the countdown's exactness, the once-per-call count of ks_field, a literal replacing the macro in an
# arithmetic expression, the restore of `current`, the #ifndef AMINDS_BOARD_HASH guards, the lend across fields at run time, the
# exporter and the adapters), nor an edit that keeps every named count and order but changes a printed string.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit whose anchor is not found (or not unique) is an ERROR
# of the runner, never a pass. The repository is never modified: src/hal, src/machine, include/aminds and tools/refexport are
# copied into a temporary directory, one mutation at a time, deleted on exit (the conventions of R0524's
# mutate_component_observation.sh and R0525's mutate_disk_observation.sh, both run UNEDITED against the extended check as well).
#
# [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D7.1, D7.6; spec 10.3 (F-1, C-7):] an API-shape change only: the anchors
# of S13, S14, S20, S22, S25 and S29 follow ks_disk_swap's outcome returns, the gesture block's two statements and the refused insert's
# drive-word write; every mutant still makes the same edit.
#
# Usage:  bash mutate_swap_observation.sh <repo-root>
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0529_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0
QKILLED=0; QTOTAL=0

DSWC="src/hal/am_disk_swap.c"
DSWH="include/aminds/am_disk_swap.h"
MAIN="src/hal/rpi4/main.c"
CO="tests/check_component_observation.sh"

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${CO}" "${T}/tests/"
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

# kill_check <kind> <label> <script> <want-numbers...>: the script must exit non-zero with a [FAIL] (n) for each n
kill_check() {
    local kind="$1" label="$2" script="$3"; shift 3
    local out rc n ok=1 missing=""
    out="$(cd "${T}" && bash "${script}" 2>&1)"; rc=$?
    for n in "$@"; do
        printf '%s\n' "${out}" | grep -qE "^[[:space:]]+\[FAIL\] \(${n}\)" || { ok=0; missing="${missing} (${n})"; }
    done
    if [ "${kind}" = M ]; then TOTAL=$((TOTAL + 1)); else QTOTAL=$((QTOTAL + 1)); fi
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then
        if [ "${kind}" = M ]; then KILLED=$((KILLED + 1)); else QKILLED=$((QKILLED + 1)); fi
        echo "  killed   ${label} [${script##*/} $*]"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | cut -c1-210 | sed 's/^/             /'
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, failing checks missing:${missing:- none}"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[(FAIL|PASS)\]' | cut -c1-160 | sed 's/^/             /'
    fi
    LAST_OUT="${out}"
}
passes() {   # label script [args...]
    local out rc label="$1" script="$2"; shift 2
    out="$(cd "${T}" && bash "${script}" "$@" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then
        echo "  as required  ${label}: ${script} passes"
    else
        BAD=1; echo "  UNEXPECTED   ${label}: ${script} exit ${rc}"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-200 | sed 's/^/             /'
    fi
}
M() { kill_check M "$1" "${CO}" "${@:2}"; }
M() { kill_check M "$1" "${CO}" "${@:2}"; }


echo "=== R0529: the observation check's row (16) and the amended and new assertions of row (13), by mutation ==="
echo "--- negative controls"
# N1: the real tree
out="$(bash "${ROOT}/${CO}" 2>&1)"; rc=$?
if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]' && printf '%s\n' "${out}" | grep -q '\[PASS\] (16)'; then echo "  as required  N1: the real tree passes ${CO}, row (16) included"; else BAD=1; echo "  UNEXPECTED   N1: the real tree fails ${CO}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-200; fi
fresh
passes "N1: the unmutated scratch copy" "${CO}"
# N2: comment-only mentions of forbidden identifiers
fresh
inject "${DSWC}" am_disk_swap_busy '/* am_disk_io_eject am_machine_t uart0_puts g_machine put_dec other->interval ks_field */'
inject "${MAIN}" ks_persist '/* am_disk_swap_fields g_swap AM_DISK_SWAP_INTERVAL_FIELDS */'
inject "${MAIN}" ks_swap_boundary '/* am_disk_io_insert( am_disk_swap_boundary( ks_swap_boundary( */'
passes "N2: comment-only mentions (forbidden identifiers in the unit, the swap's names in ks_persist and ks_swap_boundary)" "${CO}"
# N3: a one-line function in the unit ends where its braces balance
fresh
perl_edit "${DSWC}" 's/int am_disk_swap_busy\(const am_disk_swap_t \*sw\)\n\{\n    return \(sw != NULL && sw->name != NULL\) \? 1 : 0;\n\}/int am_disk_swap_busy(const am_disk_swap_t *sw) { return (sw != NULL \&\& sw->name != NULL) ? 1 : 0; }/ or die "no busy"'
passes "N3: a one-line function definition ends on its own line (a parser that ran it to a column-0 brace would swallow the next function)" "${CO}"

echo "--- S01-S29: mutants of check_component_observation.sh"
fresh; edit "${DSWH}" '} am_disk_swap_t;' '    uint32_t s_extra;
} am_disk_swap_t;'; M "S01 (16) R4a'': a member without a tag" 16
fresh; edit "${DSWH}" '} am_disk_swap_t;' '    uint32_t s_extra;     /* [driver] an extra member */
} am_disk_swap_t;'; M "S02 (16) R4a'': an extra member (the set differs from the pinned five)" 16
fresh; edit "${DSWH}" '/* [driver] N; 0 until a successful init */' '/* [host] N; 0 until a successful init */'; M "S03 (16) R4a'': interval tagged [host]" 16
fresh; inject "${DSWC}" am_disk_swap_busy '(void)am_disk_io_eject(0, 0);'; M "S04 (16) R1 extra: the unit names am_disk_io_eject" 16
fresh; inject "${DSWC}" am_disk_swap_busy 'uart0_puts("x");'; M "S05 (16) R1 extra: the unit names uart0_puts" 16
fresh; inject "${DSWC}" am_disk_swap_busy '(void)g_machine;'; M "S06 (16) R1: the unit names g_machine" 16
fresh; after_first_include "${DSWC}" 'static int s_state;'; M "S07 (16) R3: a file-scope non-const object" 16
fresh; inject "${DSWC}" am_disk_swap_fields 'static uint32_t s_n;'; M "S08 (16) R7: a non-const function-local static" 16
fresh; inject "${DSWC}" am_disk_swap_fields '(void)am_engine_prof_calls;'; M "S09 (16) R6: the unit names a bare global" 16
fresh; inject "${DSWC}" am_disk_swap_fields '(void)other->interval;'; M "S10 (16) R2: a receiver other than sw" 16
fresh; perl_edit "${DSWC}" 's/\bam_disk_swap_interval\b/am_disk_swap_interval_x/g or die'; M "S11 (16) R4b: a listed function removed (am_disk_swap_interval renamed)" 16
fresh; append "${DSWC}" 'static void s_extra(void) {}'; M "S12 (16) R4b: an unlisted function added" 16
fresh; perl_edit "${MAIN}" 's/(    if \(am_disk_swap_begin\(&g_swap, name\) != AM_DISK_SWAP_OK\) \{\n        uart0_puts\("\[R0529\] swap interval refused - the drive is left EMPTY\\n"\);\n        return AM_DM_OUT_EMPTY_ARM;\n    \}\n)//s or die "a"; s/(    rc = am_disk_io_load\(&g_disk_io, name, ks_now_us\(NULL\)\);\n)/    (void)am_disk_swap_begin(&g_swap, name);\n$1/ or die "b"'; M "S13 (13) R10 (h), (m): am_disk_swap_begin moved before the load" 13
fresh; perl_edit "${MAIN}" 's/    if \(am_disk_swap_begin\(&g_swap, name\) != AM_DISK_SWAP_OK\) \{\n        uart0_puts\("\[R0529\] swap interval refused - the drive is left EMPTY\\n"\);\n        return AM_DM_OUT_EMPTY_ARM;\n    \}\n// or die'; M "S14 (13) R10 (h), (m): am_disk_swap_begin deleted from ks_disk_swap" 13
fresh; inject "${MAIN}" ks_disk_swap '(void)am_disk_io_insert(&g_disk_io, m);'; M "S15 (13) R10 (h), (i): am_disk_io_insert re-added to ks_disk_swap" 13
fresh; edit "${MAIN}" '    st = am_disk_io_insert(&g_disk_io, m);   /* R0480: the new diskette is the new baseline (the mirror is seeded) */
    us = ks_now_us(NULL) - t0;' '    st = AM_OK;
    us = ks_now_us(NULL) - t0;'; M "S16 (13) R10 (i), (l): the insert deleted from ks_swap_boundary" 13
fresh; inject "${MAIN}" ks_field '(void)am_disk_io_insert(&g_disk_io, &g_machine);'; M "S17 (13) R10 (i): a second insert in ks_field" 13
fresh; inject "${MAIN}" ks_drain '(void)am_disk_swap_begin(&g_swap, (const char *)&g_swap);'; M "S18 (13) R10 (k): g_swap passed as a second argument" 13
fresh; edit "${MAIN}" '    ks_swap_boundary(&g_machine);          /* R0529 (ADR-0071 D4): the insert is due, or the count advances */
' ''; M "S19 (13) R10 (f), (l): ks_swap_boundary( removed from ks_field" 13
fresh; perl_edit "${MAIN}" 's/#ifndef AMINDS_BOARD_HASH\n    ks_swap_boundary\(&g_machine\);[^\n]*\n#endif\n\n//s or die "a"; s/(            am_dm_outcome_t o = ks_disk_swap\(&g_machine, want\);\n            ks_dm_apply\(prev, o\);\n#endif\n        \}\n    \}\n)/$1    ks_swap_boundary(&g_machine);\n/ or die "b"'; M "S20 (13) R10 (f): ks_swap_boundary( moved after am_disk_select_take(" 13
fresh; inject "${MAIN}" ks_swap_boundary '(void)am_disk_swap_boundary(&g_swap, NULL);'; M "S21 (13) R10 (l): am_disk_swap_boundary( called twice" 13
fresh; perl_edit "${MAIN}" 's/(    if \(am_disk_swap_busy\(&g_swap\)\) \{.*?\n        return AM_DM_OUT_REFUSED_PENDING;\n    \}\n)//s or die "a"; s/(    st = am_disk_io_eject\(&g_disk_io, m\);[^\n]*\n)/$1    (void)am_disk_swap_busy(&g_swap);\n/ or die "b"'; M "S22 (13) R10 (h), (m): the busy test moved after am_disk_io_eject" 13
fresh; edit "${MAIN}" '    _Static_assert(AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS, "ADR-0071 D2: the interval is not below the floor");
' ''; M "S23 (13) R10 (n): the INTERVAL >= FLOOR _Static_assert deleted from main.c" 13
fresh; inject "${MAIN}" ks_persist '(void)am_disk_swap_fields(&g_swap);'; M "S24 (13) R10 (o): ks_persist names am_disk_swap_fields" 13
fresh; perl_edit "${MAIN}" 's/(    st = am_disk_io_insert\(&g_disk_io, m\);[^\n]*\n    us = ks_now_us\(NULL\) - t0;\n)/    (void)am_disk_select_set_current(kbd_input_disk_select(), name);\n$1/ or die "a"; s/(    if \(st != AM_OK\) \{\n        uart0_puts\("\[R0479\] insert refused\\n"\);\n        uart0_puts\("\[R0529\] the drive stays EMPTY\\n"\);\n        g_df0_drive = \(uint8_t\)AM_DM_DRIVE_EMPTY;[^\n]*\n        return;\n    \}\n)    \(void\)am_disk_select_set_current\(kbd_input_disk_select\(\), name\);\n/$1/ or die "b"'; M "S25 (13) R10 (l): ks_swap_boundary's order changed (set_current before the insert)" 13
fresh; perl_edit "${MAIN}" 'my $n = 0; s/(    put_dec\(\(uint64_t\)am_disk_swap_interval\(&g_swap\)\);\n    uart0_puts\(" fields empty\) insert_us=")/    put_dec(AM_DISK_SWAP_INTERVAL_FIELDS);\n    uart0_puts(" fields empty) insert_us=")/ or die'; M "S26 (13) R10 (n): a print names the macro, put_dec(AM_DISK_SWAP_INTERVAL_FIELDS) in ks_swap_boundary" 13
fresh; perl_edit "${MAIN}" 's/    _Static_assert\(AM_DISK_SWAP_WRITE_FIELDS >= [^\n]*\n[^\n]*\n// or die'; M "S27 (13) R10 (n): the transfer-bound _Static_assert deleted from main.c" 13
fresh; edit "${DSWH}" '_Static_assert(AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_WRITE_FIELDS,
               "ADR-0071 D2 (b)(ii): the floor covers the longest DMA write");' ''; M "S28 (16) U4: the header's FLOOR >= WRITE _Static_assert deleted" 16
fresh; perl_edit "${MAIN}" 's/    if \(am_disk_swap_busy\(&g_swap\)\) \{.*?\n        return AM_DM_OUT_REFUSED_PENDING;\n    \}\n//s or die'; M "S29 (13) R10 (h), (m): the busy test deleted from ks_disk_swap" 13

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 29 ]; then
    echo "ALL KILLED (29), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 29)"
exit 1
