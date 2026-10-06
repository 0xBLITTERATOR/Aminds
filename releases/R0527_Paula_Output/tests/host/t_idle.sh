#!/usr/bin/env bash
#
# T-IDLE (R0527; ADR-0067 A1.D2, class D; specs/paula_output.md Sec 5) - the idle shortcut is not a decision input. The build with
# machine_paula_idle forced false (so am_bus_paula_sync runs at the end of EVERY step) gives, on the three titles at full length, the
# same stamped-stream hash and sample count as the baseline, F lines equal to golden/*/manifest.txt, and the same S / END / barriers
# lines. CONTROL: the calls of am_paula_process rise (13,390,896 -> 81,472,785, 16,291,147 -> 98,305,602, 8,487,267 -> 360,836,220:
# the instrument is on). A Gate 4 instrument (long; not in verify).
#
# usage: bash t_idle.sh        (log: logs/r0527_t_idle.log by redirection)   Exit 0 iff every assertion holds.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
echo "=== T-IDLE: machine_paula_idle forced false, three titles at full length ==="
r27_variant host "$S_X1" "$S_X2"
r27_variant never_idle "$S_X1" "$S_X2" "$S_X3"
{ for t in ${R27_TITLES}; do echo "r27_run host $t"; echo "r27_run never_idle $t"; done; } | r27_parallel
declare -A CALLS=( [state_of_the_art]="13390896 81472785" [capricorn_one]="16291147 98305602" [workbench_13]="8487267 360836220" )
sel() { grep -E '^(S |END|barriers)' "$1"; }
for t in ${R27_TITLES}; do
    echo "--- ${t}"
    [ "$(r27_rc host "$t")" = 0 ] && [ "$(r27_rc never_idle "$t")" = 0 ] && r27_pass "both runs ended rc 0" || r27_fail "rc: host $(r27_rc host "$t"), never-idle $(r27_rc never_idle "$t")"
    a="$(r27_x2 host "$t")"; b="$(r27_x2 never_idle "$t")"
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && r27_pass "*** the stamped stream is identical with the shortcut removed: ${b}" || r27_fail "stamped stream: baseline [${a}], never-idle [${b}]"
    if o="$(r27_f_equal never_idle "$t")"; then r27_pass "F lines equal to golden (${o})"; else r27_fail "F lines against golden: ${o}"; fi
    if [ "$(sel "$(r27_out host "$t")")" = "$(sel "$(r27_out never_idle "$t")")" ] && [ -n "$(sel "$(r27_out host "$t")")" ]; then r27_pass "the S, END and barriers lines are equal to the baseline's ($(sel "$(r27_out host "$t")" | wc -l) lines)"; else r27_fail "the S / END / barriers lines differ between the baseline and the never-idle run"; fi
    c0="$(r27_kv "$(r27_x1 host "$t")" calls)"; c1="$(r27_kv "$(r27_x1 never_idle "$t")" calls)"
    if [ "${c0} ${c1}" = "${CALLS[$t]}" ] && [ "${c1}" -gt $((c0 * 5)) ]; then r27_pass "control: the calls of am_paula_process rise ${c0} -> ${c1} (the instrument is on; Gate 0's figures)"; else r27_fail "control: calls ${c0} -> ${c1}, expected ${CALLS[$t]}"; fi
done
echo
if [ "${R27_FAIL}" -eq 0 ]; then echo "T-IDLE: every assertion holds"; else echo "T-IDLE: FAILED"; fi
exit "${R27_FAIL}"
