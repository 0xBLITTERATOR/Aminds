#!/usr/bin/env bash
#
# check_bus_discipline.sh
#
# Static architectural checks for R0352 - Machine Timing: The Timed Bus
# Path. They discharge the structural confirmations ADR-0013 left owed
# and ADR-0015 Decision 13 scheduled as Gate obligations.
#
# Both facts below are trivially true today. That is exactly why they
# are checked by a script: a fact that is easy to keep true is also easy
# to break silently, and neither of these has any other guard. This
# exists in the same spirit, and beside, check_no_dynamic_allocation.sh
# - the project owner (Roadmap Sec 3) cannot be expected to catch a
# regression by reading C code.

set -u
FAIL=0

echo "=== Checking bus-path structural discipline (ADR-0015 Decision 13) ==="

# (1) ADR-0015 Decision 13(i) - the timed-path guarantee's second half.
#
# Every CPU memory access must be a TIMED one. The untimed storage
# sextet exists for DMA participants, test seeding and observation; if
# am_cpu.c ever called it, that access would consume no bus slot and no
# machine time, and the instruction containing it would silently cost
# less than its documented n with nothing to say so.
if grep -n 'am_memory_storage_' src/machine/am_cpu.c; then
    echo "  [FAIL] am_cpu.c calls the UNTIMED storage path (see matches above) - every CPU"
    echo "         access must go through the timed accessors (ADR-0015 Decision 13(i))"
    FAIL=1
else
    echo "  [PASS] am_cpu.c contains zero calls to am_memory_storage_* - every CPU memory"
    echo "         access is a timed bus cycle"
fi

# (2) ADR-0013 Decision 5's structural confirmation, traced in code.
#
# No participant reachable from the per-CCK catch-up loop may have any
# path to am_cpu_t. That is what lets `pc` remain the architectural PC
# at every machine-observable boundary without any new CPU state: under
# the atomic-handler execution model no participant can observe the CPU
# between two accesses of the same instruction, and this check is why
# that stays true as participants become real.
# R0406 extends this to EVERY participant translation unit. Until now the
# chipset was one file, so one grep covered it; ADR-0022 gives the chipset
# real device state in a second TU (am_cia.c), which the file-scoped grep
# would have let escape silently. The list is explicit rather than a
# wildcard: a new participant file must be ADDED here deliberately, which
# is the moment to think about whether it may reach the CPU.
for participant_tu in src/machine/am_chipset.c src/machine/am_cia.c; do
    if grep -n 'am_cpu' "$participant_tu"; then
        echo "  [FAIL] $participant_tu references the CPU (see matches above) - a clocked"
        echo "         participant must have no path to am_cpu_t (ADR-0013 Decision 5)"
        FAIL=1
    else
        echo "  [PASS] $participant_tu contains zero references to am_cpu - the catch-up"
        echo "         loop's participants cannot reach CPU state"
    fi
done

exit $FAIL
