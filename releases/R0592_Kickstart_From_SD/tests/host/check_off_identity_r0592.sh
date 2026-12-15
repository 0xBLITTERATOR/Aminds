#!/usr/bin/env bash
#
# check_off_identity_r0592.sh - R0592 (ADR-0097 D6 / KS-5.3(d)): THE IMAGES WITHOUT THE ROM STAY BYTE FOR BYTE. The full-mode identity checks of the earlier releases
# (class I: a Kickstart image against a pre-R0592 one, which embedded the ROM) are retired; what stays true is that an image built WITHOUT -DAMINDS_KICKSTART_ROM
# (no ROM, no card read, no stop screen) is the base's image. This script builds each OFF configuration below at the branch point (dd7689d3, main before R0592, from a
# git archive) and at the tree, SOURCE_DATE_EPOCH fixed, and requires kernel8.img and the ELF cmp-identical.
# Rows: plain (every default), -DAMINDS_SMP=OFF, -DAMINDS_SMP_CORES=OFF, -DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON (R0535 refuses the probe with SMP).
# Usage: bash check_off_identity_r0592.sh [tree-root] [scratch-dir]   (scratch default: /home/francesco/aminds-build/r0592-g3/off-identity; the base commit: R0592_BASE)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
W="${2:-/home/francesco/aminds-build/r0592-g3/off-identity}"
BASE="${R0592_BASE:-dd7689d3}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}" SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
mkdir -p "${W}/base-src"
git -C "${ROOT}" archive "${BASE}" | tar -x -C "${W}/base-src" || { echo "[FAIL] cannot archive ${BASE}"; exit 2; }
FAIL=0
row() {   # row <label> <options...>
    local l="$1"; shift
    local a="${W}/b-${l}" t="${W}/t-${l}"
    python3 -I -B -c 'import shutil,sys; shutil.rmtree(sys.argv[1], ignore_errors=True); shutil.rmtree(sys.argv[2], ignore_errors=True)' "${a}" "${t}"
    cmake -B "${a}" -S "${W}/base-src/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${W}/base-src/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0592-off "$@" > "${a}.cfg.log" 2>&1 \
      && cmake --build "${a}" -j"${R0592_J:-3}" > "${a}.log" 2>&1 || { echo "  [FAIL] ${l}: the base build"; FAIL=1; return; }
    cmake -B "${t}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0592-off "$@" > "${t}.cfg.log" 2>&1 \
      && cmake --build "${t}" -j"${R0592_J:-3}" > "${t}.log" 2>&1 || { echo "  [FAIL] ${l}: the tree's build"; FAIL=1; return; }
    if cmp -s "${a}/kernel8.img" "${t}/kernel8.img" && cmp -s "${a}/aminds_rpi4_boot.elf" "${t}/aminds_rpi4_boot.elf"; then
        echo "  [PASS] ${l}: kernel8.img and the ELF identical to ${BASE} ($(stat -c %s "${t}/kernel8.img") bytes, sha256 $(sha256sum "${t}/kernel8.img" | cut -c1-16)...)"
    else echo "  [FAIL] ${l}: kernel8.img differs from ${BASE} ($(cmp -l "${a}/kernel8.img" "${t}/kernel8.img" 2>&1 | wc -l) differing bytes)"; FAIL=1; fi
}
row plain
row smp-off -DAMINDS_SMP=OFF
row cores-off -DAMINDS_SMP_CORES=OFF
row substrate -DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON
[ "${FAIL}" -eq 0 ] && echo "R0592 OFF IDENTITY: ALL CHECKS PASS" || echo "R0592 OFF IDENTITY: FAIL"
exit "${FAIL}"
