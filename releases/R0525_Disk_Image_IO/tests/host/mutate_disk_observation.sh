#!/usr/bin/env bash
#
# R0525 (ADR-0068 Amendment A2 D9, specs/disk_io.md Sec 4.6 and 5.7) - THE
# OBSERVATION CHECK'S ROWS (10)-(15) AND THE THREE AMENDED ASSERTIONS, PROVED
# BY MUTATION on a scratch tree.
#
#   D01-D62  mutants of tests/check_component_observation.sh: each must make
#            it FAIL, with the targeted check's number among the failing lines;
#   QD1-QD8  mutants of the amended assertions: tools/check_rpi4_boot_image.sh
#            (the load clause QD1-QD3, the write clause QD4-QD7) and
#            tests/check_board_hash.sh (10) (QD8): each must fail the clause;
#   N1-N6    negative controls: the real tree passes the four scripts, the
#            unmutated scratch copy passes, comment-only mentions pass, reads
#            of a published member / a const alias / a comparison are not
#            writes, the exporter's `s->inserted == &s->medium2` is not an
#            assignment, one-line function definitions end on their own line.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit
# whose anchor is not found (or not unique) is an ERROR of the runner, never a
# pass. The repository is never modified: src/hal, src/machine, include/aminds,
# tools/refexport, tools/check_rpi4_boot_image.sh and the scripts are copied
# into a temporary directory, one mutation at a time, deleted on exit (the
# conventions of releases/R0524_Input_Host_Halves/tests/host/
# mutate_component_observation.sh, which is run UNEDITED against the extended
# check as well).
#
# Usage:  bash mutate_disk_observation.sh <repo-root> [<bench-rpi4-build-dir>]
#   The boot-image script's binary clauses need the ELF and the image: the
#   second argument names a build directory holding aminds_rpi4_boot.elf and
#   kernel8.img (default <repo-root>/build-r0525-bench-rpi4); the toolchain
#   comes from RPI4_OBJDUMP / RPI4_NM / RPI4_READELF as for the script itself.
# Exit 0 iff every control and every mutant behaved as required.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
BENCH="${2:-${ROOT}/build-r0525-bench-rpi4}"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0525_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0
QKILLED=0; QTOTAL=0

