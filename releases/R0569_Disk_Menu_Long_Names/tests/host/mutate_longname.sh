#!/usr/bin/env bash
#
# mutate_longname.sh - R0569 (ADR-0086 Amendment A2; specs/long_names.txt 6): THE MUTANTS of the long-name change, on a scratch copy of the
# three units (am_disk_select.{h,c}, am_disk_menu.{c,h}) and of R0569's own tests/host. R0564's method (mutate_dm_observation.sh): the
# unmutated copy must pass first; every mutant must make the NAMED test fail (a build error counts, and says so); an edit whose anchor is
# not found exactly once is an ERROR of the runner, not a pass. The repository is never modified.
#
# The two tests that need only the units (T-LN-CAT, T-LN-LOOK) are built directly with cc. T-LN-SWAP and T-LN-FAT need the machine library, the
# extracted driver and FatFs; they run in ctest (r0569_swap, r0569_fat) and the Gate 3 record shows a mutant of each by hand.
#
# Usage: bash mutate_longname.sh <repo-root>     exit 0 iff the controls pass and every mutant is killed
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0569_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
R9="releases/R0569_Disk_Menu_Long_Names/tests/host"
R4="${ROOT}/releases/R0564_Disk_Menu/tests/host"
H="src/hal/rpi4/am_disk_select.h"; C="src/hal/rpi4/am_disk_select.c"; MC="src/hal/rpi4/am_disk_menu.c"
BAD=0; KILLED=0; TOTAL=0
CFLAGS="-std=c17 -O2 -Wall -Wextra -ffunction-sections -fdata-sections"

die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
fresh() {
    rm -rf "${T}"; mkdir -p "${T}/src/hal/rpi4" "${T}/${R9}"
    cp "${ROOT}/src/hal/rpi4/am_disk_select.h" "${ROOT}/src/hal/rpi4/am_disk_select.c" "${ROOT}/src/hal/rpi4/am_disk_menu.c" "${ROOT}/src/hal/rpi4/am_disk_menu.h" "${T}/src/hal/rpi4/"
    cp "${ROOT}/src/hal/rpi4/am_disk_outcome.h" "${T}/src/hal/rpi4/"
    cp -r "${ROOT}/${R9}/." "${T}/${R9}/"
}
edit() {   # edit <file> <old> <new>: a literal replacement, exactly once
    OLD="$2" NEW="$3" perl -0777 -i -pe 'BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; } $c = () = /\Q$o\E/g; die "anchor found $c time(s): $o\n" if $c != 1; s/\Q$o\E/$n/;' "${T}/$1" \
        || die "an anchor did not match in $1"
}
build_cat() { cc ${CFLAGS} ${CATX:-} -I"${T}/src/hal/rpi4" -I"${ROOT}/include" -I"${ROOT}/third_party/fatfs" -I"${R4}" "${T}/${R9}/test_dm_longname_cat.c" "${T}/src/hal/rpi4/am_disk_select.c" -o "${WORK}/cat" > "${WORK}/cat.build" 2>&1; }
build_look() { cc ${CFLAGS} -DR0569_TESTS_DIR="\"${T}/${R9}\"" -I"${T}/src/hal/rpi4" -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -I"${R4}" "${T}/${R9}/test_dm_longname_look.c" "${T}/${R9}/ref_dm_wrap.c" "${T}/src/hal/rpi4/am_disk_menu.c" "${T}/src/hal/rpi4/am_disk_select.c" "${ROOT}/src/hal/rpi4/am_sha256.c" -Wl,--gc-sections -o "${WORK}/look" > "${WORK}/look.build" 2>&1; }
# run_one <cat|look>: 0 = the test PASSES, 1 = it FAILS (a build error counts, as a failure of that test)
run_one() {
    local k="$1" why
    if ! build_${k}; then LAST_WHY="build error: $(grep -m1 -E 'error' "${WORK}/${k}.build" | cut -c1-110)"; return 1; fi
    if ( "${WORK}/${k}" > "${WORK}/${k}.out" 2>&1 ) 2>/dev/null; then return 0; fi
    LAST_WHY="$(grep -m1 -E '\[FAIL\]' "${WORK}/${k}.out" | cut -c1-110)"; [ -n "${LAST_WHY}" ] || LAST_WHY="exit non-zero (crash or abort)"
    return 1
}
M() {      # M <label> <cat|look>: the named test must FAIL
    TOTAL=$((TOTAL + 1))
    if run_one "$2"; then BAD=1; echo "  SURVIVED $1: ${2} passes"
    else KILLED=$((KILLED + 1)); echo "  killed   $1 [${2}] ${LAST_WHY}"; fi
}

echo "=== R0569: the long-name mutants (specs/long_names.txt 6) ==="
fresh
run_one cat  && echo "  as required  the unmutated copy passes T-LN-CAT"  || { echo "  UNEXPECTED  the unmutated copy fails T-LN-CAT: ${LAST_WHY}"; exit 1; }
run_one look && echo "  as required  the unmutated copy passes T-LN-LOOK" || { echo "  UNEXPECTED  the unmutated copy fails T-LN-LOOK: ${LAST_WHY}"; exit 1; }

