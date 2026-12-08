#!/usr/bin/env bash
#
# oracle_r0561.sh - R0561 T5, THE PROOFS ON THE MACHINE (ADR-0022 Amendment A1 D8 T5, D9; RATIFIED by Francesco 2026-11-15; R0545 Q6: the
# Oracle at epsilon = 0, the whole-machine hash at every line and the per-cycle bus trace are all mandatory). It REUSES R0559's script
# unchanged (releases/R0559_Lazy_Audio/tests/host/oracle_r0559.sh: the candidate against the UNCHANGED machine byte for byte - manifest,
# rows, raw audio, the barrier stream with groups; oracle barriers; the F lines against golden/; oracle frames and oracle audio against
# the Frozen Reference; the cores schedule at each delay seed, prefix rule, ww = mw = 0), which is generic in both builds; only its labels
# say R0559. Here the unchanged machine is R0559's code (b329a372) and the candidate R0561 on top of it (D7.5 (ix): the tree R0561 lands on).
# Usage: bash oracle_r0561.sh <unchanged-build> <unchanged-src> <candidate-build> <work-dir> "<seeds>" [titles...]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
echo "=== R0561 T5 through R0559's oracle script (its labels read R0559; the candidate is R0561 on R0559's code) ==="
bash "$HERE/../../../R0559_Lazy_Audio/tests/host/oracle_r0559.sh" "$@"
rc=$?
[ "$rc" = 0 ] && echo "R0561 T5: PASS" || echo "R0561 T5: FAIL"
exit $rc
