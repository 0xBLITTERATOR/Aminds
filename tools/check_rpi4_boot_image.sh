#!/usr/bin/env bash
#
# check_rpi4_boot_image.sh
#
# Host-Side Automated Validation for R0123 (CPU Bare-Metal Bring-Up).
# There is no host-side test *executable* for this Release the way
# every other suite in this project has one: the build targets a
# freestanding AArch64 environment with no C library, so the usual
# CHECK()-based harness cannot run here at all, and QEMU's own Pi 4/
# BCM2711 machine support was not available/mature enough in this
# environment to serve as the "development aid" ADR-0002 allows. This
# script is the static safety net that fills the same role - see
# releases/R0123_CPU_Bare_Metal_Bring_Up/specs/validation_strategy.md.
#
# Usage: check_rpi4_boot_image.sh <path-to-elf> <path-to-kernel8.img>

set -u
FAIL=0

ELF="${1:?usage: check_rpi4_boot_image.sh <elf> <kernel8.img>}"
IMG="${2:?usage: check_rpi4_boot_image.sh <elf> <kernel8.img>}"
OBJDUMP="${RPI4_OBJDUMP:-aarch64-none-elf-objdump}"
READELF="${RPI4_READELF:-aarch64-none-elf-readelf}"

echo "=== Checking ${ELF} entry point ==="
ENTRY=$("${READELF}" -h "${ELF}" 2>/dev/null | awk '/Entry point address/ {print $NF}')
if [ "${ENTRY}" = "0x80000" ]; then
    echo "  [PASS] ELF entry point is 0x80000 (Pi 4 kernel8.img load address)"
else
    echo "  [FAIL] ELF entry point is '${ENTRY}', expected 0x80000"
    FAIL=1
fi

echo "=== Checking for floating-point/SIMD instructions ==="
if "${OBJDUMP}" -d "${ELF}" 2>/dev/null | \
    grep -qE '\b(fmov|fadd|fsub|fmul|fdiv|fcvt|ldr[[:space:]]+[qds][0-9]|str[[:space:]]+[qds][0-9]|dup[[:space:]]+v[0-9])'; then
    echo "  [FAIL] floating-point/SIMD instruction found in disassembly - CPACR_EL1 is never configured in this Release, so any such instruction would trap on real hardware"
    FAIL=1
else
    echo "  [PASS] no floating-point/SIMD instructions in disassembly"
fi

echo "=== Checking kernel8.img size ==="
SIZE=$(wc -c < "${IMG}" 2>/dev/null || echo 0)
if [ "${SIZE}" -gt 0 ] && [ "${SIZE}" -lt 1048576 ]; then
    echo "  [PASS] kernel8.img is ${SIZE} bytes (sane range for this Release's own minimal scope)"
else
    echo "  [FAIL] kernel8.img is ${SIZE} bytes - either empty or implausibly large (check that .bss is marked NOLOAD in link.ld)"
    FAIL=1
fi

exit ${FAIL}
