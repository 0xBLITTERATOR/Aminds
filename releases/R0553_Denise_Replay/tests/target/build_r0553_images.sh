#!/usr/bin/env bash
#
# build_r0553_images.sh - R0553 (ADR-0042 Amendment A1, RATIFIED by Francesco 2026-11-08, "R0553 A1: ratifico"; A1.5 item 8) and R0554's
# probe (ADR-0058 Amendment A4, RATIFIED 2026-11-08, "0554 A4: ratifico; R3 a."; A4.5 item 7) - THE IMAGES OF THE ONE SITTING. R0551's
# build_r0551_images.sh with the names, the base, the declared files and the arms changed, R0552's K recipe (build_k_spooky.sh) added per
# title, and the probe image. From a COMMITTED CLEAN TREE (`git clone` at the commit, outside every work tree, never written to) in FRESH,
# NAMED build directories (the cache trap of ADR-0082 D2). The Kickstart ROM is read in place by CMake (never copied); a diskette is a NAME
# in the image (the card holds a COPY). Names of equal length (R0539's rule, 13 characters).
#
#   F    r0553-bench-f  THE SHIPPED IMAGE: ROM, name and diskette only (flip core and cut ON by the computed default, cores ON), per title:
#                       State of the Art, Capricorn One, Workbench 1.3 and Spooky Town                              build-r0553-f-<title>
#   H    r0553-bench-h  R0544's hash-image options (-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON, VSYNC OFF): Capricorn One, Workbench 1.3
#                       (the board Oracle's coverage, ADR-0083 D2.4) and Spooky Town (R0553's title)               build-r0553-h-<title>
#   K    r0553-bench-k  R0542's tripwire instrument as R0552 built it (-DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON, VSYNC OFF; the flip core
#                       computes OFF): Spooky Town and Capricorn One - D_1 and T_P after, against R0552 K1 and R0542 (c) build-r0553-k-<title>
#   P    r0554-probe-p  R0534's substrate probe (-DAMINDS_SUBSTRATE_PROBE=ON -DAMINDS_SMP=OFF, no ROM): R-PROBE-FWREV's re-probe after
#                       R0554's config.txt (his R3 (a))                                                            build-r0554-p
#   cmp  build-r0553-cmp: refexport_new and oracle from the same commit (host, Release), for tools/board_compare_exit.sh; refexport_new
#                       --version must be the images' identity.
# Checks, each a PASS/FAIL line: the configure witness, the banner (name, disk=, board-hash=on id=<commit> on H, cores-k=on on K),
# tools/check_rpi4_boot_image.sh on every image (its FP/SIMD scan included: A1.5 item 6), and the machine diff against main at R0553's
# branch point (src, include, reference, third_party, tools changed only in R0553's declared file). Sizes and sha256 go to
# <out-dir>/r0553_images.txt.
# Usage:  bash build_r0553_images.sh <commit> <out-dir>      (exit non-zero on a FAIL; AMINDS_KICKSTART_ROM and RPI4_TOOLCHAIN_BIN override)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0553_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0553_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
FROZEN=a32eb142      # main at R0553's Gate 3 branch point (R0551's shipped machine; the commits since its freeze are documents)
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0553_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0553 build_r0553_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
CHG="$(git -C "${T}" diff --name-only "${FROZEN}" "${CC}" -- src include reference third_party tools | LC_ALL=C sort | tr '\n' ' ')"
WANT="src/machine/am_denise.c "
if [ "${CHG}" = "${WANT}" ]; then echo "  [PASS] the machine diff against ${FROZEN}: exactly R0553's declared file (${CHG})"
else echo "  [FAIL] the machine diff against ${FROZEN} is not R0553's one file: ${CHG}"; FAIL=1; fi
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
    if [ "${disk}" != "(none)" ]; then grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }; fi
    if [ "${k}" = H ]; then grep -qaF "board-hash=on id=${CC}" "${img}" || { ok=0; why="${why} [no board-hash=on id=${CC:0:12}]"; }; fi
    if [ "${k}" = K ]; then grep -qa " cores-k=on" "${img}" || { ok=0; why="${why} [no cores-k=on]"; }; fi
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}$([ "${k}" = H ] && echo "; board-hash=on id=${CC:0:12}")" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
disk_of() { case "$1" in sota) echo "${SOTA}";; capricorn) echo "${CAPR}";; wb13) echo "${WB13}";; spooky) echo "${SPOOKY}";; esac; }
for tk in sota capricorn wb13 spooky; do
    disk="$(disk_of "${tk}")"
    if build "build-r0553-f-${tk}" r0553-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check F "build-r0553-f-${tk}" r0553-bench-f "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row F "build-r0553-f-${tk}" r0553-bench-f "${disk}"
    fi
done
for tk in capricorn wb13 spooky; do
    disk="$(disk_of "${tk}")"
    if build "build-r0553-h-${tk}" r0553-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; then
        check H "build-r0553-h-${tk}" r0553-bench-h "${disk}" "R0546 flip: OFF"
        row H "build-r0553-h-${tk}" r0553-bench-h "${disk}"
    fi
done
for tk in spooky capricorn; do
    disk="$(disk_of "${tk}")"
    if build "build-r0553-k-${tk}" r0553-bench-k "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON; then
        check K "build-r0553-k-${tk}" r0553-bench-k "${disk}" "R0542 cores: ON, K: ON" "R0546 flip: OFF"
        row K "build-r0553-k-${tk}" r0553-bench-k "${disk}"
    fi
done
if build "build-r0554-p" r0554-probe-p -DAMINDS_SUBSTRATE_PROBE=ON -DAMINDS_SMP=OFF; then
    check P "build-r0554-p" r0554-probe-p "(none)" "R0534 substrate probe: ON"
    row P "build-r0554-p" r0554-probe-p "(none)"
fi
D="${OUT}/build-r0553-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j4 --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0553-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0553-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0553 (and R0554 probe) board images from %s (build_r0553_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0553_images.txt"
cat "${OUT}/r0553_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0553 IMAGES: ALL CHECKS PASS" || echo "R0553 IMAGES: FAIL"
exit "${FAIL}"
