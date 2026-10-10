#!/usr/bin/env bash
# R0536 (specs/barrier_instrument.md 5.4, 5.5) - NO MACHINE-VISIBLE CHANGE, SHOWN: the set of files this release changes, intersected with the
# files the host libraries and tests compile, is empty. R0535's form. "Changed" = `git diff --name-only <base>` plus untracked files; "compiled
# by the host libraries and tests" = src/machine/, src/hal/*.c outside rpi4/, include/aminds/, reference/, and tests/ other than the new
# structural check (tests/check_smp_barrier.sh). Rule B12 is the structural half.
# Usage: bash untouched_set.sh [base-commit]   (default: base_commit.txt, the commit Gate 3 started from)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE="${1:-$(cat "${HERE}/base_commit.txt")}"
cd "${ROOT}" || exit 2
CH="$( { git diff --name-only "${BASE}" -- ; git ls-files --others --exclude-standard; } | sort -u)"
HIT="$(printf '%s\n' "${CH}" | grep -E '^(src/machine/|src/hal/[^/]+\.c$|include/aminds/|tests/|reference/)' \
        | grep -v -e '^tests/check_smp_barrier\.sh$' || true)"
echo "=== R0536 5.5: files changed since ${BASE:0:8}: $(printf '%s\n' "${CH}" | grep -c .) ==="
if [ -z "${HIT}" ]; then
    echo "  [PASS] the intersection with src/machine, src/hal/*.c (outside rpi4), include/aminds, reference and tests/ (other than the new check) is empty"
    exit 0
fi
echo "  [FAIL] changed files the host libraries or tests compile:"; printf '%s\n' "${HIT}" | sed 's/^/    /'
exit 1
