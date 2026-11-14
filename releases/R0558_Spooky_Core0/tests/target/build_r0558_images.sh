#!/usr/bin/env bash
#
# build_r0558_images.sh - R0558 Gate 4 (ADR-0085 Amendment A3, RATIFIED for S1 only by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"; R0558-BOARD = R0557-BOARD's rows 3-6, "le salto").
# R0557's build script (copied, adapted) for R0558's board images, from a COMMIT, in a clean clone outside every work tree: the S1 image - the K all-P image with the pace-wait,
# tmaxf, nb and counter 1 = L2D_CACHE_REFILL (-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON) - on Spooky Town; R0557-BOARD's rows 3-6: F x2
# (the shipped configuration on Capricorn One and Workbench 1.3) and H x2 (the board-hash image with the cores, the board Oracle, on Capricorn One and Workbench 1.3); then refexport_new and
# oracle from the same clone. Each image's configure lines and banner tokens are checked and tools/check_rpi4_boot_image.sh run on it. THE IDENTITY PROBE: the four F/H images are
# rebuilt a second time under R0558's NAMES REPLACED BY R0557's (r0558-bench-f -> r0557-bench-f) and compared byte for byte with R0557's table (releases/R0557_Spooky_Artefacts/tests/target/
# r0557_images.txt in the clone): the image name is the only text that may differ between R0558's F/H images and R0557's. The build directories go to <out-dir>; nothing is placed in the
# delivery directory /home/francesco/aminds-target-images/ and nothing is sat.
# Usage: bash build_r0558_images.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0558_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0558_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0558_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0558 build_r0558_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0558_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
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
    if [ "${k}" = S ]; then grep -qa " cores-k=on cores-k-allp=on cores-k-probe=on" "${img}" || { ok=0; why="${why} [no cores-k=on cores-k-allp=on cores-k-probe=on]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
disk_of() { case "$1" in sota) echo "${SOTA}";; capricorn) echo "${CAPR}";; wb13) echo "${WB13}";; spooky) echo "${SPOOKY}";; esac; }
disk="$(disk_of spooky)"
if build "build-r0558-s1-spooky" r0558-bench-s1 "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
        -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON; then
    check S "build-r0558-s1-spooky" r0558-bench-s1 "${disk}" "R0542 cores: ON, K: ON" "R0546 flip: OFF"
    row S "build-r0558-s1-spooky" r0558-bench-s1 "${disk}"
fi
for tk in capricorn wb13; do
    disk="$(disk_of "${tk}")"
    if build "build-r0558-f-${tk}" r0558-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check F "build-r0558-f-${tk}" r0558-bench-f "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row F "build-r0558-f-${tk}" r0558-bench-f "${disk}"
    fi
done
for tk in capricorn wb13; do   # the H images of the board Oracle (R0556's recipe): the hash image with the cores, the flip core off
    disk="$(disk_of "${tk}")"
    if build "build-r0558-h-${tk}" r0558-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; then
        check H "build-r0558-h-${tk}" r0558-bench-h "${disk}" "R0546 flip: OFF"
        row H "build-r0558-h-${tk}" r0558-bench-h "${disk}"
    fi
done
# THE IDENTITY PROBE: rebuild F and H under R0557's names; compare with R0557's table (the name is the only text allowed to differ)
# the H image embeds its commit id (board-hash=on id=<commit>): the id is the second text allowed to differ, so it is replaced by R0557's before the hash
OLDC="$(sed -n '1s/^.* from \([0-9a-f]\{40\}\) .*$/\1/p' "${T}/releases/R0557_Spooky_Artefacts/tests/target/r0557_images.txt")"
IDROWS=""
for tk in capricorn wb13; do
    disk="$(disk_of "${tk}")"
    build "idprobe-r0557-f-${tk}" r0557-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" && IDROWS="${IDROWS}F ${tk} $(sha256sum "${OUT}/idprobe-r0557-f-${tk}/kernel8.img" | cut -d' ' -f1)
"
    build "idprobe-r0557-h-${tk}" r0557-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON && IDROWS="${IDROWS}H ${tk} $(perl -0777 -pe "s/${CC}/${OLDC}/g" "${OUT}/idprobe-r0557-h-${tk}/kernel8.img" | sha256sum | cut -d' ' -f1)
"
done
IDOUT=""
while read -r arm tk sha; do
    [ -n "${arm}" ] || continue
    case "${tk}" in capricorn) dn="build-r0557-$(echo ${arm} | tr FH fh)-capricorn";; wb13) dn="build-r0557-$(echo ${arm} | tr FH fh)-wb13";; esac
    want="$(grep -m1 "^${arm} ${dn} " "${T}/releases/R0557_Spooky_Artefacts/tests/target/r0557_images.txt" | sed -E 's/^.* ([0-9]+) ([0-9a-f]{64}) ([0-9]+) ([0-9a-f]{64})$/\2/')"
    if [ "${sha}" = "${want}" ]; then IDOUT="${IDOUT}  [IDENTICAL] ${arm} ${tk}: R0558's tree under R0557's image name is byte-identical to R0557's ${dn} (${sha:0:16}...)
"; else IDOUT="${IDOUT}  [DIFFERS] ${arm} ${tk}: ${sha:0:16}... against R0557's ${want:0:16}...
"; fi
done <<< "${IDROWS}"
printf '%s' "${IDOUT}"
D="${OUT}/build-r0558-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0558_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0558-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0558-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0558 board images from %s (build_r0558_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s# identity probe (R0558 tree, R0557 image names, against r0557_images.txt):\n%s' "${CC}" "${ROWS}" "$(printf '%s' "${IDOUT}" | sed 's/^/# /')" > "${OUT}/r0558_images.txt"
cat "${OUT}/r0558_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0558 IMAGES: ALL CHECKS PASS" || echo "R0558 IMAGES: FAIL"
exit "${FAIL}"
