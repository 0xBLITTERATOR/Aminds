#!/usr/bin/env bash
#
# T-OPEN-EQ (R0527; ADR-0067 A1.D3, L2; specs/paula_output.md Sec 5) - ADR-0067 D3 (b)'s equivalence, falsifiable: when a sample is
# computed does not change it. The instrumented exporter hashes every delivered sample with its stamps (serial, frame, vpos, hpos, left,
# right) and prints the running hash every 2^20 samples; it is run on the HOST schedule and on the LINE-BOUNDARY schedule (open share
# <= 3.6 %: the test-only deferred schedule, am_bus_den_defer, which at each line boundary processes "every closed record, then the
# open prefix", am_machine.c:1281-1285), on the three titles at full length. A Gate 4 instrument (long; not in verify).
#
#   1. the host totals and stamped-stream hashes are pinned (Gate 0's X2 figures);
#   2. every checkpoint common to both runs is identical (expected 13, 12 and 6 checkpoints = 94.7-96.2 % of each stream);
#   3. the line-boundary run's hash at the host's EXACT total (AMINDS_R27_EXACT) equals the host's whole-stream hash (R-X2-TAIL);
#   4. the line-boundary run's open share is <= 3.6 % (samples_from_open * 1000 <= samples * 36);
#   5. the depth theorem's margin as measured (X1, host run): min_free_slots == 8, max_pending_after_process <= 4,
#      max_pa_n_at_close <= 4, max_reset_only_between_barriers <= 1;
#   CONTROL: the same build with Paula's arithmetic removed (X4's blind patch) gives a DIFFERENT stamped-stream hash on State of the
#   Art and Capricorn One (the stream hash has power over a changed value); Workbench 1.3's golden audio is silent and carries none.
#
# usage: bash t_open_eq.sh        (log: logs/r0527_t_open_eq.log by redirection)   Exit 0 iff every assertion holds.
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
echo "=== T-OPEN-EQ: host schedule against the line-boundary schedule, stamped sample stream, three titles at full length ==="
r27_variant host "$S_X1" "$S_X2"
r27_variant lineb "$S_X1" "$S_X2" "$S_X2X"
r27_variant blind12 "$S_X1" "$S_X2" "$S_X4B"
for t in ${R27_TITLES}; do echo "r27_run host $t"; done | r27_parallel
declare -A EXP_TOTAL=( [state_of_the_art]="14164800 8dddc395f153d836" [capricorn_one]="13282107 013f8bdf1bcc85f1" [workbench_13]="6639750 9652ae6cee1208f4" )
declare -A EXP_CK=( [state_of_the_art]=13 [capricorn_one]=12 [workbench_13]=6 )
{
  for t in ${R27_TITLES}; do
      tot="$(r27_x2 host "$t")"; samples="${tot%% *}"
      echo "r27_run lineb $t $(r27_fields "$t") AMINDS_R27_DEFER=1 AMINDS_R27_EXACT=${samples}"
  done
  for t in state_of_the_art capricorn_one; do echo "r27_run blind12 $t"; done
} | r27_parallel
for t in ${R27_TITLES}; do
    echo "--- ${t}"
    [ "$(r27_rc host "$t")" = 0 ] && r27_pass "the host run ended rc 0" || r27_fail "the host run's rc is $(r27_rc host "$t")"
    [ "$(r27_rc lineb "$t")" = 0 ] && r27_pass "the line-boundary run ended rc 0 (it exits at the host's exact total)" || r27_fail "the line-boundary run's rc is $(r27_rc lineb "$t")"
    tot="$(r27_x2 host "$t")"
    [ "${tot}" = "${EXP_TOTAL[$t]}" ] && r27_pass "host total and stamped-stream hash: ${tot} (the pinned figures of Gate 0's X2)" || r27_fail "host total and hash ${tot}, pinned ${EXP_TOTAL[$t]}"
    # 2. the checkpoints
    ck_host="$(grep -h '^R0527-X2-CK ' "$(r27_err host "$t")")"; ck_line="$(grep -h '^R0527-X2-CK ' "$(r27_err lineb "$t" "")")"
    n_h="$(printf '%s\n' "${ck_host}" | grep -c .)"; n_l="$(printf '%s\n' "${ck_line}" | grep -c .)"
    common=$(( n_h < n_l ? n_h : n_l ))
    if [ "${common}" -eq "${EXP_CK[$t]}" ] && [ "$(printf '%s\n' "${ck_host}" | head -n "${common}")" = "$(printf '%s\n' "${ck_line}" | head -n "${common}")" ]; then
        r27_pass "all ${common} common 2^20-sample checkpoints identical (expected ${EXP_CK[$t]}; $((common * 1048576)) of ${tot%% *} samples)"
    else r27_fail "checkpoints: host ${n_h}, line-boundary ${n_l}, common ${common} (expected ${EXP_CK[$t]}), or a differing hash"; fi
    # 3. the exact total
    ex="$(grep -h '^R0527-X2-EXACT ' "$(r27_err lineb "$t")" | sed -E 's/.*samples=([0-9]+) stamped_stream_hash=([0-9a-f]+).*/\1 \2/')"
    [ -n "${ex}" ] && [ "${ex}" = "${tot}" ] && r27_pass "*** the line-boundary run's hash at the host's exact total equals the host's whole-stream hash: ${ex} (the whole host stream, not a prefix)" || r27_fail "exact-total hash [${ex}] against the host's [${tot}]"
    # 4. the open share
    x1l="$(r27_x1 lineb "$t")"; so="$(r27_kv "${x1l}" samples_from_open)"; sm="${tot%% *}"
    if [ -n "${so}" ] && [ $((so * 1000)) -le $((sm * 36)) ]; then r27_pass "the line-boundary run's open share is <= 3.6 %: samples_from_open ${so} of ${sm} ($(python3 -c "print('%.2f' % (100.0*${so}/${sm}))") %; Gate 0: 55,398 / 442,927 / 508,392)"; else r27_fail "open share: samples_from_open [${so}] of ${sm}"; fi
    # 5. the depth theorem's margin, from the host run
    x1h="$(r27_x1 host "$t")"
    mf="$(r27_kv "${x1h}" min_free_slots)"; mp="$(r27_kv "${x1h}" max_pending_after_process)"; mc="$(r27_kv "${x1h}" max_pa_n_at_close)"; mr="$(r27_kv "${x1h}" max_reset_only_between_barriers)"
    if [ "${mf}" = 8 ] && [ "${mp:-99}" -le 4 ] && [ "${mc:-99}" -le 4 ] && [ "${mr:-99}" -le 1 ]; then r27_pass "the depth theorem's margin as measured: min_free_slots ${mf}, max_pending_after_process ${mp}, max_pa_n_at_close ${mc}, max_reset_only_between_barriers ${mr}"; else r27_fail "X1 margin: ${x1h}"; fi
done
echo "--- control: Paula's arithmetic removed gives a different stamped stream"
for t in state_of_the_art capricorn_one; do
    [ "$(r27_rc blind12 "$t")" = 0 ] || r27_fail "${t}: the blind run's rc is $(r27_rc blind12 "$t")"
    b="$(r27_x2 blind12 "$t")"; h="$(r27_x2 host "$t")"
    [ -n "${b}" ] && [ "${b}" != "${h}" ] && r27_pass "${t}: the blind build's stamped-stream hash differs (${b} against ${h}): the hash has power over a changed value" || r27_fail "${t}: the blind build's hash [${b}] does not differ from the host's [${h}]"
done
echo "  [INFO] workbench_13: golden audio is silent, so the stamped-stream hash carries no value control on this title (T-BLIND records it)"
echo
if [ "${R27_FAIL}" -eq 0 ]; then echo "T-OPEN-EQ: every assertion holds"; else echo "T-OPEN-EQ: FAILED"; fi
exit "${R27_FAIL}"
