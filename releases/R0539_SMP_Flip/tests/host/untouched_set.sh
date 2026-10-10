#!/usr/bin/env bash
# R0539 (specs/smp_flip.md 5.2; ADR-0078 D8, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - NO MACHINE-VISIBLE CHANGE, SHOWN: the set of files this
# release changes, intersected with the files the host libraries and tests compile, is exactly the DECLARED exceptions and nothing else.
# R0537's form (releases/R0537_Line_Profile/tests/host/untouched_set.sh). Declared (the amended and the new checks; ADR-0078 Amends rows 13-16):
#   tests/check_smp_release.sh (R8, R10, R18)   tests/check_smp_barrier.sh (B11, B12, B13)   tests/check_line_profile.sh (LP4, LP5)
#   tests/check_smp_flip.sh (new)
# "Changed" = `git diff --name-only <base>` plus untracked files; "compiled by the host libraries and tests" = src/machine/, src/hal/*.c outside rpi4/,
# include/aminds/, reference/, and tests/. Also required byte-for-byte equal to the base: mmu.c, mmu.h, link.ld, uart0.*, config.txt, smp_layout.h, main.c.
# Usage: bash untouched_set.sh [base-commit]   (default: base_commit.txt, the R0538 base)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE="${1:-$(cat "${HERE}/base_commit.txt")}"
cd "${ROOT}" || exit 2
CH="$( { git diff --name-only "${BASE}" -- ; git ls-files --others --exclude-standard; } | sort -u)"
HIT="$(printf '%s\n' "${CH}" | grep -E '^(src/machine/|src/hal/[^/]+\.c$|include/aminds/|tests/|reference/)' || true)"
DECL="tests/check_line_profile.sh
tests/check_smp_barrier.sh
tests/check_smp_flip.sh
tests/check_smp_release.sh"
echo "=== R0539 5.2: files changed since ${BASE:0:8}: $(printf '%s\n' "${CH}" | grep -c .) ==="
EXTRA="$(printf '%s\n' "${HIT}" | grep -v -x -F -f <(printf '%s\n' "${DECL}") | grep . || true)"
MISSING="$(printf '%s\n' "${DECL}" | grep -v -x -F -f <(printf '%s\n' "${HIT}") | grep . || true)"
RC=0
if [ -z "${EXTRA}" ]; then
    echo "  [PASS] the intersection with src/machine, src/hal/*.c (outside rpi4), include/aminds, reference and tests/ holds no file but the four declared ones"
else
    echo "  [FAIL] changed files the host libraries or tests compile, not declared:"; printf '%s\n' "${EXTRA}" | sed 's/^/    /'; RC=1
fi
if [ -z "${MISSING}" ]; then
    echo "  [PASS] and all four declared files are the changed ones (the amended checks R8/R10/R18, B11/B12/B13, LP4/LP5, and the new tests/check_smp_flip.sh)"
else
    echo "  [FAIL] a declared file is not changed (stale declaration):"; printf '%s\n' "${MISSING}" | sed 's/^/    /'; RC=1
fi
for f in mmu.c mmu.h link.ld uart0.c uart0.h config.txt smp_layout.h main.c; do
    if git diff --quiet "${BASE}" -- "src/hal/rpi4/${f}" 2>/dev/null; then :; else echo "  [FAIL] src/hal/rpi4/${f} differs from the base"; RC=1; fi
done
[ "${RC}" -eq 0 ] && echo "  [PASS] mmu.c, mmu.h, link.ld, uart0.c, uart0.h, config.txt, smp_layout.h and main.c equal the base byte for byte"
exit "${RC}"
