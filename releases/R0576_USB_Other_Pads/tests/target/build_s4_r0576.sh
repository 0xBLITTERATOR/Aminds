#!/usr/bin/env bash
#
# build_s4_r0576.sh - R0576 Gate 3 (specs/usb_other_pads.md OP-18.2; docs/gate1/sitting_plan.txt: ONE boot, ONE image): builds THE sitting image, a release-local adaptation of
# releases/R0574_USB_Mouse_Joystick/tests/target/build_s3b_r0574.sh (not edited), from a `git archive` of <commit> outside every work tree: kernel8-r0576-f = the shipped configuration with the
# USB host, the keyboard, the mouse and the joystick and every standard joystick (-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON; the drives off: a deny term
# of the USB host), Spooky Town in the drive (spooky_town_fixed.adf), image name r0576-f, the capture to be saved as r0576_s4_f.log. Built TWICE, kernel8.img and ELF cmp-identical; the configure
# witnesses; the banner; check_rpi4_boot_image.sh and check_usb_worker.sh; config.txt = the tree's src/hal/rpi4/config.txt with only kernel= changed (and one first comment line); SHA256SUMS.
# Nothing is written to /home/francesco/aminds-target-images (the coordinator delivers).
# Usage: bash build_s4_r0576.sh <commit> <out-dir> <deliver-dir>       (R0576_J = make jobs, default 3)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_s4_r0576.sh <commit> <out-dir> <deliver-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
mkdir -p "${3:?usage}"; DEL="$(cd "$3" && pwd)"
case "${OUT}${DEL}" in *aminds-target-images*) echo "[FAIL] neither directory may be the delivery directory /home/francesco/aminds-target-images"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
DISK="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/s4_r0576.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_s4_r0576.sh (R0576) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name>
    local dd="${OUT}/$1" nm="$2"
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${DISK}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0576_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
NAME="r0576-f"; KN="kernel8-${NAME}"; LOG="r0576_s4_f.log"
build "${NAME}-1" "${NAME}"; build "${NAME}-2" "${NAME}"
[ "${FAIL}" -eq 0 ] || { echo "R0576 S4: FAIL (a build failed)"; exit 1; }
A="${OUT}/${NAME}-1"; B="${OUT}/${NAME}-2"
cmp "${A}/kernel8.img" "${B}/kernel8.img" && echo "  [PASS] ${NAME} built twice: kernel8.img cmp-identical ($(stat -c %s "${A}/kernel8.img") B, sha256 $(sha "${A}/kernel8.img"))" || { echo "  [FAIL] ${NAME}: the two kernel8.img differ"; FAIL=1; }
cmp "${A}/aminds_rpi4_boot.elf" "${B}/aminds_rpi4_boot.elf" && echo "  [PASS] ${NAME}: the two ELFs cmp-identical ($(sha "${A}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${NAME}: the two ELFs differ"; FAIL=1; }
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0572 ext drives: OFF"; do
    grep -qF -- "${w}" "${A}.cfg.log" && echo "  [PASS] ${NAME}: configure witness '${w}'" || { echo "  [FAIL] ${NAME}: configure lacks '${w}'"; FAIL=1; }; done
bn="$(grep -aoE 'layout=default[ -~]*' "${A}/kernel8.img" | grep -m1 ' usb-host=on')"
echo "  [INFO] ${NAME} banner: ${bn}"
case "${bn}" in *" usb-host=on usb-kbd=on usb-ptr=on usb-pad=on disk=${DISK}") echo "  [PASS] ${NAME}: the banner carries ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on' and disk=${DISK}";; *) echo "  [FAIL] ${NAME}: the banner lacks ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ... disk=${DISK}'"; FAIL=1;; esac
case "${bn}" in *"ext-drives=on"*) echo "  [FAIL] ${NAME}: ext-drives=on in the banner"; FAIL=1;; *) echo "  [PASS] ${NAME}: no 'ext-drives=on' token (the drives are off with the USB host)";; esac
case "${bn}" in *"core0-probe=on"*) echo "  [FAIL] ${NAME}: core0-probe=on in the banner"; FAIL=1;; *) echo "  [PASS] ${NAME}: no core0-probe=on (one image, no probe boot: OP-18.2)";; esac
for w in "board-hash=on" "usb-probe=on"; do grep -qa -- "${w}" "${A}/kernel8.img" && { echo "  [FAIL] ${w} in ${NAME}"; FAIL=1; }; done
grep -qaF "${NAME}" "${A}/kernel8.img" && echo "  [PASS] ${NAME}: the image carries its name" || { echo "  [FAIL] ${NAME}: name absent"; FAIL=1; }
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" bash "${T}/tools/check_rpi4_boot_image.sh" "${A}/aminds_rpi4_boot.elf" "${A}/kernel8.img" > "${A}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${A}.bi.log"; then
    echo "  [PASS] ${NAME}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${A}.bi.log") PASS)"
else echo "  [FAIL] ${NAME}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${A}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
if RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_usb_worker.sh" --objs "${A}/CMakeFiles/aminds_rpi4_boot.dir" "${A}/aminds_rpi4_boot.elf" > "${A}.uw.log" 2>&1; then
    echo "  [PASS] ${NAME}: tests/check_usb_worker.sh ($(grep -c '\[PASS\]' "${A}.uw.log") PASS: U1-U12, K1-K8 with ADR-0090 A5's lists, X1-X3)"
else echo "  [FAIL] ${NAME}: tests/check_usb_worker.sh: $(grep '\[FAIL\]' "${A}.uw.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] || { echo "R0576 S4: FAIL"; exit 1; }
F="${DEL}/${KN}"; [ -e "${F}" ] && rm -r "${F}"; mkdir -p "${F}"
cp "${A}/kernel8.img" "${F}/${KN}.img"
{ echo "# R0576 seduta S4, avvio unico (ogni joystick USB standard; il Competition Pro sulla sua strada con nome): il kernel di questa cartella e' ${KN}.img (l immagine di serie senza DF1-DF3 + host USB + tastiera USB + mouse e joystick USB + la lettura dei joystick (-DAMINDS_USB_PAD=ON), Spooky Town nel drive: ${DISK}); salva la cattura della UART come ${LOG}. config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato."
  sed "s/^kernel=kernel8\.img$/kernel=${KN}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${F}/config.txt"
[ "$(grep -c "^kernel=${KN}.img$" "${F}/config.txt")" = 1 ] && [ "$(diff <(tail -n +2 "${F}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
    && echo "  [PASS] ${NAME}: config.txt is the tree's file with only kernel= changed (and the first comment line)" || { echo "  [FAIL] ${NAME}: config.txt is not the tree's file with only kernel= changed"; FAIL=1; }
( cd "${F}" && sha256sum "${KN}.img" config.txt > SHA256SUMS ); sed 's/^/  SHA256SUMS: /' "${F}/SHA256SUMS"
printf 'S4 %s %s %s %s %s\n' "${NAME}" "${DISK}" "$(stat -c %s "${F}/${KN}.img")" "$(sha "${F}/${KN}.img")" "$(sha "${A}/aminds_rpi4_boot.elf")" | tee -a "${OUT}/s4_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0576 S4: ALL CHECKS PASS" || echo "R0576 S4: FAIL"
exit ${FAIL}
