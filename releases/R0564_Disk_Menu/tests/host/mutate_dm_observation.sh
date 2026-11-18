#!/usr/bin/env bash
#
# mutate_dm_observation.sh - R0564 (ADR-0086 D3.4, D7.6, A1 Amends 23c; spec revision 3, 5.6, 10.3): the observation check's NEW row (18)
# (the menu unit), its NEW rule R16 (g) (iii) (the Kickstart sink's writers) and row (13)'s new clauses (p)-(r), PROVED BY MUTATION on a
# scratch tree, R0529's method (mutate_swap_observation.sh): every mutant must make tests/check_component_observation.sh FAIL with the
# targeted row's number among its failing lines; the unmutated copy must pass first; an edit whose anchor is not found is an ERROR of the
# runner. The repository is never modified.
#
# Usage: bash mutate_dm_observation.sh <repo-root>     exit 0 iff the controls pass and every mutant is killed
set -u
ROOT="$(cd "${1:-.}" && pwd)"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0564_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0; KILLED=0; TOTAL=0
DMC="src/hal/rpi4/am_disk_menu.c"; DMH="src/hal/rpi4/am_disk_menu.h"; FBC="src/hal/rpi4/am_fb_rpi4.c"; MAIN="src/hal/rpi4/main.c"
CO="tests/check_component_observation.sh"

