#!/usr/bin/env bash
#
# build_stack_r0563_r0564_images.sh - the ONE board sitting of the stack of R0563 (ADR-0023 Amendment A2, RATIFIED 2026-11-18) and R0564
# (ADR-0086 and Amendment A1, RATIFIED 2026-11-17 and 2026-11-18), Francesco's "a: pila unica (Recommended)" of 2026-11-18. Both releases'
# recipes merged (releases/R0563_Eon_Interrupt_Sampling/tests/target/build_r0563_images.sh and build_r0564_images.sh beside this file), from
# a COMMIT, in a clean clone outside every work tree:
#   F  the shipped configuration (cores, the flip core, the cut; the menu ON by default since R0564) on Eon disk A, Spooky Town, State of
#      the Art, Capricorn One and Workbench 1.3;
#   P  the core-0 probe image (-DAMINDS_CORE0_PROBE=ON, the menu on) on Spooky Town;
#   H  the board-hash image with the cores and the menu (the board Oracle) on State of the Art, Capricorn One and Workbench 1.3;
#   FW the RP2040 firmware (firmware/rp2040) of the same commit, which must be byte-identical to R0564's aminds_kbd-r0564.uf2 (d9753901...):
#      neither R0563 nor the stack touches firmware/; a difference is a FAIL, never renamed away;
# then refexport_new and oracle (build-stack-cmp, kept at the images' identity for the H rows' board_compare after the sitting).
# Each kernel is copied as kernel8-stack-c<N>-<kind>-<title>.img, N the boot number of the joint run sheet
# (releases/R0564_Disk_Menu/docs/stack_r0563_r0564/run_sheet.txt), with a SHA256SUMS. Boot 0 has no kernel of its own (kernel8-r0559-shipped.img).
# Each image's configure lines and banner tokens are checked (` disk-menu=on` in every one) and tools/check_rpi4_boot_image.sh is run on it.
# With TID_BASE_ELF and TID_BASE_IMG set (the shipped recipe's build at a2b1e900, releases/R0562_Core0_HAL/tests/target/build_shipped_r0559.sh),
# R0564's T-ID identity form (tests/host/check_fb_on_line_identity.sh --identity, ADR-0086 A1.7) is run on every F image too.
# Nothing is placed in /home/francesco/aminds-target-images/; nothing is sat.
# Usage: bash build_stack_r0563_r0564_images.sh <commit> <out-dir>        (build directories in <out-dir>.build/)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_stack_r0563_r0564_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
B="${OUT}.build"; mkdir -p "${B}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SDK="${PICO_SDK_PATH:-/home/francesco/pico/pico-sdk}"
FW_WANT="d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89"   # R0564 Gate 3's aminds_kbd-r0564.uf2 (gate3_record.txt 2.8)
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; EONA="Eon (The Black Lotus) A.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/stack6364_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== stack R0563+R0564 build_stack_r0563_r0564_images.sh from ${CC:0:12} (a clean clone outside every work tree); $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${B}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${STACK_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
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
    if [ "${k}" = F ]; then grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }; grep -qa "core0-probe=on" "${img}" && { ok=0; why="${why} [core0-probe=on in an F image]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}; disk-menu=on$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${B}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${B}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${B}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${B}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "${k}" = F ] && [ -n "${TID_BASE_ELF:-}" ] && [ -n "${TID_BASE_IMG:-}" ]; then
        if bash "${T}/releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh" --identity "${TID_BASE_ELF}" "${TID_BASE_IMG}" "${elf}" "${T}/src/hal/rpi4/am_fb_rpi4.c" > "${B}/${dd}.tid.log" 2>&1; then
            echo "  [PASS] ${k} ${dd}: T-ID identity form against the shipped base ($(grep -c '\[PASS\]' "${B}/${dd}.tid.log") PASS lines)"
        else echo "  [FAIL] ${k} ${dd}: T-ID identity form: $(grep -m2 '\[FAIL\]' "${B}/${dd}.tid.log" | tr '\n' ' ') - ADR-0086 A1 returns this case to Gate 1"; FAIL=1; fi
    fi
    cp "${img}" "${OUT}/${of}"
    ROWS="${ROWS}${k} ${of} ${dd} ${n} \"${disk}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) elf $(sha256sum "${elf}" | cut -d' ' -f1)
"
}
F_ARGS=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON")
fimg() {   # fimg <boot> <title-key> <disk>
    build "build-stack-c$1-f-$2" stack6364-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" \
      && check F "build-stack-c$1-f-$2" stack6364-f "$3" "kernel8-stack-c$1-f-$2.img" "${F_ARGS[@]}"
}
himg() {   # himg <boot> <title-key> <disk>  (R0556's recipe: the hash image with the cores, the flip core off; the menu on by default)
    build "build-stack-c$1-h-$2" stack6364-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON \
      && check H "build-stack-c$1-h-$2" stack6364-h "$3" "kernel8-stack-c$1-h-$2.img" "R0546 flip: OFF" "R0564 disk menu: ON"
}
# the sitting's order (the run sheet's table): boot 0 is kernel8-r0559-shipped.img with the new firmware, no image here
fimg 1 eon "${EONA}"
fimg 2 spooky "${SPOOKY}"
build build-stack-c3-p-spooky stack6364-p "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}" -DAMINDS_CORE0_PROBE=ON \
  && check P build-stack-c3-p-spooky stack6364-p "${SPOOKY}" kernel8-stack-c3-p-spooky.img "R0562 core0 probe: ON" "R0564 disk menu: ON"
