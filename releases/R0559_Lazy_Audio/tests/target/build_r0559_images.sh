#!/usr/bin/env bash
#
# build_r0559_images.sh - R0559 Gate 3/4 (ADR-0041 Amendment A1 D10, RATIFIED by Francesco 2026-11-15, "R0559 A1: ratifico; ordine audio; Q1 a;
# Q2 a; Oracolo no; Q3 b"): Q2 a is a sitting of two boots on Spooky Town - F (the shipped configuration, read by rule L) and S1 (R0558's K
# instrument, ADR-0085 A3 S1: core 0's own work per line in cycles); "Oracolo no": no H image and no board Oracle row.
# R0558's build_r0558_images.sh (copied, adapted): from a COMMIT, in a clean clone outside every work tree, the two images are configured and
# built for the board with aarch64-none-elf-gcc (the toolchain file's absolute path; the toolchain's bin directory is RPI4_TOOLCHAIN_BIN,
# default ~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin), each image's configure lines and banner tokens are checked
# and tools/check_rpi4_boot_image.sh is run on it; refexport_new and oracle are built from the same clone (the host's identity of the same
# commit). R0558's identity probe is NOT carried: R0559 changes the bus code, so its images differ from R0558's by design (D9).
# The Kickstart ROM is read in place (AMINDS_KICKSTART_ROM, default /home/francesco/Amiga_ROM/...); the diskette is named by file name only.
# The build directories go to <out-dir>; nothing is placed in the delivery directory /home/francesco/aminds-target-images/ and nothing is sat.
# Usage: bash build_r0559_images.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0559_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0559_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SPOOKY="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0559_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0559 build_r0559_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0559_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    if [ "${k}" = S ]; then grep -qa " cores-k=on cores-k-allp=on cores-k-probe=on" "${img}" || { ok=0; why="${why} [no cores-k=on cores-k-allp=on cores-k-probe=on]"; }; fi
    if [ "${k}" = F ]; then grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${OUT}/${dd}.bi.log"))"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
# F: the shipped configuration (cores on, the flip on core 2, the cut) on Spooky Town
if build "build-r0559-f-spooky" r0559-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}"; then
    check F "build-r0559-f-spooky" r0559-bench-f "${SPOOKY}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
    row F "build-r0559-f-spooky" r0559-bench-f "${SPOOKY}"
fi
# S1: R0558's K all-P image with the probe (ADR-0085 A3 S1), on Spooky Town
if build "build-r0559-s1-spooky" r0559-bench-s1 "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
        -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON; then
    check S "build-r0559-s1-spooky" r0559-bench-s1 "${SPOOKY}" "R0542 cores: ON, K: ON" "R0546 flip: OFF"
    row S "build-r0559-s1-spooky" r0559-bench-s1 "${SPOOKY}"
fi
D="${OUT}/build-r0559-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0559_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0559-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0559-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0559 board images from %s (build_r0559_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0559_images.txt"
cat "${OUT}/r0559_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0559 IMAGES: ALL CHECKS PASS" || echo "R0559 IMAGES: FAIL"
exit "${FAIL}"
