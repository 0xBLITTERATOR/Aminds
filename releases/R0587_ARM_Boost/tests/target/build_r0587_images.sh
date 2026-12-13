#!/usr/bin/env bash
#
# build_r0587_images.sh - R0587 Gate 3, T-AB3 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13; specs/spec.md AB-2.4, AB-5.4; R0585's build_r0585_images.sh, read, not edited): the DELIVERY only.
# From a COMMIT, in a clean clone outside every work tree, with R0585's recipes (R0587 changes config.txt only, so the kernels are R0585's, byte for byte):
#   F  the shipped configuration on Spooky Town, image name r0585-f (the NAME is part of the kernel's bytes: it is kept, so that the bytes can be R0585's), built for the cmp only, NOT delivered;
#   S  the shipped image, Workbench 1.3, image name r0585-f, folder kernel8-r0587-shipped (the freeze's candidate, NOT a sitting row);
# then: cmp of F with kernel8-r0585-f-spooky.img (sha256 d4d2844f...0b9d) and of S with kernel8-r0585-shipped.img (sha256 685a583b...c1a2) - both must be IDENTICAL - and the delivered config.txt
# (this commit's src/hal/rpi4/config.txt with only kernel= changed, plus a first Italian comment line, exactly one arm_boost=1) and the folder's SHA256SUMS.
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat. Bare-Metal Target Validation is Francesco's alone.
# Usage: bash build_r0587_images.sh <commit> <out-dir>  (build directories in <out-dir>.build/)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0587_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
IMG=/home/francesco/aminds-target-images
F_REF="${IMG}/kernel8-r0585-f-spooky/kernel8-r0585-f-spooky.img"; F_SHA=d4d2844f9e9a776e6a843c56f2476fb0931e63cc72b9dbfaac867374a8850b9d
S_REF="${IMG}/kernel8-r0585-shipped/kernel8-r0585-shipped.img"; S_SHA=685a583b4cf20f88f2666074e8e9144038b4c0b9f9edbb2f0cda68ded26bc1a2
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
[ -f "${F_REF}" ] && [ -f "${S_REF}" ] || { echo "[FAIL] the R0585 reference images are not at ${IMG}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0587_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0587 build_r0587_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0587_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
F_ARGS=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON")
fimg() {   # fimg <dir> <disk> <reference image> <reference sha256>: the R0585 F recipe (image name r0585-f), built and compared, not delivered
    local dd="$1" disk="$2" ref="$3" sha="$4" img w ok=1
    build "${dd}" r0585-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" || return 1
    img="${B}/${dd}/kernel8.img"
    for w in "${F_ARGS[@]}"; do grep -qF -- "${w}" "${B}/${dd}.cfg.log" || { ok=0; echo "  [FAIL] ${dd}: configure lacks '${w}'"; }; done
    grep -qaF "r0585-f" "${img}" && grep -qaF "disk=${disk}" "${img}" && grep -qaF " disk-menu=on" "${img}" || { ok=0; echo "  [FAIL] ${dd}: the banner (name, disk, disk-menu) is not the F recipe's"; }
    ! grep -qa "board-hash=on" "${img}" && ! grep -qa "core0-probe=on" "${img}" || { ok=0; echo "  [FAIL] ${dd}: a hash or probe token in an F image"; }
    [ "${ok}" = 1 ] && echo "  [PASS] ${dd}: configure '${F_ARGS[*]}'; name r0585-f; disk=${disk}; disk-menu=on" || FAIL=1
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${B}/${dd}/aminds_rpi4_boot.elf" "${img}" > "${B}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/${dd}.bi.log"; then
        echo "  [PASS] ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "$(sha256sum "${img}" | cut -d' ' -f1)" = "${sha}" ] && cmp -s "${img}" "${ref}"; then
        echo "  [PASS] ${dd}: the kernel is sha256 ${sha:0:8}...${sha: -4} and cmp-IDENTICAL to $(basename "${ref}") ($(stat -c %s "${img}") bytes)"
    else echo "  [FAIL] ${dd}: the kernel is NOT identical to $(basename "${ref}") (sha256 $(sha256sum "${img}" | cut -c1-12), wanted ${sha:0:12}) - STOP, R0587 changed machine code or the recipe differs"; FAIL=1; fi
}
deliver() {   # deliver <folder> <boot line> <build dir>: the folder layout of 2026-11-21
    local f="$1" line="$2" img="${B}/$3/kernel8.img"
    rm -rf "${OUT:?}/${f}"; mkdir -p "${OUT}/${f}"
    cp "${img}" "${OUT}/${f}/${f}.img"
    { echo "# ${line}"; sed -e "s/^kernel=kernel8\.img$/kernel=${f}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${OUT}/${f}/config.txt"
    [ "$(grep -c '^kernel=' "${OUT}/${f}/config.txt")" = 1 ] && grep -qx "kernel=${f}.img" "${OUT}/${f}/config.txt" \
        && [ "$(diff <(sed 1d "${OUT}/${f}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
        && [ "$(grep -c '^arm_boost=1$' "${OUT}/${f}/config.txt")" = 1 ] \
        && echo "  [PASS] ${f}/config.txt: src/hal/rpi4/config.txt with only kernel= changed (kernel=${f}.img), plus the first comment line; exactly one arm_boost=1" \
        || { echo "  [FAIL] ${f}/config.txt is not the source config.txt with only kernel= changed, or has not exactly one arm_boost=1"; FAIL=1; }
    (cd "${OUT}/${f}" && sha256sum "${f}.img" config.txt > SHA256SUMS)
}
fimg build-r0587-f-spooky "${SPOOKY}" "${F_REF}" "${F_SHA}"
fimg build-r0587-shipped "${WB13}" "${S_REF}" "${S_SHA}" && deliver kernel8-r0587-shipped "R0587: kernel8-r0587-shipped.img, l'immagine consegnata (gli stessi byte di kernel8-r0585-shipped.img), Workbench 1.3, con arm_boost=1 (CPU a 1,8 GHz sulle Pi 4B recenti); non e' un avvio della seduta" build-r0587-shipped
(cd "${OUT}" && sha256sum kernel8-r0587-*/kernel8-r0587-*.img kernel8-r0587-*/config.txt > SHA256SUMS)
(cd "${OUT}" && sha256sum -c --quiet SHA256SUMS) && echo "  [PASS] SHA256SUMS (relative paths): sha256sum -c OK" || { echo "  [FAIL] sha256sum -c"; FAIL=1; }
for f in "${OUT}"/kernel8-r0587-*/; do (cd "${f}" && sha256sum -c --quiet SHA256SUMS) || { echo "  [FAIL] ${f}SHA256SUMS"; FAIL=1; }; done
echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0587 IMAGES: ALL CHECKS PASS" || echo "R0587 IMAGES: FAIL"
exit "${FAIL}"
