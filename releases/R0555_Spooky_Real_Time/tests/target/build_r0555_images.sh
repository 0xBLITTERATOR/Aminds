#!/usr/bin/env bash
#
# build_r0555_images.sh - R0555 Gate 3/4 (ADR-0085 D7, D8, D10.3; RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a,
# Q6 a"). R0556's build_r0556_images.sh (read, not copied: its clone, build, check and row functions) for R0555's board images, from a
# COMMIT, in a clean clone outside every work tree: F x4 - the shipped configuration (the cores, the flip core and the cut by default) on
# Spooky Town, State of the Art, Capricorn One and Workbench 1.3 - H x2 - the board-hash image with the cores (the board Oracle, R0556's
# recipe) on Capricorn One and Workbench 1.3 - and K-ALLP - the K instrument with every interval P (-DAMINDS_SMP_CORES=ON
# -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON, VSYNC OFF; the flip core off, refused with K) - on Spooky Town (D8.3 (a)). Each image's
# configure lines and banner tokens are checked and tools/check_rpi4_boot_image.sh run on it (the cores image's .bss bound, D4.1); then
# refexport_new and oracle are built from the same clone. The build directories go to <out-dir>; nothing is placed in the delivery
# directory /home/francesco/aminds-target-images/ (that is the sitting's step, not this script's) and nothing is sat.
# Usage: bash build_r0555_images.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0555_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0555_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0555_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0555 build_r0555_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0555_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    if [ "${disk}" != "(none)" ]; then grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }; fi
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    if [ "${k}" = K ]; then grep -qa " cores-k=on cores-k-allp=on" "${img}" || { ok=0; why="${why} [no cores-k=on cores-k-allp=on]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
disk_of() { case "$1" in sota) echo "${SOTA}";; capricorn) echo "${CAPR}";; wb13) echo "${WB13}";; spooky) echo "${SPOOKY}";; esac; }
for tk in spooky sota capricorn wb13; do
    disk="$(disk_of "${tk}")"
    if build "build-r0555-f-${tk}" r0555-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check F "build-r0555-f-${tk}" r0555-bench-f "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row F "build-r0555-f-${tk}" r0555-bench-f "${disk}"
    fi
done
for tk in capricorn wb13; do   # the H images of the board Oracle (R0556's recipe): the hash image with the cores, the flip core off
    disk="$(disk_of "${tk}")"
    if build "build-r0555-h-${tk}" r0555-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; then
        check H "build-r0555-h-${tk}" r0555-bench-h "${disk}" "R0546 flip: OFF"
        row H "build-r0555-h-${tk}" r0555-bench-h "${disk}"
    fi
done
disk="$(disk_of spooky)"
if build "build-r0555-kallp-spooky" r0555-bench-kallp "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
        -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON; then
    check K "build-r0555-kallp-spooky" r0555-bench-kallp "${disk}" "R0542 cores: ON, K: ON" "R0546 flip: OFF"
    row K "build-r0555-kallp-spooky" r0555-bench-kallp "${disk}"
fi
D="${OUT}/build-r0555-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0555_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0555-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0555-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0555 board images from %s (build_r0555_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0555_images.txt"
cat "${OUT}/r0555_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0555 IMAGES: ALL CHECKS PASS" || echo "R0555 IMAGES: FAIL"
exit "${FAIL}"
