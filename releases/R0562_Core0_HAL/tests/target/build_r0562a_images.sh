#!/usr/bin/env bash
#
# build_r0562a_images.sh - R0562 proposal A, Gate 3 (ADR-0066 Amendment A2, RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"): THE BOARD BUILD CHECK. No board sitting image is built here (integration builds the
# stacked images later) and NOTHING is placed in /home/francesco/aminds-target-images/. Form: build_r0562_images.sh (read, then trimmed). From two CLEAN CLONES outside every work tree, with the board toolchain and
# CMAKE_TOOLCHAIN_FILE an absolute path, it builds
#   D0  the SHIPPED Kickstart image of <base> (ROM and spooky_town_fixed.adf, AMINDS_IMAGE_NAME=r0562a-shipped): the unchanged machine
#   D1  the same recipe at <commit>: the shipped Kickstart image with A
#   K   the DEFAULT image of <commit> (no ROM, no diskette: the build the repository's own default configure makes)
# and checks: each builds (the sizeof/offsetof _Static_asserts of src/hal/rpi4/main.c and mmu.h, and am_denise.h's R0541 D7.1 assert, are part of the compile: unchanged and holding), the shipped configuration line
# ('R0546 flip: ON, cut: ON, cal: OFF') and no probe token in D0/D1, tools/check_rpi4_boot_image.sh on each, and that D1 DIFFERS from D0 (A edits the machine's close; the image's bytes change, as expected).
# The manifest (arm, dir, name, disk, bytes, sha256 of kernel8.img and of the ELF, the commit) is written to <out-dir>/r0562a_images.txt.
# Environment: R0562_J (parallel jobs, default 2), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN, TMPDIR (use a directory under /home/francesco/aminds-build/, outside every work tree).
# Usage: bash build_r0562a_images.sh <base-commit-or-ref> <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BASE="${1:?usage: build_r0562a_images.sh <base> <commit> <out-dir>}"; C="${2:?usage: build_r0562a_images.sh <base> <commit> <out-dir>}"
mkdir -p "${3:?usage: build_r0562a_images.sh <base> <commit> <out-dir>}"; OUT="$(cd "$3" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
DISK="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CB="$(git -C "${REPO}" rev-parse --verify "${BASE}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BASE} is not a commit of ${REPO}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0562a_build.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
clone() { git clone --quiet --no-hardlinks --no-checkout "${REPO}" "$2" && git -C "$2" checkout --quiet --detach "$1" || { echo "[FAIL] cannot clone ${REPO} at $1"; exit 2; }
          [ -z "$(git -C "$2" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone $2 is not clean"; exit 2; }; }
clone "${CB}" "${X}/base"; clone "${CC}" "${X}/head"
echo "=== R0562 A build_r0562a_images.sh: base ${CB:0:12}, head ${CC:0:12} (clean clones outside every work tree); build directories in ${OUT} ==="
build() {   # build <tree> <dir> <name> [options...]
    local t="$1" dn="$2" dd="${OUT}/$2" n="$3"; shift 3
    rm -rf "${dd}"
    nice -n 19 cmake -B "${dd}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure ${dn}"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0562_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build ${dn}: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
    echo "  [PASS] built ${dn} (kernel8.img $(stat -c %s "${dd}/kernel8.img") bytes)"
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
bootcheck() {   # bootcheck <dir> <tree>
    local dd="$1" t="$2"
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${t}/tools/check_rpi4_boot_image.sh" "${OUT}/${dd}/aminds_rpi4_boot.elf" "${OUT}/${dd}/kernel8.img" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
SHIPPED="R0546 flip: ON, cut: ON, cal: OFF"
SHIP_OPTS=("-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${DISK}")
build "${X}/base" build-r0562a-d0-shipped r0562a-shipped "${SHIP_OPTS[@]}" && row D0 build-r0562a-d0-shipped r0562a-shipped "${DISK}"
build "${X}/head" build-r0562a-d1-shipped r0562a-shipped "${SHIP_OPTS[@]}" && row D1 build-r0562a-d1-shipped r0562a-shipped "${DISK}"
build "${X}/head" build-r0562a-k-default r0562a-default && row K build-r0562a-k-default r0562a-default "-"
for dd in build-r0562a-d0-shipped build-r0562a-d1-shipped; do
    [ -f "${OUT}/${dd}.cfg.log" ] && { grep -qF "${SHIPPED}" "${OUT}/${dd}.cfg.log" && ! grep -q "core0-probe" "${OUT}/${dd}/kernel8.img" 2>/dev/null \
        && echo "  [PASS] ${dd}: the shipped configuration ('${SHIPPED}'), no core0-probe token in the image" || { echo "  [FAIL] ${dd}: not the shipped configuration, or a probe token present"; FAIL=1; }; }
done
[ -f "${OUT}/build-r0562a-d1-shipped/kernel8.img" ] && bootcheck build-r0562a-d1-shipped "${X}/head"
[ -f "${OUT}/build-r0562a-d0-shipped/kernel8.img" ] && bootcheck build-r0562a-d0-shipped "${X}/base"
[ -f "${OUT}/build-r0562a-k-default/kernel8.img" ] && bootcheck build-r0562a-k-default "${X}/head"
if [ -f "${OUT}/build-r0562a-d0-shipped/kernel8.img" ] && [ -f "${OUT}/build-r0562a-d1-shipped/kernel8.img" ]; then
    if cmp -s "${OUT}/build-r0562a-d0-shipped/kernel8.img" "${OUT}/build-r0562a-d1-shipped/kernel8.img"; then echo "  [FAIL] D1 is byte-identical to D0: A changed nothing in the image (unexpected)"; FAIL=1
    else echo "  [PASS] D1 DIFFERS from D0 (expected: A edits the close the image runs); sizes $(stat -c %s "${OUT}/build-r0562a-d0-shipped/kernel8.img") and $(stat -c %s "${OUT}/build-r0562a-d1-shipped/kernel8.img")"; fi
fi
printf '# R0562 A board build check (build_r0562a_images.sh): base %s, head %s; arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CB}" "${CC}" "${ROWS}" > "${OUT}/r0562a_images.txt"
cat "${OUT}/r0562a_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0562 A IMAGES: ALL CHECKS PASS" || echo "R0562 A IMAGES: FAIL"
exit "${FAIL}"