himg 4 wb13 "${WB13}"
fimg 5 sota "${SOTA}"
fimg 6 capricorn "${CAPR}"
fimg 7 wb13 "${WB13}"
himg 8 sota "${SOTA}"
himg 9 capricorn "${CAPR}"
# the RP2040 firmware of the same commit
FW="${B}/build-stack-rp2040"; rm -rf "${FW}"
if cmake -B "${FW}" -S "${T}/firmware/rp2040" "-DPICO_SDK_PATH=${SDK}" > "${FW}.cfg.log" 2>&1 && cmake --build "${FW}" -j2 > "${FW}.build.log" 2>&1; then
    nw=$(grep -ci "warning" "${FW}.build.log"); got="$(sha256sum "${FW}/aminds_kbd.uf2" | cut -d' ' -f1)"
    cp "${FW}/aminds_kbd.uf2" "${OUT}/aminds_kbd-r0564.uf2"
    if [ "${got}" = "${FW_WANT}" ]; then echo "  [PASS] the RP2040 firmware builds (${nw} warnings), $(stat -c %s "${FW}/aminds_kbd.uf2") B, byte-identical to R0564's aminds_kbd-r0564.uf2 (${FW_WANT:0:16}...)"
    else echo "  [FAIL] the RP2040 firmware's sha256 is ${got}, not R0564's ${FW_WANT}"; FAIL=1; fi
    ROWS="${ROWS}FW aminds_kbd-r0564.uf2 build-stack-rp2040 aminds_kbd \"-\" $(stat -c %s "${FW}/aminds_kbd.uf2") ${got} elf $(sha256sum "${FW}/aminds_kbd.elf" | cut -d' ' -f1)
"
else echo "  [FAIL] the RP2040 firmware did not build"; FAIL=1; fi
# the comparison tools (the H rows' board_compare reads refexport_new at the same id); kept after the sitting
D="${B}/build-stack-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${STACK_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-stack-cmp: refexport_new --version is ${XID:0:12}..., the H images' identity" || { echo "  [FAIL] build-stack-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
(cd "${OUT}" && sha256sum kernel8-stack-c*.img aminds_kbd-r0564.uf2 > SHA256SUMS)
printf '# stack R0563+R0564 board images and firmware from %s (build_stack_r0563_r0564_images.sh): arm file dir name "disk" bytes sha256 elf elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/stack_images.txt"
cat "${OUT}/stack_images.txt"; echo "--- SHA256SUMS"; cat "${OUT}/SHA256SUMS"
[ "${FAIL}" -eq 0 ] && echo "STACK R0563+R0564 IMAGES: ALL CHECKS PASS" || echo "STACK R0563+R0564 IMAGES: FAIL"
exit "${FAIL}"
