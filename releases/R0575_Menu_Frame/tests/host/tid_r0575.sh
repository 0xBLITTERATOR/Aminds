#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# tid_r0575.sh - R0575 T-ID (spec 12.1, ADR-0086 A1.7's identity form): fb_on_line is the same code at the base and in a tree under test, on F AND on H.
#   F: releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh --identity BASE_ELF BASE_IMG ON_ELF ON_SRC, BASE = releases/R0562_Core0_HAL/tests/target/build_shipped_r0559.sh a2b1e900
#      (the script refuses a base image that is not kernel8-r0559-shipped.img, sha256 a0c8f9dc...); ON_SRC = the tree's src/hal/rpi4/am_fb_rpi4.c (the source-text clause).
#   H: the base is the H image built at the BASE commit (the R0572 H recipe), the candidate the H image built from the tree; tid_identity.py run directly on objdump -d and nm -n of both ELFs
#      (R0572's docs/gate3/tid_identity_H_vs_H_off.txt did the same: the shipped-hash precondition does not apply to H).
# Step 0 canary (spec 12.1): run on a tree whose ONLY change is the constants of spec 1.1/1.2; the real code is run the same way.
# Usage: bash tid_r0575.sh <base-commit> <tree-dir> <out-dir>      (R0575_J = make jobs, default 3; the base F is cached in <out-dir>/base-f)
# [A DATED NOTE of R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01; spec usb_default_switch.md section 7 item 6): SUPERSEDED FOR THE DEFAULT BY R0577's T-ID
#  (releases/R0577_USB_Default_Switch/tests/host/build_identity_r0577.sh). From P6 the default configure builds the pair (the four USB options and the drives ON), not the UART image F this script builds "as the
#  default" and compares with its shipped sha; run as written on a post-P6 tree it reads a different image. It is frozen history, registered DISABLED and run by name, and archives its own pinned commits; it is
#  NOT edited and NOT run again on a post-P6 tree. The RP2040 image's bytes are R0577's T-RP's.]
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: tid_r0575.sh <base-commit> <tree-dir> <out-dir>}^{commit}")" || exit 2
TREE="$(cd "${2:?usage}" && pwd)"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH=1795003200
J="${R0575_J:-3}"; WB13="Wb13_1.adf"; FAIL=0
exec > >(tee "${OUT}/tid_record.txt") 2>&1
CHK="${REPO}/releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh"
TIDPY="${REPO}/releases/R0564_Disk_Menu/tests/host/tid_identity.py"
echo "=== tid_r0575.sh: base ${BC:0:12}, tree ${TREE}; $(aarch64-none-elf-gcc --version | head -1) ==="
if [ ! -f "${OUT}/base-f/build-shipped-wb13/aminds_rpi4_boot.elf" ]; then
    bash "${REPO}/releases/R0562_Core0_HAL/tests/target/build_shipped_r0559.sh" a2b1e900 "${OUT}/base-f" > "${OUT}/base-f.log" 2>&1 || { echo "[FAIL] the R0559 base build failed (${OUT}/base-f.log)"; exit 1; }
fi
BASE_DIR="$(dirname "$(find "${OUT}/base-f" -name aminds_rpi4_boot.elf | head -1)")"
echo "  base F: ${BASE_DIR}"
mk() {   # mk <src-root> <build-dir> <name> <extra cmake args...>
    local src="$1" bd="$2" nm="$3"; shift 3
    rm -rf "${bd}"
    cmake -B "${bd}" -S "${src}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${src}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=ON" "-DAMINDS_DISK_IMAGE=${WB13}" "$@" > "${bd}.cfg.log" 2>&1 \
      && nice -n 19 cmake --build "${bd}" -j"${J}" > "${bd}.build.log" 2>&1 || { echo "  [FAIL] build ${bd}"; FAIL=1; }
}
BT="${OUT}/base-tree"; rm -rf "${BT}"; mkdir -p "${BT}"; git -C "${REPO}" archive "${BC}" | tar -x -C "${BT}"
HFLAGS="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
[ -f "${OUT}/base-h/aminds_rpi4_boot.elf" ] || mk "${BT}" "${OUT}/base-h" r0575-h ${HFLAGS}
mk "${TREE}" "${OUT}/on-f" r0575-f
mk "${TREE}" "${OUT}/on-h" r0575-h ${HFLAGS}
[ "${FAIL}" -eq 0 ] || { echo "T-ID: FAIL (a build failed)"; exit 1; }
echo "=== F: check_fb_on_line_identity.sh --identity (base: the R0559 shipped image) ==="
bash "${CHK}" --identity "${BASE_DIR}/aminds_rpi4_boot.elf" "${BASE_DIR}/kernel8.img" "${OUT}/on-f/aminds_rpi4_boot.elf" "${TREE}/src/hal/rpi4/am_fb_rpi4.c"; rc=$?
[ ${rc} -eq 0 ] && echo "T-ID F: PASS" || { echo "T-ID F: FAIL (exit ${rc})"; FAIL=1; }
echo "=== H: tid_identity.py, base = H built at ${BC:0:12} ==="
D="${OUT}/tidh"; mkdir -p "${D}"
OD="${TCBIN}/aarch64-none-elf-objdump"; NM="${TCBIN}/aarch64-none-elf-nm"
"${OD}" -d "${OUT}/base-h/aminds_rpi4_boot.elf" > "${D}/base.lst"; "${NM}" -n "${OUT}/base-h/aminds_rpi4_boot.elf" > "${D}/base.nm"
"${OD}" -d "${OUT}/on-h/aminds_rpi4_boot.elf" > "${D}/on.lst"; "${NM}" -n "${OUT}/on-h/aminds_rpi4_boot.elf" > "${D}/on.nm"
python3 -I "${TIDPY}" "${D}/base.lst" "${D}/base.nm" "${D}/on.lst" "${D}/on.nm"; rc=$?
[ ${rc} -eq 0 ] && echo "T-ID H: PASS" || { echo "T-ID H: FAIL (exit ${rc})"; FAIL=1; }
[ "${FAIL}" -eq 0 ] && echo "T-ID: PASS on F and H" || echo "T-ID: FAIL"
exit ${FAIL}
