#!/usr/bin/env bash
#
# T-TAIL (R0527; ADR-0067 A1.D6; specs/paula_output.md Sec 5) - Paula never reads past pa_n (R0526's T-POISON for her list): pa[pa_n..15]
# overwritten with 0xA5 before every am_paula_process call gives, on the three titles, the same barrier chain, the same stamped stream and
# F lines equal to golden. CONTROL: the fifth patch, patch_x6_poison_head.pl, overwrites the LIVE head pa[cursor.entry..pa_n-1] of the
# record under her cursor before every call, and the run ends at once with "ERROR machine line failed at field 0" (Workbench 1.3,
# --fields 300). The line is in the exporter's --out text, not on stderr (tools/refexport/refexport.c:499, :501, :553); this test writes
# that text to logs/r0527_t_tail_control.log and FAILS if it is empty or lacks that line (the same head-poison control, observed the same
# way, would otherwise be a silent pass). As T-POISON, it sees a read of a dead slot, not a misplaced one. A Gate 4 instrument (not in verify).
#
# usage: bash t_tail.sh        (log: logs/r0527_t_tail.log by redirection)   Exit 0 iff every assertion holds.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
echo "=== T-TAIL: the unwritten tail of Paula's entry list poisoned, three titles at full length; the live head poisoned as the control ==="
r27_variant x4a "$S_X1" "$S_X2" "$S_X4A"
r27_variant x6t "$S_X1" "$S_X2" "$S_X4A" "$S_X6T"
r27_variant x6h "$S_X1" "$S_X2" "$S_X4A" "$S_X6H"
{ for t in ${R27_TITLES}; do echo "r27_run x4a $t"; echo "r27_run x6t $t"; done; echo "r27_run x6h workbench_13 300"; } | r27_parallel
chain() { grep -h '^R0527-X4 ' "$(r27_err "$1" "$2")" | tail -1 | sed -E 's/.*barrier_chain=([0-9a-f]+) n=([0-9]+).*/\1 \2/'; }
for t in ${R27_TITLES}; do
    echo "--- ${t}"
    [ "$(r27_rc x4a "$t")" = 0 ] && [ "$(r27_rc x6t "$t")" = 0 ] && r27_pass "both runs ended rc 0" || r27_fail "rc: baseline $(r27_rc x4a "$t"), poisoned $(r27_rc x6t "$t")"
    a="$(chain x4a "$t")"; b="$(chain x6t "$t")"
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && r27_pass "the barrier chain is identical, poisoned against baseline: ${b}" || r27_fail "barrier chain: baseline [${a}], poisoned [${b}]"
    a="$(r27_x2 x4a "$t")"; b="$(r27_x2 x6t "$t")"
    [ -n "${a}" ] && [ "${a}" = "${b}" ] && r27_pass "the stamped stream is identical: ${b}" || r27_fail "stamped stream: baseline [${a}], poisoned [${b}]"
    if o="$(r27_f_equal x6t "$t")"; then r27_pass "F lines equal to golden (${o})"; else r27_fail "F lines against golden: ${o}"; fi
done
echo "--- control: the live head poisoned (Workbench 1.3, --fields 300)"
CTL="${R27_REPO}/logs/r0527_t_tail_control.log"; mkdir -p "${R27_REPO}/logs"
cp "$(r27_out x6h workbench_13 300)" "${CTL}" 2>/dev/null || : > "${CTL}"
if [ -s "${CTL}" ] && grep -q 'ERROR machine line failed at field 0' "${CTL}"; then r27_pass "the control's --out text (logs/r0527_t_tail_control.log, $(wc -c < "${CTL}") bytes) carries 'ERROR machine line failed at field 0': the poison has power against a reader of an entry"; else r27_fail "the control's --out text is empty or lacks 'ERROR machine line failed at field 0'"; fi
echo
if [ "${R27_FAIL}" -eq 0 ]; then echo "T-TAIL: every assertion holds"; else echo "T-TAIL: FAILED"; fi
exit "${R27_FAIL}"