fresh() {
    rm -rf "${T}"; mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"; cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"; cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${CO}" "${T}/tests/"
}
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
edit() {   # edit <file> <old> <new>: a literal replacement, exactly once
    OLD="$2" NEW="$3" perl -0777 -i -pe 'BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; } $c = () = /\Q$o\E/g; die "anchor found $c time(s): $o\n" if $c != 1; s/\Q$o\E/$n/;' "${T}/$1" \
        || die "an anchor did not match in $1"
}
inject() { # inject <file> <function> <statement>: the first statement of the function's body
    FN="$2" STMT="$3" perl -0777 -i -pe '
        BEGIN { $f = $ENV{FN}; $s = $ENV{STMT}; }
        $c = () = /^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{/mg;
        die "function $f found $c time(s), want 1\n" if $c != 1;
        s/(^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{)/$1\n    $s/m;' "${T}/$1" || die "function $2 not found in $1"
}
append() { printf '\n%s\n' "$2" >> "${T}/$1"; }
M() {      # M <label> <row number>
    local out rc ok
    TOTAL=$((TOTAL + 1))
    out="$(cd "${T}" && bash "${CO}" 2>&1)"; rc=$?
    ok=0; printf '%s\n' "${out}" | grep -qE "^[[:space:]]+\[FAIL\] \($2\)" && ok=1
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  killed   $1 [($2)]"; printf '%s\n' "${out}" | grep -E "^[[:space:]]+\[FAIL\] \($2\)" | cut -c1-200 | sed 's/^/             /'
    else BAD=1; echo "  SURVIVED $1: exit ${rc}, ($2) not among the failing lines"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-160 | sed 's/^/             /'; fi
}

echo "=== R0564: row (18), R16 (g) (iii) and row (13) (p)-(r) of the observation check, by mutation ==="
fresh
out="$(cd "${T}" && bash "${CO}" 2>&1)"
if [ $? -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]' && printf '%s\n' "${out}" | grep -q '\[PASS\] (18)'; then echo "  as required  the unmutated copy passes, row (18) included"
else echo "  UNEXPECTED  the unmutated copy fails"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-200; exit 1; fi
fresh; inject "${DMC}" am_disk_menu_counters '/* am_disk_select_take uart0_puts g_df0_drive m->taken = 0 */'
out="$(cd "${T}" && bash "${CO}" 2>&1)"; if [ $? -eq 0 ]; then echo "  as required  a comment naming forbidden identifiers passes (comment-blind)"; else BAD=1; echo "  UNEXPECTED  a comment failed the check"; fi

echo "--- row (18): the menu unit"
fresh; edit "${DMH}" 'uint16_t          seen;              /* [host] ' 'uint16_t          seen;              /* '; M "O1 R4a: a member without a tag (seen)" 18
fresh; edit "${DMH}" 'uint8_t           state;             /* [host] ' 'uint8_t           state;             /* [driver] '; M "O2 R4a: state tagged [driver]" 18
fresh; inject "${DMC}" am_disk_menu_counters '(void)am_disk_select_take(NULL, NULL);'; M "O3 R1: the unit names am_disk_select_take" 18
fresh; inject "${DMC}" am_disk_menu_counters 'uart0_puts("x");'; M "O4 R1: the unit names uart0_puts" 18
fresh; append "${DMC}" 'static int s_dm_state;'; M "O5 R3: a file-scope non-const object" 18
fresh; inject "${DMC}" dm_open 'm->taken = 0u;'; M "O6 R4b: a [host] function writes a [driver] member (taken)" 18
fresh; inject "${DMC}" am_disk_menu_drv_view 'm->cursor = 0u;'; M "O7 R4b: a [driver] function writes a [host] member (cursor)" 18
fresh; inject "${DMC}" am_disk_menu_drv_poll '(void)m->owned[0];'; M "O8 R4b: the driver's poll reads a [host] member it does not name (owned)" 18
fresh; inject "${DMC}" dm_fill 'am_disk_menu_t *m = NULL; (void)m->state;'; M "O9 R4b: a [pure] function reads a member" 18
fresh; append "${DMC}" 'void am_disk_menu_extra(void) {}'; M "O10 R4b: a function in no group" 18
fresh; edit "${DMC}" '#include "am_disk_menu.h"' '#include "am_disk_menu.h"
#include "am_disk_select.h"'; M "O11 R1: an include outside the list (am_disk_select.h)" 18
fresh; inject "${DMC}" am_disk_menu_host_step '(void)m->taken;'; M "O12 R4b: the host step reads a [driver] member other than the view and out (taken)" 18

echo "--- row (17) R16 (g) (iii): the Kickstart sink's writers"
fresh; edit "${FBC}" '        fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;' '        fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;
        fb->panel_sink->on_frame = NULL;'; M "G1 a write of panel_sink->on_frame" 17
fresh; inject "${FBC}" fb_on_line_panel 'if (fb != NULL && fb->panel_sink != NULL) fb->panel_sink->on_line = fb->panel_line_closed;'; M "G2 a second writer of ->on_line (in fb_on_line_panel)" 17
fresh; edit "${FBC}" '        fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;' '        fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb_on_line;'; M "G3 a third value written (fb_on_line by name)" 17
fresh; inject "${FBC}" am_fb_rpi4_panel_latch 'if (fb != NULL) fb->panel_sink = NULL;'; M "G4 panel_sink assigned outside the attach" 17

echo "--- row (13) (p)-(r): ks_menu_step's place, the drive word's writers, the boot's order"
fresh; edit "${MAIN}" '#ifdef AMINDS_DISK_MENU
    ks_menu_step(&g_machine);              /* R0564 (ADR-0086 D7.1): the menu'"'"'s request, after the gesture'"'"'s, its order unchanged */
#endif
' ''; M "P1 (p): ks_menu_step removed from ks_field" 13
fresh; inject "${MAIN}" ks_menu_step 'g_df0_drive = 0u;'; M "P2 (q): a sixth writer of g_df0_drive (in ks_menu_step)" 13
fresh; edit "${MAIN}" '    ks_catalogue_boot_drive(found);   /* R0564: after the insert'"'"'s success test only */
' ''; M "P3 (r): ks_catalogue_boot_drive removed from ks_storage_load" 13
fresh; edit "${MAIN}" '    am_disk_select_sort(sel);
' ''; M "P4 (r): the sort removed from ks_catalogue_boot" 13

echo
echo "check_component_observation.sh (R0564): ${KILLED} of ${TOTAL} mutants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 20 ] && [ "${KILLED}" -eq 20 ]; then echo "ALL KILLED (20), every control as required"; exit 0; fi
echo "FAILED"; exit 1
