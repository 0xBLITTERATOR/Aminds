#!/usr/bin/env bash
#
# build_images_r0575.sh - R0575's SITTING IMAGE (docs/gate3/run_sheet_r0575_it.txt: two boots, ONE kernel): F, the shipped image's configuration (the external drives and the menu on, the frame of ADR-0086 A5), name r0575-f,
# Wb13_1.adf. From a `git archive` of <commit> extracted outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM by name; built TWICE, kernel8.img and the ELF cmp-identical; check_rpi4_boot_image.sh run (its .bss bound
# included). Writes <out-dir>/kernel8-r0575-f/ with the image, its config.txt (src/hal/rpi4/config.txt with only kernel= changed, and the one-line comment first, as the delivered folders have it) and its SHA256SUMS - and NEVER the delivery directory.
# Usage: bash build_images_r0575.sh <commit> <out-dir>        (R0575_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_images_r0575.sh <commit> <out-dir>}"
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0575.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
# a CLONE at the commit, not an archive: the hash image's banner carries the build identity (the commit, clean), which tools/board_compare.sh checks against refexport_xd --version and refuses if dirty or unknown
T="${X}/t"; git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
echo "=== build_images_r0575.sh from ${CC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name> <extra cmake args...>
    local dd="${OUT}/build/$1" nm="$2"; shift 2
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0575_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
for k in f; do
    nm="r0575-${k}"; extra=""
    [ "${k}" = h ] && extra="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
    for n in 1 2; do build "${k}-${n}" "${nm}" ${extra}; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${a}/kernel8.img"), ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    grep -qF -- "R0572 ext drives: ON" "${a}.cfg.log" && grep -qaF " ext-drives=on " "${a}/kernel8.img" && grep -qaF "disk-menu=on" "${a}/kernel8.img" && grep -qaF "${nm}" "${a}/kernel8.img" && grep -qaF "disk=${WB13}" "${a}/kernel8.img" \
        && echo "  [PASS] ${nm}: ext-drives=on, disk-menu=on, disk=${WB13} in the image and the configure log" || { echo "  [FAIL] ${nm}: a witness is missing"; FAIL=1; }
    if [ "${k}" = h ]; then grep -qaF "board-hash=on" "${a}/kernel8.img" && echo "  [PASS] r0575-h: board-hash=on" || { echo "  [FAIL] r0575-h lacks board-hash=on"; FAIL=1; }
    else grep -qaF "board-hash=on" "${a}/kernel8.img" && { echo "  [FAIL] r0575-f carries board-hash=on"; FAIL=1; }; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || { echo "  [FAIL] r0575-f: configure lacks '${w}'"; FAIL=1; }; done; fi
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    f="${OUT}/kernel8-${nm}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${a}/kernel8.img" "${f}/kernel8-${nm}.img"
    { printf '# Immagine della seduta di R0575 (%s: F, il menu F12 con bordo e margine) del 2026-11-29 - il kernel di questa cartella e'"'"' kernel8-%s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "${nm}"
      sed "s/^kernel=.*/kernel=kernel8-${nm}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "kernel8-${nm}.img" config.txt > SHA256SUMS )
    echo "  ${nm}: $(stat -c %s "${f}/kernel8-${nm}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
