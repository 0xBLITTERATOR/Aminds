#!/usr/bin/env bash
#
# build_s2b_r0568.sh - R0568 Gate 3 on ADR-0090 Amendment A2 (spec revision 6, A21: section 14 step 7 names S2b): THE S2b IMAGE
# (docs/gate4/sitting_plan_s2b.txt), build_s2_r0568.sh taken over with only the names changed (the image, its folder, the log, the
# config.txt comment line). Model in force:
# Opus 5.5. R0569's build_shipped_r0569.sh's method (releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh): a `git
# archive` of <commit> extracted outside every work tree, SOURCE_DATE_EPOCH fixed, the toolchain from ~/.local/opt, the ROM read in place.
#   1. the S2b image = the shipped F configuration (cores on, the flip on core 2, the cut, the disk menu) plus -DAMINDS_USB_HOST=ON, name
#      r0568-s2b-usbhost, disk spooky_town_fixed.adf (the Spooky Town F images' disk name: R0565's c3 recipe), built TWICE into two build
#      directories, the two kernel8.img and the two ELFs cmp-identical;
#   2. its configure log carries the F witnesses and "R0568 usb host: ON"; its banner " usb-host=on" after " disk-menu=on" and
#      " disk=spooky_town_fixed.adf"; no board-hash, core0-probe or usb-probe token;
#   3. tools/check_rpi4_boot_image.sh and tests/check_usb_worker.sh pass on it;
#   4. the delivery folder <deliver>/kernel8-r0568-s2b-usbhost/: kernel8-r0568-s2b-usbhost.img, config.txt (the tree's src/hal/rpi4/config.txt
#      with only kernel= changed, an Italian first comment line naming the image and the log), SHA256SUMS. <deliver> must not be
#      /home/francesco/aminds-target-images (the coordinator delivers it: A1.7 I-15).
# Usage: bash build_s2b_r0568.sh <commit> <out-dir> <deliver-dir>        (R0568_J = make jobs, default 3)
set -u
export LC_ALL=C   # GNU grep -a on the image bytes needs the C locale (a UTF-8 locale finds no banner: found by its first run)
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_s2b_r0568.sh <commit> <out-dir> <deliver-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
mkdir -p "${3:?usage}"; DEL="$(cd "$3" && pwd)"
case "${OUT}${DEL}" in *aminds-target-images*) echo "[FAIL] neither directory may be the delivery directory /home/francesco/aminds-target-images"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
DISK="spooky_town_fixed.adf"; NAME="r0568-s2b-usbhost"; KN="kernel8-r0568-s2b-usbhost"; LOG="r0568_s2b_usbhost.log"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/s2b_r0568.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_s2b_r0568.sh (R0568, A2) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir>
    local dd="${OUT}/$1"
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${NAME}" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${DISK}" -DAMINDS_USB_HOST=ON > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0568_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
sha() { sha256sum "$1" | cut -d' ' -f1; }
build s2b-1; build s2b-2
[ "${FAIL}" -eq 0 ] || { echo "R0568 S2b: FAIL (a build failed)"; exit 1; }
A="${OUT}/s2b-1"; B="${OUT}/s2b-2"
cmp "${A}/kernel8.img" "${B}/kernel8.img" && echo "  [PASS] the S2b image built twice is cmp-identical (kernel8.img $(stat -c %s "${A}/kernel8.img") B, sha256 $(sha "${A}/kernel8.img"))" || { echo "  [FAIL] the two builds differ"; FAIL=1; }
cmp "${A}/aminds_rpi4_boot.elf" "${B}/aminds_rpi4_boot.elf" && echo "  [PASS] the two ELFs are cmp-identical ($(sha "${A}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] the two ELFs differ"; FAIL=1; }
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON"; do grep -qF -- "${w}" "${A}.cfg.log" || { echo "  [FAIL] configure lacks '${w}'"; FAIL=1; }; done
bn="$(grep -aoE 'layout=default[ -~]*' "${A}/kernel8.img" | grep -m1 ' usb-host=on')"
case "${bn}" in *" flip-core=on flip-cut=on disk-menu=on usb-host=on disk=${DISK}") echo "  [PASS] the banner: ${bn}";; *) echo "  [FAIL] the banner: ${bn}"; FAIL=1;; esac
for w in "board-hash=on" "core0-probe=on" "usb-probe=on"; do grep -qa -- "${w}" "${A}/kernel8.img" && { echo "  [FAIL] ${w} in the S2b image"; FAIL=1; }; done
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" bash "${T}/tools/check_rpi4_boot_image.sh" "${A}/aminds_rpi4_boot.elf" "${A}/kernel8.img" > "${A}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${A}.bi.log"; then
    echo "  [PASS] tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${A}.bi.log") PASS)"
else echo "  [FAIL] tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${A}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
if RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_usb_worker.sh" --objs "${A}/CMakeFiles/aminds_rpi4_boot.dir" "${A}/aminds_rpi4_boot.elf" > "${A}.uw.log" 2>&1; then
    echo "  [PASS] tests/check_usb_worker.sh U1-U12 on the S2b ELF ($(grep -c '\[PASS\]' "${A}.uw.log") PASS)"
else echo "  [FAIL] tests/check_usb_worker.sh: $(grep '\[FAIL\]' "${A}.uw.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] || { echo "R0568 S2b: FAIL"; exit 1; }
# the delivery folder
F="${DEL}/${KN}"
[ -e "${F}" ] && rm -r "${F}"
mkdir -p "${F}"
cp "${A}/kernel8.img" "${F}/${KN}.img"
{
    echo "# R0568 seduta S2b (l'enumerazione USB sul core 3, corretta dall'emendamento A2): il kernel di questa cartella e' ${KN}.img (l'immagine di serie kernel8-r0569-shipped + -DAMINDS_USB_HOST=ON, Spooky Town nel drive: ${DISK}); salva la cattura della UART come ${LOG}. config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato."
    sed "s/^kernel=kernel8\.img$/kernel=${KN}.img/" "${T}/src/hal/rpi4/config.txt"
} > "${F}/config.txt"
[ "$(grep -c "^kernel=${KN}.img$" "${F}/config.txt")" = 1 ] && [ "$(diff <(tail -n +2 "${F}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
    && echo "  [PASS] config.txt: the tree's file with only kernel= changed (and the first comment line)" || { echo "  [FAIL] config.txt is not the tree's file with only kernel= changed"; FAIL=1; }
( cd "${F}" && sha256sum "${KN}.img" config.txt > SHA256SUMS )
cat "${F}/SHA256SUMS"
printf 'S2b %s %s %s %s %s\n' "${NAME}" "${DISK}" "$(stat -c %s "${F}/${KN}.img")" "$(sha "${F}/${KN}.img")" "$(sha "${A}/aminds_rpi4_boot.elf")" | tee "${OUT}/s2b_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0568 S2b: ALL CHECKS PASS" || echo "R0568 S2b: FAIL"
exit ${FAIL}