DIOC="src/hal/am_disk_io.c"
DIOH="include/aminds/am_disk_io.h"
RX="tools/refexport/refexport.c"
MAIN="src/hal/rpi4/main.c"
GUEST="src/hal/rpi4/guest.c"
CO="tests/check_component_observation.sh"
BHS="tests/check_board_hash.sh"
IB="tests/check_input_boundary.sh"
BRI="tools/check_rpi4_boot_image.sh"
ELF="${BENCH}/aminds_rpi4_boot.elf"
IMG="${BENCH}/kernel8.img"

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${BRI}" "${T}/tools/"
    mkdir -p "${T}/tests/execution/frozen" && cp "${ROOT}/tests/execution/frozen/rulez68k.bin" "${ROOT}/tests/execution/frozen/rulez68k.bin.sha256" "${T}/tests/execution/frozen/"   # the boot-image script reads it (R0375 clause)
    cp "${ROOT}/${CO}" "${ROOT}/${IB}" "${ROOT}/${BHS}" "${T}/tests/"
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
# kill_boot <label> <regex>: tools/check_rpi4_boot_image.sh (run on the real ELF and image, its source-level clauses on the
# scratch main.c) must exit non-zero with a [FAIL] line matching <regex>
kill_boot() {
    local label="$1" re="$2" out rc
    out="$(cd "${T}" && bash "${BRI}" "${ELF}" "${IMG}" 2>&1)"; rc=$?
    QTOTAL=$((QTOTAL + 1))
    if [ "${rc}" -ne 0 ] && printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | grep -qE "${re}"; then
        QKILLED=$((QKILLED + 1))
        echo "  killed   ${label} [${BRI##*/}]"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | cut -c1-210 | sed 's/^/             /'
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, no [FAIL] line matches /${re}/"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | cut -c1-200 | sed 's/^/             /'
    fi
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
Q() { kill_check Q "$1" "$2" "${@:3}"; }

# the cross tools, if the caller did not set them: from the bench build's own cache (RPI4_TOOLCHAIN_BIN)
if [ -z "${RPI4_OBJDUMP:-}" ] && [ -f "${BENCH}/CMakeCache.txt" ]; then
    TCB="$(sed -n 's/^RPI4_TOOLCHAIN_BIN:[A-Z]*=//p' "${BENCH}/CMakeCache.txt" | head -1)"
    if [ -n "${TCB}" ]; then
        export RPI4_OBJDUMP="${TCB}/aarch64-none-elf-objdump" RPI4_NM="${TCB}/aarch64-none-elf-nm" RPI4_READELF="${TCB}/aarch64-none-elf-readelf"
    fi
fi
[ -f "${ELF}" ] && [ -f "${IMG}" ] || die "no ${ELF} / ${IMG}: pass the bench build directory as the second argument"

echo "=== R0525: the observation check's rows (10)-(15) and the three amended assertions, by mutation ==="
echo "--- negative controls"
# N1: the real tree
for s in "${CO}" "${BHS}" "${IB}"; do
    out="$(bash "${ROOT}/${s}" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  N1: the real tree passes ${s}"; else BAD=1; echo "  UNEXPECTED   N1: the real tree fails ${s}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-200; fi
done
out="$(bash "${ROOT}/${BRI}" "${ELF}" "${IMG}" 2>&1)"; rc=$?
if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  N1: the real tree passes ${BRI}"; else BAD=1; echo "  UNEXPECTED   N1: the real tree fails ${BRI}"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-200; fi
# N2: the unmutated scratch copy
fresh
for s in "${CO}" "${BHS}" "${IB}"; do passes "N2: the unmutated scratch copy" "${s}"; done
passes "N2: the unmutated scratch copy" "${BRI}" "${ELF}" "${IMG}"
# N3: comment-only mentions
fresh
inject "${DIOC}" am_disk_io_stats '/* am_machine_t */'
inject "${DIOC}" am_disk_io_retry_pending '/* io->medium, io->card_gen */'
inject "${DIOC}" am_disk_io_published_generation '/* io->card_gen, am_disk_io_persist( */'
inject "${MAIN}" ks_persist '/* g_machine.timing.frame */'
inject "${MAIN}" ks_drain '/* g_disk_io.commits, generation, g_disk_medium */'
passes "N3: comment-only mentions (am_machine_t and io->card_gen in host and machine functions, g_machine.timing.frame in ks_persist, g_disk_io.commits and generation in main.c)" "${CO}"
# N4: reads, a const alias and a comparison are not writes
fresh
inject "${DIOC}" am_disk_io_stats '(void)io->pub_seq;'
inject "${DIOC}" am_disk_io_retry_pending 'const uint8_t *r0525_q = io->mirror; (void)r0525_q;'
inject "${DIOC}" am_disk_io_load '(void)(io->pub_seq == io->card_seq);'
passes "N4: a read of a published member, a const alias of one and a comparison in host functions are not writes" "${CO}"
# N5: the exporter's comparison `s->inserted == &s->medium2` is not an assignment
fresh
grep -q 's->inserted == &s->medium2' "${T}/${RX}" || die "N5: the exporter does not hold the comparison"
passes "N5: s->inserted == &s->medium2 is a comparison, not an assignment (R9)" "${CO}"
# N6: a one-line definition ends on its own line
fresh
perl_edit "${DIOC}" 's/int am_disk_io_retry_pending\(const am_disk_io_t \*io\)\n\{\n    return io->retry;\n\}/int am_disk_io_retry_pending(const am_disk_io_t *io) { return io->retry; }/ or die "no retry_pending"'
passes "N6: one-line function definitions end on their own line (a parser that ran them to a column-0 brace would swallow the next function)" "${CO}"

echo "--- D01-D62: mutants of check_component_observation.sh"
fresh; edit "${DIOH}" '} am_disk_io_t;' '    uint32_t r0525_extra;
} am_disk_io_t;'; M "D01 (10) R4a': a member without a tag" 10
fresh; edit "${DIOH}" '/* [host] a run failed: scan again on the cadence */' '/* a run failed: scan again on the cadence */'; M "D02 (10) R4a': the [host] tag removed from retry" 10
fresh; edit "${DIOH}" '/* [host] a run failed: scan again on the cadence */' '/* [both] a run failed: scan again on the cadence */'; M "D03 (10) R4a': retry carries [both]" 10
fresh; edit "${DIOH}" '/* [host] a run failed: scan again on the cadence */' '/* [published] a run failed: scan again on the cadence */'; M "D04 (10) R4a': retry's tag moved to [published] (the sets differ)" 10
fresh; edit "${DIOH}" '/* [published] the medium as of the last publication */' '/* [host] the medium as of the last publication */'; M "D05 (10) R4a': mirror's tag changed to [host]" 10
fresh; inject "${DIOC}" am_disk_io_persist '(void)sizeof(am_machine_t);'; M "D06 (11) R1: persist names am_machine_t" 11
fresh; inject "${DIOC}" am_disk_io_persist '(void)am_storage_write_sectors(0, 0, 0u, 0u);'; M "D07 (11) R1 extra: persist uses am_storage_write_sectors" 11
fresh; inject "${DIOC}" am_disk_io_load '(void)io->medium;'; M "D08 (11) R4d': load names io->medium" 11
fresh; inject "${DIOC}" am_disk_io_persist '(void)io->pub_mark;'; M "D09 (11) R4d': persist names io->pub_mark" 11
fresh; inject "${DIOC}" am_disk_io_persist 'io->mirror[0] = 0u;'; M "D10 (11) R4d' write: persist writes io->mirror" 11
fresh; inject "${DIOC}" am_disk_io_persist 'io->pub_seq++;'; M "D11 (11) R4d' write: persist increments io->pub_seq" 11
fresh; inject "${DIOC}" am_disk_io_persist 'memset(io->pub_gen, 0, sizeof io->pub_gen);'; M "D12 (11) R4d' write: persist memsets io->pub_gen" 11
fresh; inject "${DIOC}" am_disk_io_load 'io->lent = NULL;'; M "D13 (11) R4d' write: load writes io->lent" 11
fresh; inject "${DIOC}" am_disk_io_persist 'uint8_t *r0525_p = io->mirror; (void)r0525_p;'; M "D14 (11) R4d' alias: persist takes a non-const alias of io->mirror" 11
fresh; inject "${DIOC}" am_disk_io_load 'am_disk_io_publish(io, 0);'; M "D15 (11) R4d' call: load calls the machine half's publish" 11
fresh; after_first_include "${DIOC}" 'static int r0525_state;'; M "D16 (11) R3: a file-scope static int in am_disk_io.c" 11
fresh; inject "${DIOC}" am_disk_io_stats '(void)am_engine_prof_calls;'; M "D17 (11) R6: stats names am_engine_prof_calls" 11
fresh; inject "${DIOC}" am_disk_io_stats 'static uint32_t r0525_n;'; M "D18 (11) R7: a function-local static in stats" 11
fresh; inject "${DIOC}" am_disk_io_stats '(void)r0525_s->x;'; M "D19 (11) R2: stats gains a receiver outside [io out]" 11
fresh; append "${DIOC}" 'static void r0525_extra(void) {}'; M "D20 (11) R4b: a function in no group" 11
fresh; perl_edit "${DIOC}" 's/\bam_disk_io_stats\b/r0525_stats/g or die'; M "D21 (11) R4b: stats renamed: a listed function that does not exist" 11
fresh; inject "${DIOC}" am_disk_io_retry_pending 'am_disk_io_t *r0525_alias = (am_disk_io_t *)io; (void)r0525_alias;'; M "D22 (11) R4c: retry_pending declares an alias of the unit" 11
fresh; inject "${DIOC}" am_disk_io_publish '(void)io->card_gen[0];'; M "D23 (12) R4d': publish names io->card_gen" 12
fresh; inject "${DIOC}" am_disk_io_insert 'io->retry = 0u;'; M "D24 (12) R4d': insert writes io->retry" 12
fresh; inject "${DIOC}" am_disk_io_publish '(void)am_disk_io_persist(io);'; M "D25 (12) R4d' call: publish calls persist" 12
fresh; inject "${DIOC}" am_disk_io_eject '(void)am_disk_io_load(io, "x", 0u);'; M "D26 (12) R4d' call: eject calls load" 12
fresh; inject "${DIOC}" am_disk_io_publish 'am_disk_io_t *r0525_alias2 = io; (void)r0525_alias2;'; M "D27 (12) R4c: publish declares an alias of the unit" 12
fresh; inject "${MAIN}" ks_drain '(void)g_disk_medium.generation;'; M "D28 (13) R10 (b): main.c names g_disk_medium outside its definition and the init" 13
fresh; inject "${MAIN}" ks_drain '(void)g_disk_io.commits;'; M "D29 (13) R10 (a): main.c names g_disk_io.commits" 13
fresh; inject "${MAIN}" ks_drain '(void)am_storage_write_sectors(&g_ks_bd, 0, 0u, 1u);'; M "D30 (13) R10 (d): a second am_storage_write_sectors( call" 13
fresh; inject "${MAIN}" ks_disk_swap '(void)am_storage_load(&g_ks_bd, &g_ks_env, name, 0, 0u);'; M "D31 (13) R10 (d): ks_disk_swap calls am_storage_load directly" 13
fresh; inject "${MAIN}" ks_disk_swap '(void)am_machine_disk_eject(m);'; M "D32 (13) R10 (e): ks_disk_swap calls the machine's eject" 13
fresh; edit "${MAIN}" '        (void)am_machine_disk_insert(&g_machine, &g_rpo_medium);
' ''; M "D33 (13) R5: the insert in rpo_disk_drain_cb deleted: E-RPO stale" 13
fresh; edit "${MAIN}" '#if !defined(AM_ENGINE_PROFILE) && !defined(AMINDS_KICKSTART)   /* the R-PO stage'"'"'s own sinks' '#if !defined(AM_ENGINE_PROFILE)   /* the R-PO stage'"'"'s own sinks'; M "D34 (13) R10 (e): !defined(AMINDS_KICKSTART) removed from the condition guarding the R-PO block" 13
fresh; after_first_include "${MAIN}" 'static am_storage_medium_view_t g_ks_view;'; M "D35 (13) R10 (c): g_ks_view reintroduced" 13
fresh; after_first_include "${MAIN}" 'static void ks_quiet(void *ctx, am_storage_quiet_t *out) {}'; M "D36 (13) R10 (c): ks_quiet reintroduced" 13
fresh; edit "${MAIN}" '    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
}' '    ks_persist();
    am_disk_io_publish(&g_disk_io, &g_machine);
}'; M "D37 (13) R10 (f): ks_persist moved before the publication in ks_field" 13
fresh; edit "${MAIN}" '    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
}' '    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
    (void)0;
}'; M "D38 (13) R10 (f): a statement after ks_persist(); in ks_field" 13
fresh; edit "${MAIN}" '    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
}' '    am_disk_io_publish(&g_disk_io, 0);
    ks_persist();
}'; M "D39 (13) R10 (f): the publication given 0 for the machine" 13
fresh; perl_edit "${MAIN}" 's/    ks_persist\(\);\n    if \(am_disk_io_retry_pending/    if (am_disk_io_retry_pending/ or die "a"; s/(    rc = am_disk_io_load\(&g_disk_io, name, ks_now_us\(NULL\)\);\n)/$1    ks_persist();\n/ or die "b"'; M "D40 (13) R10 (h): in ks_disk_swap ks_persist() moved after am_disk_io_load(" 13
fresh; edit "${MAIN}" '        (void)am_disk_io_reinsert(&g_disk_io, m);
' ''; M "D41 (13) R10 (h): the reinsert deleted from ks_disk_swap" 13
fresh; inject "${MAIN}" ks_drain '(void)am_disk_io_persist(&g_disk_io);'; M "D42 (13) R10 (g): a second am_disk_io_persist( call outside ks_persist" 13
fresh; inject "${MAIN}" ks_drain 'ks_persist();'; M "D43 (13) R10 (g): a third ks_persist(); call" 13
fresh; edit "${RX}" 'load_file(ev->path, spare->bytes, sizeof spare->bytes, &got, sha)' 'load_file(ev->path, s->medium2.bytes, sizeof s->medium2.bytes, &got, sha)'; M "D44 (14) R9: the unfixed load into medium2 restored" 14
fresh; edit "${RX}" '(s->inserted == &s->medium2) ? &s->medium : &s->medium2;' '&s->medium2;'; M "D45 (14) R9: the spare expression replaced by &s->medium2" 14
fresh; perl_edit "${RX}" 's/        \(void\)am_machine_disk_eject\(&s->m\); s->inserted = NULL;\n//m or die "a"; s/(#endif\n        \}\n    \}\n    return -1;)/        (void)am_machine_disk_eject(&s->m); s->inserted = NULL;\n$1/ or die "b"'; M "D46 (14) R9: the eject moved after the insert in the block" 14
fresh; edit "${RX}" 'if (am_machine_disk_eject(&s->m) != AM_OK) return -1; s->inserted = NULL; return 0;' 'if (am_machine_disk_eject(&s->m) != AM_OK) return -1; return 0;'; M "D47 (14) R9: s->inserted = NULL removed from the eject case" 14
fresh; inject "${RX}" apply_event 's->inserted = &s->medium;'; M "D48 (14) R9: an extra assignment of ->inserted in apply_event" 14
fresh; edit "${RX}" 'if (opt->adf_path) { if (load_file(opt->adf_path, s->medium.bytes,' 'if (opt->adf_path) { if (am_machine_disk_insert(&s->m, &s->medium) != AM_OK) { RX_DETACH(); return 3; } if (load_file(opt->adf_path, s->medium.bytes,'; M "D49 (14) R9: the power-on load moved after its insert" 14
fresh; inject "${RX}" apply_event '(void)load_file("x", s->medium2.bytes, 1u, 0, 0);'; M "D50 (14) R9: a further load_file( call into s->medium2.bytes" 14
fresh; edit "${RX}" '{ int r = am_machine_disk_insert(&s->m, spare) == AM_OK ? 0 : -1; if (r == 0) s->inserted = spare;
          if (log)' '{ int r = am_machine_disk_insert(&s->m, spare) == AM_OK ? 0 : -1;
          if (log)'; M "D51 (14) R9: s->inserted = spare removed from the RX_NEW_MACHINE branch only" 14
fresh; inject "${MAIN}" ks_drain '(void)g_machine.drive.medium->generation;'; M "D52 (15) R11: main.c reads the live medium's generation" 15
fresh; append "${GUEST}" 'static void r0525_f(void) { (void)r0525_p->generation; }'; M "D53 (15) R11: guest.c gains a second read of generation" 15
fresh; edit "${GUEST}" '? m->drive.medium->generation : 0u), 0);' '? 0u : 0u), 0);'; M "D54 (15) R5: the read at the status line replaced by 0u: E-STATUS-GEN stale" 15
fresh; inject "${DIOC}" am_disk_io_persist '(void)io->medium->generation;'; M "D55 (15) R11: persist reads the medium's generation" 15
fresh; : > "${T}/${DIOC}"; M "D56 (11), (12) instrument: am_disk_io.c emptied (the stripper must fail, not pass)" 11 12
fresh; edit "${DIOH}" '} am_disk_io_t;' '} am_disk_io_r0525_t;'; M "D57 (10) instrument: the struct's typedef renamed" 10
fresh; : > "${T}/${MAIN}"; M "D58 (13), (15) instrument: main.c emptied" 13 15
fresh; : > "${T}/${RX}"; M "D59 (14) instrument: refexport.c emptied" 14
fresh; inject "${DIOC}" am_disk_io_publish '(void)io->card_img[0];'; M "D60 (12) R4d': publish names the new host member card_img" 12
fresh; inject "${MAIN}" ks_persist '(void)g_machine.timing.frame;'; M "D61 (13) R10 (j): ks_persist reads g_machine.timing.frame (the O3 regression)" 13
fresh; after_first_include "${MAIN}" 'static uint32_t g_ks_field_no;'; M "D62 (13) R10 (c): the driver's own field count reintroduced" 13

echo "--- QD1-QD8: mutants of the three amended assertions"
fresh; inject "${MAIN}" ks_drain '(void)am_disk_io_load(&g_disk_io, "x", 0u);'; kill_boot "QD1 boot-image load clause: a third call of am_disk_io_load(" 'am_storage_load'
fresh; inject "${MAIN}" ks_disk_swap '(void)am_storage_load(&g_ks_bd, &g_ks_env, name, 0, 0u);'; kill_boot "QD2 boot-image load clause: ks_disk_swap calls am_storage_load directly" 'am_storage_load'
fresh; inject "${MAIN}" ks_drain '(void)am_storage_load(&g_ks_bd, &g_ks_env, "x", 0, 0u);'; kill_boot "QD3 boot-image load clause: am_storage_load called from a second function" 'am_storage_load'
fresh; inject "${MAIN}" ks_drain '(void)am_storage_write_sectors(&g_ks_bd, 0, 0u, 1u);'; kill_boot "QD4 boot-image write clause: a second am_storage_write_sectors( call" 'am_storage_write_sectors'
fresh; edit "${MAIN}" 'return am_storage_write_sectors(&g_ks_bd, &v, first, count);' 'return 0;'; inject "${MAIN}" ks_drain '(void)am_storage_write_sectors(&g_ks_bd, 0, 0u, 1u);'; kill_boot "QD5 boot-image write clause: am_storage_write_sectors( moved out of ks_card_write" 'am_storage_write_sectors'
fresh; inject "${MAIN}" ks_on_status '(void)am_storage_writeback(&g_ks_bd, 0, 0, 0u);'; kill_boot "QD6 boot-image write clause: am_storage_writeback( reappears in ks_on_status" 'am_storage_writeback'
fresh; inject "${MAIN}" ks_drain '(void)am_disk_io_persist(&g_disk_io);'; kill_boot "QD7 boot-image write clause: a second am_disk_io_persist( call" 'am_disk_io_persist'
fresh; edit "${MAIN}" '#else
    st = am_disk_io_insert(&g_disk_io, m);
#endif' '#else
    st = AM_OK;
#endif'; Q "QD8 (10): am_disk_io_insert(&g_disk_io, m) removed from the #else branch of ks_storage_load" "${BHS}" 10

echo
echo "check_component_observation.sh: ${KILLED} of ${TOTAL} mutants killed; the three amended assertions: ${QKILLED} of ${QTOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 62 ] && [ "${QTOTAL}" -eq 8 ]; then
    echo "ALL KILLED (62 + 8 = 70), every control as required"
    exit 0
fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 62 + 8)"
exit 1
