#!/usr/bin/env bash
#
# check_fb_on_line_identity.sh - R0564 T-ID (ADR-0086 Acceptance 10; spec 10.2): fb_on_line's two existing store loops unchanged between
# the base image (the shipped recipe at a2b1e900, which counts only if its kernel8.img is byte-identical to kernel8-r0559-shipped.img) and
# R0564's ON image, by tid_compare.py's rules (registers NOT renamed). A difference returns the release to Gate 1.
#
# Usage:
#   bash check_fb_on_line_identity.sh --identity BASE_ELF BASE_IMG ON_ELF [ON_SRC]
#        ADR-0086 A1.7 (revision 2): the identity form (tid_identity.py: one symbol, raw words but data-address pairs resolved to
#        symbol+offset, entry mod 64, no branch from another function to the entry); with ON_SRC (the ON tree's am_fb_rpi4.c), also
#        fb_on_line's source text against a2b1e900's
#   bash check_fb_on_line_identity.sh --selftest-identity BASE_ELF     the identity form passes on itself and fails each of its mutants
#   bash check_fb_on_line_identity.sh BASE_ELF BASE_IMG ON_ELF         the ratified form's loop comparison (tid_compare.py), kept as
#        the record of its failure at c04efd0b
#   bash check_fb_on_line_identity.sh --selftest BASE_ELF              that comparison's selftest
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
if [ "${1:-}" = "--selftest-identity" ]; then
    "${OBJDUMP}" -d "${2:?usage}" > "${X}/base.lst" || exit 2
    "${TCBIN}/aarch64-none-elf-nm" -n "${2}" > "${X}/base.nm" || exit 2
    python3 -I "${HERE}/tid_identity.py" --selftest "${X}/base.lst" "${X}/base.nm"
    exit $?
fi
if [ "${1:-}" = "--identity" ]; then
    BASE_ELF="${2:?usage}"; BASE_IMG="${3:?usage}"; ON_ELF="${4:?usage}"; ON_SRC="${5:-}"
    got="$(sha256sum "${BASE_IMG}" | cut -d' ' -f1)"
    if [ "${got}" != "${SHIPPED_SHA}" ]; then
        echo "[FAIL] the base kernel8.img is not the shipped file (sha256 ${got}, want ${SHIPPED_SHA}): T-ID is not run; the release returns to Gate 1"
        exit 1
    fi
    echo "[PASS] the base kernel8.img is byte-identical to kernel8-r0559-shipped.img (sha256 ${SHIPPED_SHA})"
    rc=0
    if [ -n "${ON_SRC}" ]; then
        REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
        if diff <(git -C "${REPO}" show a2b1e900:src/hal/rpi4/am_fb_rpi4.c | awk '/^static void fb_on_line\(/,/^}/') <(awk '/^static void fb_on_line\(/,/^}/' "${ON_SRC}") > /dev/null; then
            echo "[PASS] fb_on_line's source text equals a2b1e900's"
        else echo "[FAIL] fb_on_line's source text differs from a2b1e900's"; rc=1; fi
    fi
    "${OBJDUMP}" -d "${BASE_ELF}" > "${X}/base.lst" && "${TCBIN}/aarch64-none-elf-nm" -n "${BASE_ELF}" > "${X}/base.nm" || exit 2
    "${OBJDUMP}" -d "${ON_ELF}" > "${X}/on.lst" && "${TCBIN}/aarch64-none-elf-nm" -n "${ON_ELF}" > "${X}/on.nm" || exit 2
    python3 -I "${HERE}/tid_identity.py" "${X}/base.lst" "${X}/base.nm" "${X}/on.lst" "${X}/on.nm" || rc=1
    exit ${rc}
fi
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
