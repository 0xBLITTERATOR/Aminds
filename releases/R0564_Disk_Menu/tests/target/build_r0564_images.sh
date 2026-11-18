#!/usr/bin/env bash
#
# build_r0564_images.sh - R0564 (ADR-0086 and Amendment A1, RATIFIED by Francesco 2026-11-17 and 2026-11-18; spec revision 3, 11): the
# sitting's board images, from a COMMIT, in a clean clone outside every work tree (R0557's build_r0557_images.sh, adapted):
#   F  the shipped configuration (cores, the flip core, the cut; the menu ON by default) on Spooky Town (boot 2) and on Eon disk A (boot 5);
#   H  the board-hash image with the cores and the menu (the board Oracle; boot 1) on Workbench 1.3;
#   P  the core-0 probe image (-DAMINDS_CORE0_PROBE=ON) on Spooky Town (boot 4);
# and the RP2040 firmware (firmware/rp2040, the Pico SDK build) of the same commit. Each image's configure lines and banner tokens are
# checked (` disk-menu=on` in every one, R0564's banner token) and tools/check_rpi4_boot_image.sh run on it; refexport_new and oracle are
# built from the same clone (the H image's comparison needs the same id). The kernels and the firmware are copied, renamed, into <out-dir>
# with a SHA256SUMS; the build directories go to <out-dir>.build/. Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat.
# Each image's power-on diskette is a compile-time name (AMINDS_DISK_IMAGE), so boots 2 and 5 need two F images.
# Usage: bash build_r0564_images.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0564_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SDK="${PICO_SDK_PATH:-/home/francesco/pico/pico-sdk}"
export PATH="${TCBIN}:${PATH}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; EONA="Eon (The Black Lotus) A.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0564_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0564 build_r0564_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0564_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
check() {   # check <arm> <dir> <name> <disk> <out-file> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" of="$5" img="${B}/$2/kernel8.img" elf="${B}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 5
    for w in "$@"; do grep -qF -- "${w}" "${B}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    grep -qaF " disk-menu=on" "${img}" || { ok=0; why="${why} [no disk-menu=on]"; }
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    if [ "${k}" = P ]; then grep -qaF " core0-probe=on disk-menu=on" "${img}" || { ok=0; why="${why} [no core0-probe=on disk-menu=on]"; }; fi
    if [ "${k}" = F ]; then grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}; disk-menu=on" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${B}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    cp "${img}" "${OUT}/${of}"
    ROWS="${ROWS}${k} ${of} ${dd} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) elf $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
build build-r0564-f-spooky r0564-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}" \
  && check F build-r0564-f-spooky r0564-f "${SPOOKY}" kernel8-r0564-f-spooky.img "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"
build build-r0564-f-eon r0564-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${EONA}" \
  && check F build-r0564-f-eon r0564-f "${EONA}" kernel8-r0564-f-eon.img "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"
build build-r0564-h-wb13 r0564-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON \
  && check H build-r0564-h-wb13 r0564-h "${WB13}" kernel8-r0564-h.img "R0546 flip: OFF" "R0564 disk menu: ON"
build build-r0564-p-spooky r0564-p "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}" -DAMINDS_CORE0_PROBE=ON \
  && check P build-r0564-p-spooky r0564-p "${SPOOKY}" kernel8-r0564-p.img "R0562 core0 probe: ON" "R0564 disk menu: ON"
# the RP2040 firmware of the same commit
FW="${B}/build-r0564-rp2040"; rm -rf "${FW}"
if cmake -B "${FW}" -S "${T}/firmware/rp2040" "-DPICO_SDK_PATH=${SDK}" > "${FW}.cfg.log" 2>&1 && cmake --build "${FW}" -j2 > "${FW}.build.log" 2>&1; then
    nw=$(grep -ci "warning" "${FW}.build.log")
    cp "${FW}/aminds_kbd.uf2" "${OUT}/aminds_kbd-r0564.uf2"
    echo "  [PASS] the RP2040 firmware builds (${nw} warnings): aminds_kbd-r0564.uf2 $(stat -c %s "${FW}/aminds_kbd.uf2") B"
    ROWS="${ROWS}FW aminds_kbd-r0564.uf2 build-r0564-rp2040 aminds_kbd \"-\" $(stat -c %s "${FW}/aminds_kbd.uf2") $(sha256sum "${FW}/aminds_kbd.uf2" | cut -d' ' -f1) elf $(sha256sum "${FW}/aminds_kbd.elf" | cut -d' ' -f1)
"
else echo "  [FAIL] the RP2040 firmware did not build"; FAIL=1; fi
# the comparison tools (the H image's board_compare reads refexport_new at the same id)
D="${B}/build-r0564-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0564_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0564-cmp: refexport_new --version is ${XID:0:12}..., the H image's identity" || { echo "  [FAIL] build-r0564-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
(cd "${OUT}" && sha256sum kernel8-r0564-*.img aminds_kbd-r0564.uf2 > SHA256SUMS)
printf '# R0564 board images and firmware from %s (build_r0564_images.sh): arm file dir name "disk" bytes sha256 elf elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0564_images.txt"
cat "${OUT}/r0564_images.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "R0564 IMAGES: ALL CHECKS PASS" || echo "R0564 IMAGES: FAIL"
exit "${FAIL}"
