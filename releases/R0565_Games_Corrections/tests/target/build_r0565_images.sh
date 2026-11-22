#!/usr/bin/env bash
#
# build_r0565_images.sh - R0565 Gate 3 (spec section M; the coordinator's brief, deliverable 8): the board images for Francesco's sitting, from a
# COMMIT, in a clean clone outside every work tree. R0563's recipe (releases/R0563_Eon_Interrupt_Sampling/tests/target/build_r0563_a3_images.sh)
# re-titled, with R0565's set:
#   F  the shipped configuration (cores, the flip core, the cut, the disk menu ON) on Spooky Town: the rule-L row (mandatory: D-A3.8, the
#      check_cck_structure.sh verdict DIFFERS), name r0565-f;
#   H  the board-hash image with the cores and the menu (the board Oracle; R0556's recipe: the flip core off) on Workbench 1.3, name r0565-h;
#   S  the shipped image: the F configuration with Workbench 1.3 as the power-on diskette (R0563's build_shipped_r0563.sh form), name r0565-f,
#      built and checked, kept beside the others for the freeze;
# then refexport_new and oracle (build-r0565-cmp, kept at the images' identity for the H row's board_compare after the sitting).
# The layout of 2026-11-21: one folder per kernel, kernel8-r0565-<kind>-<title>/, the kernel under that name, a config.txt (the source
# config.txt with only kernel= changed, plus a first comment line naming the boot) and a SHA256SUMS; a top-level SHA256SUMS.
# Each image's configure lines and banner tokens are checked and tools/check_rpi4_boot_image.sh is run on it.
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat. Bare-Metal Target Validation is Francesco's alone.
# Usage: bash build_r0565_images.sh <commit> <out-dir> [t7c]  (build directories in <out-dir>.build/)
# [R0565 Gate 4, ADR-0026 A3 addendum D-A3.1 (A3.2), 2026-11-22: the optional third argument t7c names the second sitting's images,
#  kernel8-r0565-c3-f-spooky (the one boot) and kernel8-r0565-c4-h-wb13 (a fallback row only), with their Italian boot lines; the recipe,
#  the configurations and the checks are unchanged, and without the argument the output is the first sitting's, as before.]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0565_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; EONA="Eon (The Black Lotus) A.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0565_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0565 build_r0565_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0565_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
deliver() {   # deliver <folder> <boot line>: the folder layout of 2026-11-21
    local f="$1" line="$2" img="${B}/$3/kernel8.img"
    rm -rf "${OUT:?}/${f}"; mkdir -p "${OUT}/${f}"
    cp "${img}" "${OUT}/${f}/${f}.img"
    { echo "# ${line}"; sed -e "s/^kernel=kernel8\.img$/kernel=${f}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${OUT}/${f}/config.txt"
    [ "$(grep -c '^kernel=' "${OUT}/${f}/config.txt")" = 1 ] && grep -qx "kernel=${f}.img" "${OUT}/${f}/config.txt" \
        && [ "$(diff <(sed 1d "${OUT}/${f}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
        && echo "  [PASS] ${f}/config.txt: src/hal/rpi4/config.txt with only kernel= changed (kernel=${f}.img), plus the first comment line" \
        || { echo "  [FAIL] ${f}/config.txt is not the source config.txt with only kernel= changed"; FAIL=1; }
    (cd "${OUT}/${f}" && sha256sum "${f}.img" config.txt > SHA256SUMS)
}
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${B}/$2/kernel8.img" elf="${B}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${B}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    grep -qaF " disk-menu=on" "${img}" || { ok=0; why="${why} [no disk-menu=on]"; }
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    if [ "${k}" != H ]; then grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }; grep -qa "core0-probe=on" "${img}" && { ok=0; why="${why} [core0-probe=on in an F image]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}; disk-menu=on$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${B}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${B}/${dd}.bi.log"))"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "${k}" != H ] && [ -n "${TID_BASE_ELF:-}" ] && [ -n "${TID_BASE_IMG:-}" ]; then
        if bash "${T}/releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh" --identity "${TID_BASE_ELF}" "${TID_BASE_IMG}" "${elf}" "${T}/src/hal/rpi4/am_fb_rpi4.c" > "${B}/${dd}.tid.log" 2>&1; then
            echo "  [PASS] ${k} ${dd}: T-ID identity form against the shipped base ($(grep -c '\[PASS\]' "${B}/${dd}.tid.log") PASS lines)"
        else echo "  [FAIL] ${k} ${dd}: T-ID identity form: $(grep -m2 '\[FAIL\]' "${B}/${dd}.tid.log" | tr '\n' ' ') - ADR-0086 A1 returns this case to Gate 1"; FAIL=1; fi
    fi
    ROWS="${ROWS}${k} ${dd} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) elf $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
