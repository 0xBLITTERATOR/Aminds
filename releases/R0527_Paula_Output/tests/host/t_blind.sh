#!/usr/bin/env bash
#
# T-BLIND (R0527; ADR-0067 A1.D2; specs/paula_output.md Sec 5) - no value Paula computes is read by the bus process. With pa_stage_output
# and pa_filter not run and every sample 0 (ring, cursor, counters, flag, entries and digest untouched), the chain of EVERY barrier hash
# (frame, vpos, line index and hash of each barrier folded by FNV-1a) equals the baseline's - a89174040b58e68a (n = 3,993,600),
# be5155802e6a2b05 (3,744,735), 4a1b0497da8984ee (1,872,000) - and every F line but its audio-hash column equals golden.
# CONTROL: the blind build's audio hash differs from golden in 11,115 of 12,800 (State of the Art) and 11,021 of 12,000 (Capricorn One)
# fields, so the build is not a no-op. Workbench 1.3's golden audio is silent: golden/workbench_13/manifest.txt has three distinct
# audio-hash values, each FNV-1a-64 over 1,106, 1,107 or 1,108 all-zero 4-byte samples (recomputed here by silent_control.py), and the
# all-zero build's audio hash differs from golden in 0 of 6,000 fields - the test RECORDS that title as carrying no control.
# A Gate 4 instrument (long; not in verify).
#
# usage: bash t_blind.sh        (log: logs/r0527_t_blind.log by redirection)   Exit 0 iff every assertion holds.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
echo "=== T-BLIND: Paula's arithmetic removed, three titles at full length ==="
r27_variant x4a "$S_X1" "$S_X2" "$S_X4A"
r27_variant x4b "$S_X1" "$S_X2" "$S_X4B"
{ for t in ${R27_TITLES}; do echo "r27_run x4a $t"; echo "r27_run x4b $t"; done; } | r27_parallel
declare -A CHAIN=( [state_of_the_art]="a89174040b58e68a 3993600" [capricorn_one]="be5155802e6a2b05 3744735" [workbench_13]="4a1b0497da8984ee 1872000" )
declare -A CTRL=( [state_of_the_art]=11115 [capricorn_one]=11021 )
chain() { grep -h '^R0527-X4 ' "$(r27_err "$1" "$2")" | tail -1 | sed -E 's/.*barrier_chain=([0-9a-f]+) n=([0-9]+).*/\1 \2/'; }
for t in ${R27_TITLES}; do
    echo "--- ${t}"
    [ "$(r27_rc x4a "$t")" = 0 ] && [ "$(r27_rc x4b "$t")" = 0 ] && r27_pass "both runs ended rc 0" || r27_fail "rc: baseline $(r27_rc x4a "$t"), blind $(r27_rc x4b "$t")"
    a="$(chain x4a "$t")"; b="$(chain x4b "$t")"
    if [ -n "${a}" ] && [ "${a}" = "${b}" ] && [ "${a}" = "${CHAIN[$t]}" ]; then r27_pass "*** the chain of every barrier hash is identical, blind against baseline: ${b} (the pinned value)"; else r27_fail "barrier chain: baseline [${a}], blind [${b}], pinned [${CHAIN[$t]}]"; fi
    if o="$(r27_f_equal x4b "$t" 4)"; then r27_pass "every F line but the audio-hash column equals golden (${o})"; else r27_fail "F lines (audio column excepted) against golden: ${o}"; fi
    if o="$(r27_f_equal x4a "$t")"; then r27_pass "the baseline's own F lines equal golden (${o})"; else r27_fail "baseline F lines against golden: ${o}"; fi
    if [ "${t}" = workbench_13 ]; then
        o="$(cd "${R27_REPO}" && python3 "${R27_HERE}/silent_control.py" "$(r27_out x4b "$t")" "golden/${t}/manifest.txt" 2>&1)"; rc=$?
        printf '%s\n' "${o}" | sed 's/^/        /'
        [ "${rc}" -eq 0 ] && r27_pass "workbench_13: golden audio is silent (three distinct hashes, each FNV-1a-64 over all-zero samples) and the all-zero build differs in 0 fields: the title carries NO control (recorded, not asserted)" || r27_fail "workbench_13: the silent-audio computation or the blind audio comparison failed"
    else
        d="$(python3 - "${R27_REPO}/golden/${t}/manifest.txt" "$(r27_out x4b "$t")" <<'PY'
import sys
g=[l.split() for l in open(sys.argv[1]) if l.startswith('F ')]; r=[l.split() for l in open(sys.argv[2]) if l.startswith('F ')]
print(sum(1 for a,b in zip(g,r) if a[3]!=b[3]))
PY
)"
        [ "${d}" = "${CTRL[$t]}" ] && r27_pass "control: the blind build's audio hash differs from golden in ${d} of $(r27_fields "$t") fields (the build is not a no-op)" || r27_fail "control: audio hash differs in [${d}] fields, expected ${CTRL[$t]}"
    fi
done
echo
if [ "${R27_FAIL}" -eq 0 ]; then echo "T-BLIND: every assertion holds"; else echo "T-BLIND: FAILED"; fi
exit "${R27_FAIL}"
