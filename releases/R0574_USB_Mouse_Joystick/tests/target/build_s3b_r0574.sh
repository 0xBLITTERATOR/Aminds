#!/usr/bin/env bash
#
# build_s3b_r0574.sh - R0574 Gate 3 (spec usb_mouse_joystick.md MJ-16.2, MJ-3.7): THE TWO S3b IMAGES, build_s3a_r0573.sh taken over with the option added and the names moved. Recipe: a `git archive`
# of <commit> extracted outside every work tree, SOURCE_DATE_EPOCH fixed, the toolchain from ~/.local/opt, the ROM read in place, the diskette by name (spooky_town_fixed.adf, as S2b's).
#   boot 1  r0574-s3b-f = the shipped F configuration (cores on, the flip on core 2, the cut, the disk menu) + -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON (MJ-3.2: PTR needs KBD, which needs HOST); AMINDS_EXT_DRIVES takes its computed
#           default, which is OFF with the USB host (ADR-0091 A1.2): the banner has no ext-drives=on token (checked);
#   boot 2  r0574-s3b-p = the same + -DAMINDS_CORE0_PROBE=ON (R0568-6 is lifted for the keyboard, KB-3.3; MJ-3.3).
# Each is built TWICE into two build directories, the two kernel8.img and the two ELFs cmp-identical. Checks: the configure witnesses ("R0573 usb kbd: ON" "R0574 usb ptr: ON", "R0568 usb host: ON", "R0572 ext
# drives: OFF"), the banner (' usb-host=on usb-kbd=on usb-ptr=on', and core0-probe=on for p only; no ext-drives=on, board-hash, usb-probe), tools/check_rpi4_boot_image.sh and tests/check_usb_worker.sh
# on each. Delivery folders <deliver>/kernel8-r0574-s3b-f/ and -p/: kernel8-<name>.img, config.txt (the tree's src/hal/rpi4/config.txt with only kernel= changed and an Italian first comment
# line naming the image and the log), SHA256SUMS. <deliver> must not be /home/francesco/aminds-target-images (the coordinator delivers it).
# DEFAULTS FOR THE COORDINATOR: <out-dir> /home/francesco/aminds-build/r0574-images/out, <deliver-dir> /home/francesco/aminds-build/r0574-images/deliver. NOTHING is ever written to /home/francesco/aminds-target-images.
# NOT RUN at the time of writing (the code behind AMINDS_USB_PTR is written after this script: tests first).
# Usage: bash build_s3b_r0574.sh <commit> <out-dir> <deliver-dir>        (R0574_J = make jobs, default 3)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_s3b_r0574.sh <commit> <out-dir> <deliver-dir>}"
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
X="$(mktemp -d "${TMPDIR:-/tmp}/s3b_r0574.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_s3b_r0574.sh (R0574) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name> <extra cmake args...>
    local dd="${OUT}/$1" nm="$2"; shift 2
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${DISK}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON "$@" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0574_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
for k in f p; do
    NAME="r0574-s3b-${k}"; KN="kernel8-${NAME}"; LOG="r0574_s3b_${k}.log"; extra=""; [ "${k}" = p ] && extra="-DAMINDS_CORE0_PROBE=ON"
    build "${NAME}-1" "${NAME}" ${extra}; build "${NAME}-2" "${NAME}" ${extra}
    [ "${FAIL}" -eq 0 ] || { echo "R0574 S3b: FAIL (a build failed)"; exit 1; }
    A="${OUT}/${NAME}-1"; B="${OUT}/${NAME}-2"
    cmp "${A}/kernel8.img" "${B}/kernel8.img" && echo "  [PASS] ${NAME} built twice: kernel8.img cmp-identical ($(stat -c %s "${A}/kernel8.img") B, sha256 $(sha "${A}/kernel8.img"))" || { echo "  [FAIL] ${NAME}: the two kernel8.img differ"; FAIL=1; }
    cmp "${A}/aminds_rpi4_boot.elf" "${B}/aminds_rpi4_boot.elf" && echo "  [PASS] ${NAME}: the two ELFs cmp-identical ($(sha "${A}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${NAME}: the two ELFs differ"; FAIL=1; }
    for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0572 ext drives: OFF"; do
        grep -qF -- "${w}" "${A}.cfg.log" || { echo "  [FAIL] ${NAME}: configure lacks '${w}'"; FAIL=1; }; done
    [ "${k}" = p ] && { grep -qF "core0 probe" "${A}.cfg.log" || echo "  [INFO] ${NAME}: no 'core0 probe' witness line in the configure log (the banner is the witness)"; }
    bn="$(grep -aoE 'layout=default[ -~]*' "${A}/kernel8.img" | grep -m1 ' usb-host=on')"
    echo "  [INFO] ${NAME} banner: ${bn}"
    case "${bn}" in *" usb-host=on usb-kbd=on usb-ptr=on"*" disk=${DISK}") echo "  [PASS] ${NAME}: the banner carries ' usb-host=on usb-kbd=on usb-ptr=on' and disk=${DISK}";; *) echo "  [FAIL] ${NAME}: the banner lacks ' usb-host=on usb-kbd=on usb-ptr=on' ... disk=${DISK}"; FAIL=1;; esac
    case "${bn}" in *"ext-drives=on"*) echo "  [FAIL] ${NAME}: ext-drives=on in the banner"; FAIL=1;; *) echo "  [PASS] ${NAME}: no 'ext-drives=on' token (the drives are off with the USB host)";; esac
    p=0; case "${bn}" in *"core0-probe=on"*) p=1;; esac
    if [ "${k}" = p ]; then [ "${p}" = 1 ] && echo "  [PASS] ${NAME}: core0-probe=on in the banner" || { echo "  [FAIL] ${NAME}: no core0-probe=on"; FAIL=1; }
    else [ "${p}" = 0 ] && echo "  [PASS] ${NAME}: no core0-probe=on" || { echo "  [FAIL] ${NAME}: core0-probe=on in the F image"; FAIL=1; }; fi
    for w in "board-hash=on" "usb-probe=on"; do grep -qa -- "${w}" "${A}/kernel8.img" && { echo "  [FAIL] ${w} in ${NAME}"; FAIL=1; }; done
    grep -qaF "${NAME}" "${A}/kernel8.img" && echo "  [PASS] ${NAME}: the image carries its name" || { echo "  [FAIL] ${NAME}: name absent"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" bash "${T}/tools/check_rpi4_boot_image.sh" "${A}/aminds_rpi4_boot.elf" "${A}/kernel8.img" > "${A}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${A}.bi.log"; then
        echo "  [PASS] ${NAME}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${A}.bi.log") PASS)"
    else echo "  [FAIL] ${NAME}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${A}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if RPI4_TOOLCHAIN_BIN="${TCBIN}" bash "${T}/tests/check_usb_worker.sh" --objs "${A}/CMakeFiles/aminds_rpi4_boot.dir" "${A}/aminds_rpi4_boot.elf" > "${A}.uw.log" 2>&1; then
        echo "  [PASS] ${NAME}: tests/check_usb_worker.sh ($(grep -c '\[PASS\]' "${A}.uw.log") PASS)"
    else echo "  [FAIL] ${NAME}: tests/check_usb_worker.sh: $(grep '\[FAIL\]' "${A}.uw.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    [ "${FAIL}" -eq 0 ] || { echo "R0574 S3b: FAIL"; exit 1; }
    F="${DEL}/${KN}"; [ -e "${F}" ] && rm -r "${F}"; mkdir -p "${F}"
    cp "${A}/kernel8.img" "${F}/${KN}.img"
    { echo "# R0574 seduta S3b, avvio $([ "${k}" = f ] && echo 1 || echo 2) (il mouse e il joystick USB fino all'Amiga): il kernel di questa cartella e' ${KN}.img ($([ "${k}" = f ] && echo "l immagine di serie senza DF1-DF3 + host USB + tastiera USB + mouse e joystick USB (-DAMINDS_USB_PTR=ON)" || echo "la stessa con la sonda del core 0 (-DAMINDS_CORE0_PROBE=ON)"), Spooky Town nel drive: ${DISK}); salva la cattura della UART come ${LOG}. config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato."
      sed "s/^kernel=kernel8\.img$/kernel=${KN}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${F}/config.txt"
    [ "$(grep -c "^kernel=${KN}.img$" "${F}/config.txt")" = 1 ] && [ "$(diff <(tail -n +2 "${F}/config.txt") "${T}/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
        && echo "  [PASS] ${NAME}: config.txt is the tree's file with only kernel= changed (and the first comment line)" || { echo "  [FAIL] ${NAME}: config.txt is not the tree's file with only kernel= changed"; FAIL=1; }
    ( cd "${F}" && sha256sum "${KN}.img" config.txt > SHA256SUMS ); sed 's/^/  SHA256SUMS: /' "${F}/SHA256SUMS"
    printf 'S3a %s %s %s %s %s\n' "${NAME}" "${DISK}" "$(stat -c %s "${F}/${KN}.img")" "$(sha "${F}/${KN}.img")" "$(sha "${A}/aminds_rpi4_boot.elf")" | tee -a "${OUT}/s3b_images.txt"
done
[ "${FAIL}" -eq 0 ] && echo "R0574 S3b: ALL CHECKS PASS" || echo "R0574 S3b: FAIL"
exit ${FAIL}
