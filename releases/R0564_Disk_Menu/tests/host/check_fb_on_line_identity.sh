#!/usr/bin/env bash
#
# check_fb_on_line_identity.sh - R0564 T-ID (ADR-0086 Acceptance 10; spec 10.2): fb_on_line's two existing store loops unchanged between
# the base image (the shipped recipe at a2b1e900, which counts only if its kernel8.img is byte-identical to kernel8-r0559-shipped.img) and
# R0564's ON image, by tid_compare.py's rules (registers NOT renamed). A difference returns the release to Gate 1.
#
# Usage:
#   bash check_fb_on_line_identity.sh BASE_ELF BASE_IMG ON_ELF        compare (BASE_IMG's sha256 must be the shipped file's)
#   bash check_fb_on_line_identity.sh --selftest BASE_ELF              the comparison passes on itself and fails on one register changed
#
# The two ELFs are built by the shipped recipe (releases/R0562_Core0_HAL/tests/target/build_shipped_r0559.sh <commit> <out-dir>, its
# F configuration); this script does not build, so it never needs the ROM.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SHIPPED_SHA="a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907"   # /home/francesco/aminds-target-images/SHA256SUMS:1
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
OBJDUMP="${TCBIN}/aarch64-none-elf-objdump"
[ -x "${OBJDUMP}" ] || { echo "[FAIL] ${OBJDUMP} not found"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/tid.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
if [ "${1:-}" = "--selftest" ]; then
    "${OBJDUMP}" -d --no-show-raw-insn "${2:?usage}" > "${X}/base.lst" || exit 2
    python3 -I "${HERE}/tid_compare.py" --selftest "${X}/base.lst"
    exit $?
fi
BASE_ELF="${1:?usage}"; BASE_IMG="${2:?usage}"; ON_ELF="${3:?usage}"
got="$(sha256sum "${BASE_IMG}" | cut -d' ' -f1)"
if [ "${got}" != "${SHIPPED_SHA}" ]; then
    echo "[FAIL] the base kernel8.img is not the shipped file (sha256 ${got}, want ${SHIPPED_SHA}): T-ID is not run; record it, the release returns to Gate 1"
    exit 1
fi
echo "[PASS] the base kernel8.img is byte-identical to kernel8-r0559-shipped.img (sha256 ${SHIPPED_SHA})"
"${OBJDUMP}" -d --no-show-raw-insn "${BASE_ELF}" > "${X}/base.lst" || exit 2
"${OBJDUMP}" -d --no-show-raw-insn "${ON_ELF}" > "${X}/on.lst" || exit 2
python3 -I "${HERE}/tid_compare.py" "${X}/base.lst" "${X}/on.lst"
