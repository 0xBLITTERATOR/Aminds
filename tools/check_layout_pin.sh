#!/usr/bin/env bash
# R0460 (ADR-0057 D3): candidate C4's link-time contract, ASSERTED.
#
# C4 pins the guest's hot path at the head of .text in a declared order.
# Under -flto the assembler names carry backend suffixes that can change
# when unrelated code is added — the very event C4 exists to neutralise —
# so a pattern that silently stopped matching would leave a policy that
# looks applied and is not (§16.3: a coupling must be checked, not hidden).
#
# This script asserts, on the linked ELF: every pinned function is present
# exactly once, and their addresses ascend in the declared order.
#
# Usage: check_layout_pin.sh <elf>   (RPI4_NM overrides the nm to use)
set -u
ELF="${1:?usage: check_layout_pin.sh <elf>}"
NM="${RPI4_NM:-aarch64-none-elf-nm}"
ORDER=(am_machine_step am_bus_instruction_boundary am_bus_cpu_cycle
       am_chipset_tick am_memory_read16 am_memory_storage_read16
       handle_subq_l_dn handle_bne)
FAIL=0
PREV=0
PREVNAME="(the head of .text)"
for f in "${ORDER[@]}"; do
    # The symbol, with or without an LTO suffix, in the text sections.
    LINE=$("${NM}" -t d "${ELF}" 2>/dev/null \
           | LC_ALL=C /bin/grep -aE " [Tt] ${f}(\..*)?$" || true)
    N=$(printf '%s\n' "${LINE}" | LC_ALL=C /bin/grep -ac . || true)
    if [ "${N}" -ne 1 ]; then
        echo "  [FAIL] ${f}: matched ${N} symbols, expected exactly 1 - the pin's pattern no longer matches"
        FAIL=1
        continue
    fi
    ADDR=$(printf '%s\n' "${LINE}" | awk '{print $1}')
    if [ "${ADDR}" -le "${PREV}" ]; then
        echo "  [FAIL] ${f} at ${ADDR} does not follow ${PREVNAME} at ${PREV} - the declared order is not the linked order"
        FAIL=1
    else
        echo "  [PASS] ${f} at ${ADDR}"
    fi
    PREV="${ADDR}"
    PREVNAME="${f}"
done
if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the pinned hot path is present, once each, in the declared order"
else
    echo "  [FAIL] candidate C4's link-time contract is BROKEN - this image must not be measured as C4"
fi
exit "${FAIL}"
