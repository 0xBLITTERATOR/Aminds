#!/usr/bin/env bash
#
# check_no_dynamic_allocation.sh
#
# Static architectural check for R0002 - Machine Skeleton, enforcing the
# "no dynamic allocation in machine-modeling code" rule from
# releases/R0001_Project_Foundation/specs/coding_standard.md. Extended
# in R0123 to also cover src/hal/ - a freestanding bare-metal target
# has no heap at all, so this rule applies there even more strictly
# than in the host-side emulation core.
#
# This exists because the project owner (per Roadmap Sec 3) cannot be
# expected to catch a stray malloc() by reading C code - so the rule is
# checked by a script instead of relying on manual review alone.

set -u
FAIL=0

echo "=== Checking src/machine and src/hal for dynamic allocation ==="

if grep -rnE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/ 2>/dev/null; then
    echo "  [FAIL] dynamic allocation found in src/machine/ or src/hal/ (see matches above)"
    FAIL=1
else
    echo "  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/"
fi

exit $FAIL
