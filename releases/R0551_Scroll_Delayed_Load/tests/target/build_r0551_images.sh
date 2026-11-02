#!/usr/bin/env bash
#
# build_r0551_images.sh - R0551 (ADR-0037 Amendment A1, RATIFIED by Francesco 2026-11-02; specs/scroll_delayed_load.md section 8, his Q6 (a):
# three F and two H images) - THE IMAGES OF R0551's OWN PART OF THE SITTING ("Parte R", the Denise correction alone, on today's presented
# area). R0549's build_r0549_images.sh with the names, the base and the declared files changed. From a COMMITTED CLEAN TREE (`git clone` at the commit, outside every work tree, never written to) in FRESH, NAMED build directories
# (the cache trap of ADR-0082 D2). The Kickstart ROM is read in place by CMake (never copied); a diskette is a NAME in the image (the card holds it).
# Names of equal length (R0539's rule, 13 characters): r0551-bench-f, r0551-bench-h.
#
#   F    r0551-bench-f  THE SHIPPED IMAGE: the default Kickstart image, typed with nothing but the ROM, the name and the diskette (R0546 D8.5: flip core
#                       and cut ON by the computed default, cores ON), per title                                        build-r0551-f-<title>
#   H    r0551-bench-h  R0544's hash-image options (-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON, VSYNC OFF), Capricorn One and Workbench 1.3:
#                       the board Oracle's coverage (ADR-0083 D2.4)                                                    build-r0551-h-<title>
#   cmp  build-r0551-cmp: refexport_new and oracle from the same commit (host, Release), for tools/board_compare_exit.sh; refexport_new --version
#                       must be the images' identity.
# Checks, each a PASS/FAIL line: the configure witness ("R0546 flip: ON, cut: ON, cal: OFF" with "R0542 cores: ON" for F; "R0546 flip: OFF" for H),
# the banner (name, disk=, board-hash=on id=<commit> on H), tools/check_rpi4_boot_image.sh on every image, and the machine diff against R0546's
# freeze (src/machine, include, reference changed only in R0551's declared files). The sizes and sha256 go to <out-dir>/r0551_images.txt.
# Usage:  bash build_r0551_images.sh <commit> <out-dir>      (exit non-zero on a FAIL; AMINDS_KICKSTART_ROM and RPI4_TOOLCHAIN_BIN override)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0551_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0551_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
FROZEN=827c2318      # main at R0549's freeze (the merge), the base of R0551's branch history for the shipped machine
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0551_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0551 build_r0551_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
CHG="$(git -C "${T}" diff --name-only "${FROZEN}" "${CC}" -- src include reference third_party tools | LC_ALL=C sort | tr '\n' ' ')"
WANT="include/aminds/am_denise.h reference/MANIFEST.sha256 reference/README.md reference/corrections/R0551_scroll_delayed_load.patch reference/include/aminds/am_chipset.h reference/src/machine/am_chipset.c src/machine/am_denise.c "
if [ "${CHG}" = "${WANT}" ]; then echo "  [PASS] the machine diff against R0549's freeze ${FROZEN}: exactly R0551's seven declared files (${CHG})"
else echo "  [FAIL] the machine diff against ${FROZEN} is not R0551's seven files: ${CHG}"; FAIL=1; fi
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j4 > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
for tk in sota capricorn wb13; do
    case "${tk}" in sota) disk="${SOTA}";; capricorn) disk="${CAPR}";; wb13) disk="${WB13}";; esac
    if build "build-r0551-f-${tk}" r0551-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check F "build-r0551-f-${tk}" r0551-bench-f "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row F "build-r0551-f-${tk}" r0551-bench-f "${disk}"
    fi
done
for tk in capricorn wb13; do
    case "${tk}" in capricorn) disk="${CAPR}";; wb13) disk="${WB13}";; esac
    if build "build-r0551-h-${tk}" r0551-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; then
        check H "build-r0551-h-${tk}" r0551-bench-h "${disk}" "R0546 flip: OFF"
        row H "build-r0551-h-${tk}" r0551-bench-h "${disk}"
    fi
done
D="${OUT}/build-r0551-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j4 --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0551-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0551-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0551 board images from %s (build_r0551_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0551_images.txt"
cat "${OUT}/r0551_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0551 IMAGES: ALL CHECKS PASS" || echo "R0551 IMAGES: FAIL"
exit "${FAIL}"
