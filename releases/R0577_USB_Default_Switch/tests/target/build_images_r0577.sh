#!/usr/bin/env bash
#
# build_images_r0577.sh - R0577 T-DELIVER (ADR-0090 Amendment A6, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-6.1, DS-6.2,
# DS-6.5, DS-8.7, AT-4, AT-8; derived from releases/R0575_Menu_Frame/tests/target/build_images_r0575.sh and R0572's build_images_r0572.sh, which it does not edit): THE THREE IMAGES OF ONE COMMIT.
#   r0577-f  the default configure (the pair: the four USB options and the drives ON), DF0 name Wb13_1.adf           boot 1's image AND the shipped image's bytes        folder deliver/kernel8-r0577-f/
#   r0577-h  H+U (DS-5.1: -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON and the four USB options), DF0 name Wb13_Shell_R0573.adf   boot 2's image; never shipped   folder deliver/kernel8-r0577-h/
#   r0575-f  -DAMINDS_USB_HOST=OFF (the RP2040 image, DS-4.1), DF0 name Wb13_1.adf                                     T-RP's build: compared with kernel8-r0575-shipped.img, NO folder (DS-6.2, C-9)
# From a CLONE at <commit> (not an archive: the hash image's banner carries the build identity, the commit, clean, which tools/board_compare.sh checks against refexport_xd --version), extracted outside every
# work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM by name; each image built TWICE, kernel8.img and the ELF cmp-identical; tools/check_rpi4_boot_image.sh on each; the configure witnesses and the
# banner tokens; the RP2040 build cmp against the delivered kernel8-r0575-shipped.img (read only). Also builds refexport_xd, refexport_new and oracle from the same clone into <out-dir>/host-<commit8>
# (the sitting's comparison tools: the same id as r0577-h). Writes <out-dir>/deliver/kernel8-r0577-{f,h}/ (the image, its config.txt = src/hal/rpi4/config.txt with only kernel= changed and a one-line Italian
# comment first, its SHA256SUMS) and keeps the build directories (<out-dir>/build/<image>-<n>/, the ELFs T-RP and T-HU-ELF read). NEVER the delivery directory /home/francesco/aminds-target-images.
# Usage: bash build_images_r0577.sh <commit> <out-dir>        (R0577_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_images_r0577.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
SHIPPED_SHA="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (R0575's freeze; the RP2040 image, DS-4.1)
SHIPPED_FILE="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0577.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${T}" status --porcelain)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
echo "=== build_images_r0577.sh from ${CC}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
build() {   # build <dir> <name> <disk> <extra cmake args...>
    local dd="${OUT}/build/$1" nm="$2" dk="$3"; shift 3
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${dk}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0577_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
for k in f h rp; do
    case "${k}" in
        f)  nm="r0577-f"; dk="Wb13_1.adf"; extra="";;
        h)  nm="r0577-h"; dk="Wb13_Shell_R0573.adf"; extra="${H}";;
        rp) nm="r0575-f"; dk="Wb13_1.adf"; extra="-DAMINDS_USB_HOST=OFF";;
    esac
    # shellcheck disable=SC2086
    for n in 1 2; do build "${k}-${n}" "${nm}" "${dk}" ${extra}; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"; img="${a}/kernel8.img"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"   # the LONGEST occurrence: the image holds partial copies of the string too
    echo "  [INFO] ${nm} banner: ${ban}"
    case "${k}" in
        f)  ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            printf '%s' "${ban}" | grep -qF " smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_1.adf" || ok=0
            grep -qaF "board-hash=on" "${img}" && ok=0
            grep -qaF "r0577-f" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0577-f: the pair - the four USB witnesses, the drives, the flip core with the cut, the cores, the menu; banner '... flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_1.adf'; no board-hash" \
                || { echo "  [FAIL] r0577-f: a witness is missing or wrong"; FAIL=1; };;
        h)  ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0572 ext drives: ON" "R0546 flip: OFF" "R0542 cores: ON" "R0522 board hash image: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
            printf '%s' "${ban}" | grep -qF " smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_Shell_R0573.adf" || ok=0
            printf '%s' "${ban}" | grep -qF " flip-core=on" && ok=0
            grep -qaF "board-hash=on id=" "${img}" || grep -qaF "board-hash=on" "${img}" || ok=0
            grep -qaF "${CC}" "${img}" || ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0577-h: H+U - the four USB witnesses, the drives, the cores, the board hash, NO flip core; banner '... smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_Shell_R0573.adf'; the build identity ${CC:0:12} in the image" \
                || { echo "  [FAIL] r0577-h: a witness is missing or wrong"; FAIL=1; };;
        rp) ok=1; for w in "R0568 usb host" "R0573 usb kbd" "R0574 usb ptr" "R0576 usb pad"; do grep -qF -- "${w}" "${a}.cfg.log" && ok=0; done
            grep -qaF " usb-" "${img}" && ok=0
            [ "${ok}" = 1 ] && echo "  [PASS] r0575-f: no USB configure witness, no usb- banner token" || { echo "  [FAIL] r0575-f: a USB witness or token is present"; FAIL=1; }
            if [ "$(sha "${img}")" = "${SHIPPED_SHA}" ]; then echo "  [PASS] r0575-f (the RP2040 image): sha256 ${SHIPPED_SHA} = kernel8-r0575-shipped.img's"
            else echo "  [FAIL] r0575-f (the RP2040 image): sha256 $(sha "${img}") is NOT kernel8-r0575-shipped.img's ${SHIPPED_SHA}: STOP, the question returns to him (D2 a)"; FAIL=1; fi
            if [ -f "${SHIPPED_FILE}" ]; then
                if cmp -s "${img}" "${SHIPPED_FILE}"; then echo "  [PASS] r0575-f is cmp-identical to ${SHIPPED_FILE} (read only)"
                else echo "  [FAIL] r0575-f differs from ${SHIPPED_FILE} in $(cmp -l "${img}" "${SHIPPED_FILE}" 2>/dev/null | wc -l) byte(s) (sizes $(stat -c %s "${img}") / $(stat -c %s "${SHIPPED_FILE}"))"; FAIL=1; fi
            else echo "  [FAIL] ${SHIPPED_FILE} is not present"; FAIL=1; fi;;
    esac
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    [ "${k}" = rp ] && continue
    f="${OUT}/deliver/kernel8-${nm}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${img}" "${f}/kernel8-${nm}.img"
    case "${k}" in
        f) what="avvio 1: l'immagine di serie nuova, la coppia USB e drive DF1-DF3; gli stessi byte diventano l'immagine di serie al congelamento";;
        h) what="avvio 2: l'immagine hash con USB per l'Oracolo, senza il core dei fotogrammi; mai un'immagine di serie";;
    esac
    { printf '# Immagine della seduta S3 di R0577 (%s: %s) - il kernel di questa cartella e'"'"' kernel8-%s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "${what}" "${nm}"
      sed "s/^kernel=.*/kernel=kernel8-${nm}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "kernel8-${nm}.img" config.txt > SHA256SUMS )
    echo "  ${nm}: $(stat -c %s "${f}/kernel8-${nm}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
HB="${OUT}/host-${CC:0:8}"; [ -e "${HB}" ] && rm -r "${HB}"
if cmake -B "${HB}" -S "${T}" > "${OUT}/host-build.cfg.log" 2>&1 && nice -n 19 cmake --build "${HB}" -j"${R0577_J:-3}" --target refexport_xd refexport_new oracle > "${OUT}/host-build.log" 2>&1; then
    idx="$("${HB}/refexport_xd" --version 2>&1 | head -1)"; idn="$("${HB}/refexport_new" --version 2>&1 | head -1)"
    echo "  [INFO] host tools built from ${CC:0:12} into ${HB}: refexport_xd --version: ${idx}; refexport_new --version: ${idn}"
    echo "${idx}" | grep -qF "${CC}" && echo "${idn}" | grep -qF "${CC}" && echo "  [PASS] refexport_xd and refexport_new --version carry the image's id ${CC:0:12}" || { echo "  [FAIL] the host tools' --version does not carry ${CC}"; FAIL=1; }
else echo "  [FAIL] the host tools did not build (${OUT}/host-build.log)"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