F_ARGS=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON")
fimg() {   # fimg <folder> <dir> <disk> <boot line>
    build "$2" r0565-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" \
      && check F "$2" r0565-f "$3" "${F_ARGS[@]}" \
      && deliver "$1" "$4" "$2"
}
himg() {   # himg <folder> <dir> <disk> <boot line>
    build "$2" r0565-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON \
      && check H "$2" r0565-h "$3" "R0546 flip: OFF" "R0564 disk menu: ON" \
      && deliver "$1" "$4" "$2"
}
if [ "${3:-}" = t7c ]; then
fimg kernel8-r0565-c3-f-spooky build-r0565-c3-f-spooky "${SPOOKY}" "R0565 seconda seduta, avvio unico: kernel8-r0565-c3-f-spooky.img, immagine F con la clausola D riscritta (D-A3.1), Spooky Town fino alla fine, menu chiuso; log r0565_c3_f_spooky.log"
himg kernel8-r0565-c4-h-wb13 build-r0565-c4-h-wb13 "${WB13}" "R0565 seconda seduta, riserva: kernel8-r0565-c4-h-wb13.img, immagine H (hash della scheda, Oracolo), Workbench 1.3, solo se l'Oracolo di c2 fallisce; log r0565_c4_h_wb13.log"
else
fimg kernel8-r0565-c1-f-spooky build-r0565-c1-f-spooky "${SPOOKY}" "R0565 avvio 1: kernel8-r0565-c1-f-spooky.img, immagine F (configurazione consegnata, menu attivo), Spooky Town, poi Shinobi dal menu F12; log r0565_c1_f_spooky.log"
himg kernel8-r0565-c2-h-wb13 build-r0565-c2-h-wb13 "${WB13}" "R0565 avvio 2: kernel8-r0565-c2-h-wb13.img, immagine H (hash della scheda, Oracolo), Workbench 1.3; log r0565_c2_h_wb13.log"
fi
fimg kernel8-r0565-shipped build-r0565-shipped "${WB13}" "R0565: kernel8-r0565-shipped.img, l'immagine consegnata (configurazione F), Workbench 1.3; non e' un avvio della seduta"
# the comparison tools (the H rows' board_compare reads refexport_new at the same id); kept after the sitting
D="${B}/build-r0565-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0565_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0565-cmp: refexport_new --version is ${XID:0:12}..., the H images' identity" || { echo "  [FAIL] build-r0565-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
(cd "${OUT}" && sha256sum kernel8-r0565-*/kernel8-r0565-*.img kernel8-r0565-*/config.txt > SHA256SUMS)
(cd "${OUT}" && sha256sum -c --quiet SHA256SUMS) && echo "  [PASS] SHA256SUMS (relative paths): sha256sum -c OK" || { echo "  [FAIL] sha256sum -c"; FAIL=1; }
for f in "${OUT}"/kernel8-r0565-*/; do (cd "${f}" && sha256sum -c --quiet SHA256SUMS) || { echo "  [FAIL] ${f}SHA256SUMS"; FAIL=1; }; done
printf '# R0565 board images from %s (build_r0565_images.sh): arm dir name "disk" bytes sha256 elf elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0565_images.txt"
cat "${OUT}/r0565_images.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0565 IMAGES: ALL CHECKS PASS" || echo "R0565 IMAGES: FAIL"
exit "${FAIL}"
