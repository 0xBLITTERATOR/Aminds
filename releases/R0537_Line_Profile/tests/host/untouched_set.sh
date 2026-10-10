#!/usr/bin/env bash
# R0537 (specs/line_profile.md 5.4, 5.5) - NO MACHINE-VISIBLE CHANGE, SHOWN: the set of files this release changes, intersected with the files
# the host libraries and tests compile, is exactly the DECLARED exceptions and nothing else. R0536's form (releases/R0536_Barrier_Instrument/
# tests/host/untouched_set.sh) with the exceptions this release declares in ADR-0076 (E-LPROF and the amended assertions):
#   include/aminds/am_line_profile.h (new)      src/machine/am_bus.c (seven added lines)      [the model: tests/check_line_profile.sh LP5, LP6 pin them]
#   tests/check_line_profile.sh (new)           tests/check_smp_barrier.sh (B1, B7, B11, B12)  tests/check_component_observation.sh (R16 (a))
# "Changed" = `git diff --name-only <base>` plus untracked files; "compiled by the host libraries and tests" = src/machine/, src/hal/*.c outside
# rpi4/, include/aminds/, reference/, and tests/.
# Usage: bash untouched_set.sh [base-commit]   (default: base_commit.txt, the commit Gate 3 started from)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE="${1:-$(cat "${HERE}/base_commit.txt")}"
cd "${ROOT}" || exit 2
CH="$( { git diff --name-only "${BASE}" -- ; git ls-files --others --exclude-standard; } | sort -u)"
HIT="$(printf '%s\n' "${CH}" | grep -E '^(src/machine/|src/hal/[^/]+\.c$|include/aminds/|tests/|reference/)' || true)"
DECL="include/aminds/am_line_profile.h
src/machine/am_bus.c
tests/check_component_observation.sh
tests/check_line_profile.sh
tests/check_smp_barrier.sh"
echo "=== R0537 5.5: files changed since ${BASE:0:8}: $(printf '%s\n' "${CH}" | grep -c .) ==="
EXTRA="$(printf '%s\n' "${HIT}" | grep -v -x -F -f <(printf '%s\n' "${DECL}") | grep . || true)"
MISSING="$(printf '%s\n' "${DECL}" | grep -v -x -F -f <(printf '%s\n' "${HIT}") | grep . || true)"
RC=0
if [ -z "${EXTRA}" ]; then
    echo "  [PASS] the intersection with src/machine, src/hal/*.c (outside rpi4), include/aminds, reference and tests/ holds no file but the five declared ones"
else
    echo "  [FAIL] changed files the host libraries or tests compile, not declared:"; printf '%s\n' "${EXTRA}" | sed 's/^/    /'; RC=1
fi
if [ -z "${MISSING}" ]; then
    echo "  [PASS] and all five declared files are the changed ones (the model: am_line_profile.h, am_bus.c; the checks: LP, B1/B7/B11/B12, R16 (a))"
else
    echo "  [FAIL] a declared file is not changed (stale declaration):"; printf '%s\n' "${MISSING}" | sed 's/^/    /'; RC=1
fi
exit "${RC}"
