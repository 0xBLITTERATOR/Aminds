#!/usr/bin/env bash
#
# build_r0550_r0551_int_images.sh - THE INTEGRATED IMAGE of the joint visit (his R0551 Q7 (a): one visit, two image sets; set 2 = R0550 and R0551 built
# from one commit on the integration branch r0550-r0551-int). R0550's build_r0550_images.sh with the names changed and the machine check taken over the UNION
# of the two releases' declared files. From a COMMITTED CLEAN TREE (`git clone` at the commit, outside every work tree, never written to) in FRESH, NAMED build
# directories (the cache trap of ADR-0082 D2). Model in force: Sonnet 5.5. The Kickstart ROM is read in place by CMake (never copied); a diskette is a NAME in
# the image (the card holds it). Name of 13 characters (R0539's rule): r0551-bench-i.
#
#   I    r0551-bench-i  THE DEFAULT KICKSTART IMAGE with R0551's delayed load (src/machine, the Denise correction) and R0550's presented area (src/hal/rpi4):
#                       typed with nothing but the ROM, the name and the diskette (R0546 D8.5: flip core and cut ON by the computed default, cores ON; NO research
#                       option), per title                                                                                        build-int-<title>
#   (P4, the keyboard boot on the new image, is the State of the Art image; P5, the control, is R0549's kernel8-r0549-shipped.img, not built: its sha256 is
#   checked against the file in the delivery directory if it is there.)
# Checks, each a PASS/FAIL line: the MACHINE DIFF against R0549's freeze (827c2318) over src/machine include reference third_party tools golden: EXACTLY the
# declared union's machine part (R0551's seven files and, in golden/, its two regenerated Capricorn One files; R0550 declares none); the HAL DIFF over src/hal:
# EXACTLY R0550's four declared HAL files (declared_hal_files_r0550.txt; R0551 declares none); the configure witness ("R0546 flip: ON, cut: ON, cal: OFF",
# "R0542 cores: ON"), the banner (name, disk=), R0550's boot-line literals in the image (grep -a), tools/check_rpi4_boot_image.sh on every image. The sizes and
# sha256 go to <out-dir>/int_images.txt.
# Usage:  bash build_r0550_r0551_int_images.sh <commit> <out-dir>      (exit non-zero on a FAIL; AMINDS_KICKSTART_ROM and RPI4_TOOLCHAIN_BIN override)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0550_r0551_int_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0550_r0551_int_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
BASE="${INT_BASE:-827c2318}"     # main at R0549's freeze (R0551's FROZEN; da528858, the branch point of both, has the same machine, include, reference, tools and golden)
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/int_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== INT build_r0550_r0551_int_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
CHG="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/machine include reference third_party tools golden | LC_ALL=C sort | tr '\n' ' ')"
WANT="golden/capricorn_one/manifest.txt golden/capricorn_one/profile_host.txt include/aminds/am_denise.h reference/MANIFEST.sha256 reference/README.md reference/corrections/R0551_scroll_delayed_load.patch reference/include/aminds/am_chipset.h reference/src/machine/am_chipset.c src/machine/am_denise.c "
if [ "${CHG}" = "${WANT}" ]; then echo "  [PASS] the machine diff against R0549's freeze ${BASE}: exactly the declared union (R0551's seven files and its two regenerated golden files; R0550 declares none): ${CHG}"
else echo "  [FAIL] the machine diff against ${BASE} is '${CHG}', declared '${WANT}'"; FAIL=1; fi
HALCHG="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | LC_ALL=C sort | tr '\n' ' ')"
HALWANT="$(LC_ALL=C sort "${T}/releases/R0550_Presented_Area/tests/target/declared_hal_files_r0550.txt" | tr '\n' ' ')"
if [ "${HALCHG}" = "${HALWANT}" ]; then echo "  [PASS] the HAL diff against ${BASE}: exactly R0550's declared files (${HALCHG}); R0551 declares none"
else echo "  [FAIL] the HAL diff against ${BASE} is '${HALCHG}', declared '${HALWANT}'"; FAIL=1; fi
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
    for w in "[R0550] presented area: " "AHRM node006F: the standard window and " ", the standard window only): " "request was refused; " "the firmware granted virt_h=" "the firmware granted width="; do
        grep -qaF -- "${w}" "${img}" || { ok=0; why="${why} [no boot-line literal '${w}']"; }
    done
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}; the boot-line literals are in the image" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
for tk in sota capricorn wb13; do
    case "${tk}" in sota) disk="${SOTA}";; capricorn) disk="${CAPR}";; wb13) disk="${WB13}";; esac
    if build "build-int-${tk}" r0551-bench-i "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check I "build-int-${tk}" r0551-bench-i "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row I "build-int-${tk}" r0551-bench-i "${disk}"
    fi
done
CTRL=/home/francesco/aminds-target-images/kernel8-r0549-shipped.img
if [ -f "${CTRL}" ]; then
    want=2390fd8dd6268cc636d7c5849a006efd34071741bf781d79c90b5e67b6c4092f
    got="$(sha256sum "${CTRL}" | cut -d' ' -f1)"
    [ "${got}" = "${want}" ] && echo "  [PASS] C: the control kernel8-r0549-shipped.img has the recorded sha256 (${got:0:16}...)" || { echo "  [FAIL] C: the control's sha256 is ${got}, not ${want}"; FAIL=1; }
fi
printf '# Integrated (R0550 + R0551) board images from %s (build_r0550_r0551_int_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/int_images.txt"
cat "${OUT}/int_images.txt"
[ "${FAIL}" -eq 0 ] && echo "INTEGRATED IMAGES: ALL CHECKS PASS" || echo "INTEGRATED IMAGES: FAIL"
exit "${FAIL}"
