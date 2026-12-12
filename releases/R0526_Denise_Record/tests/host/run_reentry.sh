#!/bin/bash
# R0526 T-REENTRY / T-CONT (e): run the new tree's reentry binary and compare its output with HEAD's
# pinned output (ref/reentry_head.txt, generated once by make_reentry_ref.sh from git archive b0e17550).
# The pin's sha256 is checked first, so an edited reference cannot make the test pass.
#   run_reentry.sh <reentry-binary>
set -eu
BIN="$1"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PINNED_SHA256="b8d007393d5fa7c41765dbbf13f0c2801c1812064bc46dfc9153fc1c6735e882"
got="$(sha256sum "$HERE/ref/reentry_head.txt" | cut -d' ' -f1)"
[ "$got" = "$PINNED_SHA256" ] || { echo "FAIL: ref/reentry_head.txt ($got) is not the pinned file ($PINNED_SHA256)"; exit 1; }
# [R0555 / ADR-0085 D2.5 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the barrier hash publishes the mask the CLXDAT reads merged
# (none in these scenarios), so a v2.2 machine's barrier hashes differ from HEAD's. Amended where it lives: everything but the bars= tokens
# is still compared with HEAD's frozen pin, and the bars= tokens with R0555's pin (ref/reentry_r0555.txt, generated once at R0555 Gate 3
# from the v2.2 tree; its sha256 is checked too). Was: the whole output against HEAD's pin.]
R0555_SHA256="8ff803855bb04904664b88088b9df08d07a7e74244ea06380846b9e7246251f8"
got="$(sha256sum "$HERE/ref/reentry_r0555.txt" | cut -d' ' -f1)"
[ "$got" = "$R0555_SHA256" ] || { echo "FAIL: ref/reentry_r0555.txt ($got) is not the pinned file ($R0555_SHA256)"; exit 1; }
# [R0563 / ADR-0023 Amendment A2 (RATIFIED by Francesco 2026-11-18, "ratifico, tutte a (Recommended)"): the barrier hash gains the 68000's sample
# point and the register-write window (nine fields written on every instruction, G2 C-5), so every bars= token moves again; rows=, n=, nb=,
# frames=, the statuses and fired= do not. Amended where it lives: the bars= tokens are compared with R0563's pin (ref/reentry_r0563.txt,
# generated once at R0563 Gate 3 from the corrected tree, after the Oracle at epsilon = 0 passed; its sha256 is checked too); everything else
# is still compared with HEAD's frozen pin, and R0555's pin is kept and still checked. Was: the whole output against R0555's pin.]
# [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21): group 3 drops ipl_clock and ipl_poll_cck (D-A3.6), so the bars=
# tokens of A, B and Z move once more; rows=, n=, nb=, frames=, the statuses and fired= do not (checked against HEAD's pin). The pin file is
# amended where it lives, after the Oracle at epsilon = 0 passed on five titles. Was: ddfc9266... (A2's).]
R0563_SHA256="efe5963c628711adb8a28495d992b5a3ad644fb767fa289b87d664d7b72f50a2"
got="$(sha256sum "$HERE/ref/reentry_r0563.txt" | cut -d' ' -f1)"
[ "$got" = "$R0563_SHA256" ] || { echo "FAIL: ref/reentry_r0563.txt ($got) is not the pinned file ($R0563_SHA256)"; exit 1; }
# [R0565 / ADR-0011 A1, ADR-0087 D1 and ADR-0022 A2 (RATIFIED by Francesco 2026-11-22, docs/gate0/risposte.md): the barrier hash gains the
# 68000's cur_opcode and trace_pending (group 2) and the CIAs' sdr_out_left and sdr_out_pending (group 4), so the bars= tokens of A, B and Z
# move; rows=, n=, nb=, frames=, the statuses and fired= do not (checked against HEAD's pin). Amended where it lives: the bars= tokens are
# compared with R0565's pin (ref/reentry_r0565.txt, generated once at R0565 Gate 3 from the corrected tree, after the Oracle at epsilon = 0
# passed on five titles; its sha256 is checked too); R0563's pin is kept and still checked. Was: the bars= tokens against R0563's pin.]
R0565_SHA256="9c76bf880ad8ed7d28eff12b545e057005a187c3751d8c578c4f7fb5d6db266b"
got="$(sha256sum "$HERE/ref/reentry_r0565.txt" | cut -d' ' -f1)"
[ "$got" = "$R0565_SHA256" ] || { echo "FAIL: ref/reentry_r0565.txt ($got) is not the pinned file ($R0565_SHA256)"; exit 1; }
# [R0586 / ADR-0035 Amendment A1 (RATIFIED by Francesco 2026-12-12, "a: ratifico (Recommended)"; CC-51): the barrier hash gains the 68000's held
# words pq_pc, pq_w[2] and pq_valid (group 2; spec section 8, change 3), so the bars= tokens of A and B and Z move; rows=, n=, nb=, frames=, the
# statuses and fired= do not (checked against HEAD's pin). Amended where it lives: the bars= tokens are compared with R0586's pin
# (ref/reentry_r0586.txt, generated once at R0586 Gate 3 from the corrected tree, after the serial Oracle at epsilon = 0 passed on five titles;
# its sha256 is checked too); R0565's pin is kept and still checked. Was: the bars= tokens against R0565's pin.]
R0586_SHA256="141f7e710d4f08e430b4a129f43676d4af1a97f6151db48d21a3ce002437a696"
got="$(sha256sum "$HERE/ref/reentry_r0586.txt" | cut -d' ' -f1)"
[ "$got" = "$R0586_SHA256" ] || { echo "FAIL: ref/reentry_r0586.txt ($got) is not the pinned file ($R0586_SHA256)"; exit 1; }
out="$(mktemp)"; trap 'rm -f "$out"' EXIT
"$BIN" > "$out"
if cmp -s <(sed 's/ bars=[0-9a-f]*//' "$out") <(sed 's/ bars=[0-9a-f]*//' "$HERE/ref/reentry_head.txt") && cmp -s "$out" "$HERE/ref/reentry_r0586.txt"; then
    echo "  [PASS] T-REENTRY: the five scenarios (a reset from on_frame, from on_line, the continuation every 7 and 64 clocks, a control) print exactly HEAD's pinned output (rows, field counts, reset statuses) and R0586's pinned barrier hashes"
    exit 0
fi
echo "  [FAIL] T-REENTRY: the output differs from the pinned outputs:"; diff "$out" "$HERE/ref/reentry_r0586.txt" || true; diff <(sed 's/ bars=[0-9a-f]*//' "$out") <(sed 's/ bars=[0-9a-f]*//' "$HERE/ref/reentry_head.txt") || true
exit 1
