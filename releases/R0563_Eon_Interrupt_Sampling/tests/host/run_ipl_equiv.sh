#!/usr/bin/env bash
# R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"; spec_delta 3.2) - T-EQUIV:
# runs `test_ipl_write_latency equiv` in both builds. The Reference build checks I1, N-3 and the mask equivalence after every step of
# every trace program (A2's own invariants, on which A3.4's induction rests); the new build checks the mask equivalence after every step,
# its machine equality against a second machine in lockstep (the wiring pointer skipped, D-A3.6), and the corner of A3.4.
#   usage: run_ipl_equiv.sh <test_ipl_write_latency> <test_ipl_write_latency_ref>
set -u
NEW="${1:?usage: run_ipl_equiv.sh <new binary> <ref binary>}"
REF="${2:?usage: run_ipl_equiv.sh <new binary> <ref binary>}"
fail=0
echo "--- the Reference build"; "$REF" equiv || fail=1
echo "--- the new machine"; "$NEW" equiv || fail=1
if [ $fail = 0 ]; then echo "R0563 IPL EQUIV: PASS"; else echo "R0563 IPL EQUIV: FAIL"; fi
exit $fail
