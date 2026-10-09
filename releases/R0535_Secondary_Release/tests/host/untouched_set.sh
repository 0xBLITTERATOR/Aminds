#!/usr/bin/env bash
# R0535 (specs/secondary_release.md 5.5 (b)) - NO MACHINE-VISIBLE CHANGE, SHOWN: the set of files this release changes, intersected with the
# files the host libraries and tests compile, is empty.  "Changed" = `git diff --name-only <base>` plus untracked files; "compiled by the host
# libraries and tests" = src/machine/, src/hal/*.c outside rpi4/, include/aminds/, reference/, and tests/ other than the new structural check
# and the guard whose allow-list, header and PASS message ADR-0074 A-Q1 changes (tests/check_pmu_confinement.sh).
# Usage: bash untouched_set.sh [base-commit]   (default: tests/host/base_commit.txt, the commit Gate 3 started from)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE="${1:-$(cat "${HERE}/base_commit.txt")}"
cd "${ROOT}" || exit 2
CH="$( { git diff --name-only "${BASE}" -- ; git ls-files --others --exclude-standard; } | sort -u)"
HIT="$(printf '%s\n' "${CH}" | grep -E '^(src/machine/|src/hal/[^/]+\.c$|include/aminds/|tests/|reference/)' \
        | grep -v -e '^tests/check_smp_release\.sh$' -e '^tests/check_pmu_confinement\.sh$' || true)"
echo "=== R0535 5.5(b): files changed since ${BASE:0:8}: $(printf '%s\n' "${CH}" | grep -c .) ==="
if [ -z "${HIT}" ]; then
    echo "  [PASS] the intersection with src/machine, src/hal/*.c (outside rpi4), include/aminds, reference and tests/ (other than the new check and the guard) is empty"
    exit 0
fi
echo "  [FAIL] changed files the host libraries or tests compile:"; printf '%s\n' "${HIT}" | sed 's/^/    /'
exit 1
