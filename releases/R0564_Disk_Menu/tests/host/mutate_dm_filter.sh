#!/usr/bin/env bash
#
# mutate_dm_filter.sh - R0564 T-FILTER's mutants (ADR-0086 Acceptance 5; spec 10.2): each is an edit of a SCRATCH copy of
# src/hal/rpi4/am_disk_menu.c (or one harness macro, M4) and must make test_dm_filter FAIL. The unmutated copy must pass first; an edit
# whose anchor is not found exactly once is an ERROR of the runner, never a pass. The repository is never modified.
#
#   M1 forward the owned BREAK              M5 a detach not clearing the wire word
#   M2 release Caps Lock at open            M6 a detach clearing it only while open (C-6)
#   M3 open without releasing               M7 a MAKE while closed not clearing `owned`
#   M4 RESET pushed before the close        M8 Caps Lock marked owned (N-6)
#
# Usage: bash mutate_dm_filter.sh <repo-root>      exit 0 iff the control passes and every mutant is killed
set -u
ROOT="$(cd "${1:-.}" && pwd)"
H="${ROOT}/releases/R0564_Disk_Menu/tests/host"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0564_mutf.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT
CC="${CC:-cc}"
KILLED=0; TOTAL=0; BAD=0

build() {   # build <menu.c> [extra cflags]
    ${CC} -std=gnu11 -O2 -w -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -I"${H}" ${2:-} "${H}/test_dm_filter.c" "$1" "${ROOT}/src/hal/am_input_port.c" -o "${WORK}/t" 2> "${WORK}/cc.err"
}
fresh() { cp "${ROOT}/src/hal/rpi4/am_disk_menu.c" "${WORK}/m.c"; }
edit() {    # edit <old> <new>: a literal replacement that must match exactly once
    OLD="$1" NEW="$2" perl -0777 -i -pe 'BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; } $c = () = /\Q$o\E/g; die "anchor found $c time(s): $o\n" if $c != 1; s/\Q$o\E/$n/;' "${WORK}/m.c" \
        || { echo "ERROR (runner, not a pass): an anchor did not match"; exit 2; }
}
mutant() {  # mutant <name> [extra cflags]
    TOTAL=$((TOTAL + 1))
    if ! build "${WORK}/m.c" "${2:-}"; then echo "  ERROR  $1: does not compile"; head -3 "${WORK}/cc.err"; BAD=1; return; fi
    if "${WORK}/t" > "${WORK}/out" 2>&1; then echo "  SURVIVED  $1"; BAD=1
    else KILLED=$((KILLED + 1)); echo "  killed  $1  ($(grep -m1 '\[FAIL\]' "${WORK}/out" | cut -c1-120))"; fi
}

echo "=== R0564 T-FILTER mutants (scratch copies of am_disk_menu.c) ==="
fresh
if build "${WORK}/m.c" && "${WORK}/t" > "${WORK}/out" 2>&1; then echo "  as required  the unmutated copy passes"
else echo "  UNEXPECTED  the unmutated copy does not pass"; tail -5 "${WORK}/out"; exit 1; fi

fresh; edit '        if (dm_bit_get(m->owned, code)) {' '        if (0 && dm_bit_get(m->owned, code)) {'; mutant "M1 forward the owned BREAK"
fresh; edit 'n = am_input_port_release_held(port, AM_DM_KEY_CAPS, attempted);' 'n = am_input_port_release_held(port, 0xFFu, attempted);'; mutant "M2 release Caps Lock at open"
fresh; edit 'n = am_input_port_release_held(port, AM_DM_KEY_CAPS, attempted);' 'n = 0u; memset(attempted, 0, sizeof attempted);'; mutant "M3 open without releasing"
fresh; mutant "M4 RESET pushed before the close (the harness's sink_reset, as kbd_input.c's order reversed)" "-DDM_HARNESS_MUT_RESET_FIRST"
fresh; edit '        if ((ev.arg & AM_PKT_DEV_ATTACHED) == 0u) {' '        if (0) {'; mutant "M5 a detach not clearing the wire word"
fresh; edit '        if ((ev.arg & AM_PKT_DEV_ATTACHED) == 0u) {' '        if ((ev.arg & AM_PKT_DEV_ATTACHED) == 0u && m->state != AM_DM_CLOSED) {'; mutant "M6 a detach clearing the wire word only while open"
fresh; edit '            dm_bit_clr(m->owned, code);   /* a fresh press is the guest'"'"'s again */' '            /* M7: owned left set */'; mutant "M7 a MAKE while closed not clearing owned"
fresh; edit '    if (code == AM_DM_KEY_CAPS) {' '    if (code == AM_DM_KEY_CAPS) {
        if (ev.kind == AM_KBD_EV_MAKE) dm_bit_set(m->owned, code);   /* M8 */'; mutant "M8 Caps Lock marked owned"

echo
echo "T-FILTER mutants: ${KILLED} of ${TOTAL} killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 8 ] && [ "${KILLED}" -eq 8 ]; then echo "ALL KILLED (8)"; exit 0; fi
echo "FAILED"; exit 1
