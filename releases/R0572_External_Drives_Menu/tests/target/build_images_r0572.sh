#!/usr/bin/env bash
#
# build_images_r0572.sh - R0572's SITTING IMAGES (docs/gate1/sitting_plan.txt: four boots, two kernels): F (boots 1 and 3: the shipped image's configuration with the external drives,
# name r0572-f, Wb13_1.adf) and H (boots 2 and 4: the board-hash image with the drives, name r0572-h, Wb13_1.adf). From a `git archive` of <commit> extracted outside every work tree,
# SOURCE_DATE_EPOCH fixed, the Kickstart ROM by name (a clone, so the build identity of H is the commit); also builds refexport_xd, refexport_new and oracle from the same clone into <out-dir>/host-build (the sitting's comparison tools, same id); EACH BUILT TWICE in a fresh, named build directory (the computed default is cached by CMake: spec 9.1) and the two kernel8.img
# and the two ELFs cmp-identical. Writes <out-dir>/kernel8-r0572-f/ and <out-dir>/kernel8-r0572-h/, each with its image, its config.txt (src/hal/rpi4/config.txt with only kernel=
# changed, and the one-line comment first, as the delivered folders have it) and its SHA256SUMS - and NEVER the delivery directory.
# Usage: bash build_images_r0572.sh <commit> <out-dir>        (R0572_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_images_r0572.sh <commit> <out-dir>}"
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
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0572.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
# a CLONE at the commit, not an archive: the hash image's banner carries the build identity (the commit, clean), which tools/board_compare.sh checks against refexport_xd --version and refuses if dirty or unknown
T="${X}/t"; git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
echo "=== build_images_r0572.sh from ${CC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <dir> <name> <extra cmake args...>
    local dd="${OUT}/build/$1" nm="$2"; shift 2
    [ -e "${dd}" ] && rm -r "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0572_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
for k in f h; do
    nm="r0572-${k}"; extra=""
    [ "${k}" = h ] && extra="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
    for n in 1 2; do build "${k}-${n}" "${nm}" ${extra}; done
    [ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
    a="${OUT}/build/${k}-1"; b="${OUT}/build/${k}-2"
    cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${a}/aminds_rpi4_boot.elf" "${b}/aminds_rpi4_boot.elf" \
        && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${a}/kernel8.img"), ELF $(sha "${a}/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
    grep -qF -- "R0572 ext drives: ON" "${a}.cfg.log" && grep -qaF " ext-drives=on " "${a}/kernel8.img" && grep -qaF "disk-menu=on" "${a}/kernel8.img" && grep -qaF "${nm}" "${a}/kernel8.img" && grep -qaF "disk=${WB13}" "${a}/kernel8.img" \
        && echo "  [PASS] ${nm}: ext-drives=on, disk-menu=on, disk=${WB13} in the image and the configure log" || { echo "  [FAIL] ${nm}: a witness is missing"; FAIL=1; }
    if [ "${k}" = h ]; then grep -qaF "board-hash=on" "${a}/kernel8.img" && echo "  [PASS] r0572-h: board-hash=on" || { echo "  [FAIL] r0572-h lacks board-hash=on"; FAIL=1; }
    else grep -qaF "board-hash=on" "${a}/kernel8.img" && { echo "  [FAIL] r0572-f carries board-hash=on"; FAIL=1; }; for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || { echo "  [FAIL] r0572-f: configure lacks '${w}'"; FAIL=1; }; done; fi
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${a}/aminds_rpi4_boot.elf" "${a}/kernel8.img" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
        echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS)"
    else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    f="${OUT}/kernel8-${nm}"; [ -e "${f}" ] && rm -r "${f}"; mkdir -p "${f}"
    cp "${a}/kernel8.img" "${f}/kernel8-${nm}.img"
    { printf '# Immagine della seduta di R0572 (%s: %s) del 2026-11-25 - il kernel di questa cartella e'"'"' kernel8-%s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "$([ "${k}" = f ] && echo 'F, le schede F1-F4 e la spia dei drive' || echo 'H, hash di scheda, con i drive')" "${nm}"
      sed "s/^kernel=.*/kernel=kernel8-${nm}.img/" "${T}/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
    ( cd "${f}" && sha256sum "kernel8-${nm}.img" config.txt > SHA256SUMS )
    echo "  ${nm}: $(stat -c %s "${f}/kernel8-${nm}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
done
HB="${OUT}/host-build"; [ -e "${HB}" ] && rm -r "${HB}"
if cmake -B "${HB}" -S "${T}" > "${OUT}/host-build.cfg.log" 2>&1 && nice -n 19 cmake --build "${HB}" -j"${R0572_J:-3}" --target refexport_xd refexport_new oracle > "${OUT}/host-build.log" 2>&1; then
    idx="$("${HB}/refexport_xd" --version 2>&1 | head -1)"; echo "  [INFO] host tools built from ${CC:0:12}: refexport_xd --version: ${idx}"
    grep -qaF "id=${CC}" "${OUT}/kernel8-r0572-h/kernel8-r0572-h.img" && echo "  [PASS] the H image's banner id is the commit ${CC:0:12}, clean (id=${CC})" || { echo "  [FAIL] the H image's banner id is not the clean commit ${CC}"; FAIL=1; }
    echo "${idx}" | grep -qF "${CC}" && echo "  [PASS] refexport_xd --version carries the same id" || { echo "  [FAIL] refexport_xd --version does not carry ${CC}"; FAIL=1; }
else echo "  [FAIL] the host tools did not build (${OUT}/host-build.log)"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