echo "--- the catalogue unit (the constant, the refusal, the sort, the lookup)"
fresh; edit "$H" '#define AM_DISK_SELECT_NAME    256u' '#define AM_DISK_SELECT_NAME    255u'; M "M1  AM_DISK_SELECT_NAME 256 -> 255" cat
CATX=-DR0569_SKIP_TIE M "M1  AM_DISK_SELECT_NAME 256 -> 255, the runtime assertions alone (tie compiled out)" cat
fresh; edit "$H" '#define AM_DISK_SELECT_NAME    256u' '#define AM_DISK_SELECT_NAME    128u'; M "M2  AM_DISK_SELECT_NAME 256 -> 128" cat
CATX=-DR0569_SKIP_TIE M "M2  AM_DISK_SELECT_NAME 256 -> 128, the runtime assertions alone (tie compiled out)" cat
fresh; edit "$H" '#define AM_DISK_SELECT_NAME    256u' '#define AM_DISK_SELECT_NAME    512u'; M "M3  AM_DISK_SELECT_NAME 256 -> 512 (the tie to FF_LFN_BUF + 1)" cat
CATX=-DR0569_SKIP_TIE M "M3  AM_DISK_SELECT_NAME 256 -> 512, the runtime assertions alone (tie compiled out)" cat
fresh; edit "$C" 'for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        s->name[s->count][i] = name[i];' 'for (i = 0u; i < 64u; i++) {
        s->name[s->count][i] = name[i];'; M "M4  add: the 64-byte copy limit back (a name stored cut)" cat
fresh; edit "$C" '        if (i >= (AM_DISK_SELECT_NAME - 1u)) {
            return 0;
        }' '        if (i >= (AM_DISK_SELECT_NAME - 1u)) {
            break;
        }'; M "M5  add: stops at the bound instead of refusing (a 256-character name accepted)" cat
fresh; edit "$C" '        if (i >= (AM_DISK_SELECT_NAME - 1u)) {
            return AM_DS_REFUSE_LONG;' '        if (i >= AM_DISK_SELECT_NAME) {
            return AM_DS_REFUSE_LONG;'; M "M6  refusal(): the LONG bound one too high" cat
fresh; edit "$C" 'char key[AM_DISK_SELECT_NAME];' 'char key[64];'; M "M7  sort: the key buffer fixed at 64 bytes" cat
fresh; edit "$C" 'for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        int x = fold((unsigned char)a[i]), y = fold((unsigned char)b[i]);' 'for (i = 0u; i < 64u; i++) {
        int x = fold((unsigned char)a[i]), y = fold((unsigned char)b[i]);'; M "M8  order(): the case-insensitive compare stops at 64 characters" cat
fresh; edit "$C" 'static int same(const char *a, const char *b)
{
    unsigned i;

    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {' 'static int same(const char *a, const char *b)
{
    unsigned i;

    for (i = 0u; i < 64u; i++) {'; M "M9  set_current: compares only 64 characters" cat

echo "--- the menu unit (the list row)"
LIST='dm_put3(out, "  ", dm_entry(n, idx), "");'
fresh; edit "$MC" "$LIST" '(void)dm_put(out, AM_DM_NAME_COL, dm_entry(n, idx), AM_DM_COLS - AM_DM_NAME_COL);'; M "M10 the list row back to dm_put (no cut, no mark)" look
fresh; edit "$MC" "$LIST" 'dm_put3(out, "  ", dm_entry(n, idx), " ");'; M "M11 the mark one cell early (a trailing cell reserved)" look
fresh; edit "$MC" "$LIST" '(void)dm_put(out, AM_DM_NAME_COL, dm_entry(n, idx), AM_DM_COLS - AM_DM_NAME_COL - 1u);'; M "M12 a cut with no mark (77 bytes, cell 79 blank)" look
fresh; edit "$MC" 'if (lp + ln + lq <= AM_DM_COLS) {' 'if (lp + ln + lq < AM_DM_COLS) {'; M "M13 the cut starts at 78 (a name of exactly 78 cut)" look
fresh; edit "$MC" 'out[at++] = (char)AM_DM_CELL_CUT;' "out[at++] = ' ';"; M "M14 the cut mark is a blank, not AM_DM_CELL_CUT" look
fresh; edit "$MC" "$LIST" 'dm_put3(out, " ", dm_entry(n, idx), "");'; M "M15 the cursor margin one cell instead of two" look
fresh; edit "$MC" 'dm_put3(out, "DF0: ", dm_drive_name(v, n), "");' 'dm_put3(out, "DF0: ", dm_drive_name(v, n), " ");'; M "M16 the drive row changed too (a trailing cell)" look
fresh; printf '\n/* one byte more */\n' >> "${T}/${R9}/ref/am_disk_menu_r0564.c"; M "M17 the pinned reference copy changed by one line (its hash)" look

echo "=== ${KILLED} of ${TOTAL} mutants killed ==="
[ "${BAD}" -eq 0 ] && [ "${KILLED}" -eq "${TOTAL}" ]
