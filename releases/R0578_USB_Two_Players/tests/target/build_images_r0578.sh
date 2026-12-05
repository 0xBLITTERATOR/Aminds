#!/usr/bin/env bash
#
# build_images_r0578.sh - R0578 T-DELIVER (ADR-0090 Amendment A7, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.5, section 13;
# derived from releases/R0577_USB_Default_Switch/tests/target/build_images_r0577.sh, which it does not edit): THE THREE IMAGES OF ONE COMMIT.
#   r0578-f  the default configure (the shipped configuration: the five USB options and the drives ON), DF0 name Wb13_1.adf     the sitting S5's image       folder deliver/kernel8-r0578-f/
#   r0577-f  -DAMINDS_USB_PAD2=OFF (R0577's shipped image, TP-3.5 (b)), DF0 name Wb13_1.adf      compared with kernel8-r0577-shipped.img, NO folder
#   r0575-f  -DAMINDS_USB_HOST=OFF (the RP2040 image, TP-3.5 (a)), DF0 name Wb13_1.adf           compared with kernel8-r0575-shipped.img, NO folder
# From a CLONE at <commit>, extracted outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM by name; each image built TWICE, kernel8.img and the ELF cmp-identical;
# tools/check_rpi4_boot_image.sh on each; the configure witnesses and the banner tokens; the two identity builds cmp against the delivered shipped files (read only). No hash image, no host
# tools (S5 has no Oracle boot). Writes <out-dir>/deliver/kernel8-r0578-f/ (the image, its config.txt = src/hal/rpi4/config.txt with only kernel= changed and a one-line Italian comment first,
# its SHA256SUMS) and keeps the build directories (<out-dir>/build/<image>-<n>/). NEVER the delivery directory /home/francesco/aminds-target-images.
# Usage: bash build_images_r0578.sh <commit> <out-dir>        (R0578_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_images_r0578.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
SHA75="854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817"   # kernel8-r0575-shipped.img (R0575's freeze; the RP2040 image, TP-3.5 (a))
FILE75="/home/francesco/aminds-target-images/kernel8-r0575-shipped/kernel8-r0575-shipped.img"   # read only
SHA77="9fb6c8220b4bba52c073c33cac28517813e341dfcc6ccc5ad626354ab589e8bf"   # kernel8-r0577-shipped.img (R0577's freeze; the shipped image, TP-3.5 (b))
FILE77="/home/francesco/aminds-target-images/kernel8-r0577-shipped/kernel8-r0577-shipped.img"   # read only
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0578.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${T}" status --porcelain)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
echo "=== build_images_r0578.sh from ${CC}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name> <disk> <extra cmake args...>
    local dd="${OUT}/build/$1" nm="$2" dk="$3"; shift 3
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${dk}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0578_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
same() {   # same <name> <img> <sha> <file>
    if [ "$(sha "$2")" = "$3" ]; then echo "  [PASS] $1: sha256 $3 = $(basename "$4")'s"; else echo "  [FAIL] $1: sha256 $(sha "$2") is NOT $(basename "$4")'s $3"; FAIL=1; fi
    if [ -f "$4" ]; then
        if cmp -s "$2" "$4"; then echo "  [PASS] $1 is cmp-identical to $4 (read only)"
        else echo "  [FAIL] $1 differs from $4 in $(cmp -l "$2" "$4" 2>/dev/null | wc -l) byte(s) (sizes $(stat -c %s "$2") / $(stat -c %s "$4"))"; FAIL=1; fi
    else echo "  [FAIL] $4 is not present"; FAIL=1; fi
}
for k in f p77 rp; do
    case "${k}" in
        f)   nm="r0578-f"; dk="Wb13_1.adf"; extra="";;
        p77) nm="r0577-f"; dk="Wb13_1.adf"; extra="-DAMINDS_USB_PAD2=OFF";;
        rp)  nm="r0575-f"; dk="Wb13_1.adf"; extra="-DAMINDS_USB_HOST=OFF";;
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
        f)   ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
             printf '%s' "${ban}" | grep -qF " smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf" || ok=0
             grep -qaF "board-hash=on" "${img}" && ok=0
             grep -qaF "r0578-f" "${img}" || ok=0
             [ "${ok}" = 1 ] && echo "  [PASS] r0578-f: the shipped configuration with player 2 - the five USB witnesses, the drives, the flip core with the cut, the cores, the menu; banner '... usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf'; no board-hash" \
                 || { echo "  [FAIL] r0578-f: a witness is missing or wrong"; FAIL=1; };;
        p77) ok=1; grep -qF -- "R0578 usb pad2" "${a}.cfg.log" && ok=0; grep -qaF " usb-pad2=" "${img}" && ok=0
             [ "${ok}" = 1 ] && echo "  [PASS] r0577-f: no pad2 configure witness, no usb-pad2 banner token" || { echo "  [FAIL] r0577-f: a pad2 witness or token is present"; FAIL=1; }
             same r0577-f "${img}" "${SHA77}" "${FILE77}";;
        rp)  ok=1; for w in "R0568 usb host" "R0573 usb kbd" "R0574 usb ptr" "R0576 usb pad" "R0578 usb pad2"; do grep -qF -- "${w}" "${a}.cfg.log" && ok=0; done
             grep -qaF " usb-" "${img}" && ok=0
             [ "${ok}" = 1 ] && echo "  [PASS] r0575-f: no USB configure witness, no usb- banner token" || { echo "  [FAIL] r0575-f: a USB witness or token is present"; FAIL=1; }
             same r0575-f "${img}" "${SHA75}" "${FILE75}";;
    esac
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    [ "${k}" = f ] || continue
    f="${OUT}/deliver/kernel8-${nm}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${img}" "${f}/kernel8-${nm}.img"
    { printf '# Immagine della seduta S5 di R0578 (%s: l'"'"'immagine di serie con il codice dei due giocatori, un avvio) - il kernel di questa cartella e'"'"' kernel8-%s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "${nm}"
      sed "s/^kernel=.*/kernel=kernel8-${nm}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "kernel8-${nm}.img" config.txt > SHA256SUMS )
    echo "  ${nm}: $(stat -c %s "${f}/kernel8-${nm}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
