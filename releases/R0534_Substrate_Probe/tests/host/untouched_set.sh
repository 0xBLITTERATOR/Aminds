#!/usr/bin/env bash
# R0534 (specs/substrate_probe.md 6.5 (b)) - NO MACHINE-VISIBLE CHANGE, SHOWN: the set of files this release changes, intersected with the
# files the host libraries and tests compile, is empty.  "Changed" = `git diff --name-only <base>` plus untracked files; "compiled by the host
# libraries and tests" = src/machine/, src/hal/*.c outside rpi4/, include/aminds/, and tests/ other than the one new check.
# Usage: bash untouched_set.sh [base-commit]   (default cc2dae65, the tree the specification names)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
BASE="${1:-cc2dae65}"
cd "${ROOT}" || exit 2
CH="$( { git diff --name-only "${BASE}" -- ; git ls-files --others --exclude-standard; } | sort -u)"
HIT="$(printf '%s\n' "${CH}" | grep -E '^(src/machine/|src/hal/[^/]+\.c$|include/aminds/|tests/|reference/)' | grep -v '^tests/check_substrate_probe\.sh$' || true)"
echo "=== R0534 6.5(b): files changed since ${BASE}: $(printf '%s\n' "${CH}" | grep -c .) ==="
if [ -z "${HIT}" ]; then
    echo "  [PASS] the intersection with src/machine, src/hal/*.c (outside rpi4), include/aminds, reference and tests/ (other than the new check) is empty"
    exit 0
fi
echo "  [FAIL] changed files the host libraries or tests compile:"; printf '%s\n' "${HIT}" | sed 's/^/    /'
exit 1
