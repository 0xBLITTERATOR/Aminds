#!/usr/bin/env bash
#
# check_vecmem_wraps.sh - R0457.
#
# The flat-memory harness (tests/vectors/vecmem.c) gives three instruments
# the whole 24-bit space as plain RAM by interposing, with GNU ld --wrap,
# on the memory accessors the CPU calls: the reference-vector runner
# (am68k_vectors), the frame instrument (am68k_frames) and the MCL68 suite
# (test_mcl68_suite, in `verify`). An accessor the CPU calls that is NOT
# wrapped silently reaches the Amiga 500 map instead - $0000 outside chip
# RAM - and every one of those instruments then measures the wrong thing
# while still printing a result. That happened at R0425, when
# am_memory_prefetch_read16 was added: MCL68 "passed" in `verify` for
# fourteen releases without executing the suite. This check ties the wrap
# list to the CPU's own calls, so a new accessor cannot be added again
# without its wrap.
#
# For every am_memory_* function src/machine/am_cpu.c calls, except the
# ones listed in EXEMPT with their reason, it requires:
#   1. a __wrap_<fn> definition in tests/vectors/vecmem.c, and
#   2. -Wl,--wrap=<fn> in the link options of each of the three targets.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CPU="${VECMEM_CPU_SRC:-${ROOT}/src/machine/am_cpu.c}"
VEC="${VECMEM_SRC:-${ROOT}/tests/vectors/vecmem.c}"
CMK="${VECMEM_CMAKE:-${ROOT}/CMakeLists.txt}"
TARGETS="am68k_vectors am68k_frames test_mcl68_suite"
# Not memory VALUE accesses the flat array could serve:
#  am_memory_set_overlay  - the overlay latch (OVL), a map switch, not a read
#  am_memory_iack_cycle   - the interrupt-acknowledge cycle (ADR-0024 A1);
#                           it returns no memory value, and none of the three
#                           instruments raises an interrupt
EXEMPT="am_memory_set_overlay am_memory_iack_cycle"
FAIL=0

echo "=== Checking the flat-memory harness wraps every CPU memory accessor (R0457) ==="
FNS=$(sed -e 's://.*$::' "${CPU}" | perl -0777 -pe 's{/\*.*?\*/}{}gs' \
      | grep -o 'am_memory_[a-z0-9_]*(' | tr -d '(' | sort -u)
if [ -z "${FNS}" ]; then
    echo "  [FAIL] no am_memory_* call found in ${CPU}"
    exit 1
fi
for fn in ${FNS}; do
    case " ${EXEMPT} " in *" ${fn} "*) echo "  [PASS] ${fn} exempt (not a memory value access; see this script)"; continue;; esac
    if grep -q "__wrap_${fn}(" "${VEC}"; then
        echo "  [PASS] vecmem.c defines __wrap_${fn}"
    else
        echo "  [FAIL] vecmem.c has no __wrap_${fn} - the CPU calls ${fn}, so the three flat-memory instruments would read the Amiga map"
        FAIL=1
    fi
    for t in ${TARGETS}; do
        BLOCK=$(awk -v t="${t}" '$0 ~ "target_link_options\\(" t " PRIVATE" {p=1} p {print} p && /\)/ {exit}' "${CMK}")
        if printf '%s\n' "${BLOCK}" | grep -q -- "--wrap=${fn}\b"; then
            echo "  [PASS] ${t} links with --wrap=${fn}"
        else
            echo "  [FAIL] ${t} does not link with --wrap=${fn}"
            FAIL=1
        fi
    done
done
if [ "${FAIL}" -eq 0 ]; then
    echo "=== RESULT: ALL CHECKS PASSED ==="
else
    echo "=== RESULT: FAILURES ==="
fi
exit "${FAIL}"
