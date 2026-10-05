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
out="$(mktemp)"; trap 'rm -f "$out"' EXIT
"$BIN" > "$out"
if cmp -s "$out" "$HERE/ref/reentry_head.txt"; then
    echo "  [PASS] T-REENTRY: the five scenarios (a reset from on_frame, from on_line, the continuation every 7 and 64 clocks, a control) print exactly HEAD's pinned output (rows, barrier hashes, field counts, reset statuses)"
    exit 0
fi
echo "  [FAIL] T-REENTRY: the output differs from HEAD's pinned output:"; diff "$out" "$HERE/ref/reentry_head.txt" || true
exit 1
