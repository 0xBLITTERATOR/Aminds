#!/usr/bin/env bash
#
# build_r0550_images.sh - R0550 (ADR-0058 Amendment A3, decisions of Francesco 2026-11-02; specs/presented_area.md 7) - THE IMAGES OF R0550's BOARD
# SITTING, from a COMMITTED CLEAN TREE (`git clone` at the commit, outside every work tree, never written to) in FRESH, NAMED build directories (the
# cache trap of ADR-0082 D2). Model in force: Sonnet 5.5. The Kickstart ROM is read in place by CMake (never copied); a diskette is a NAME in the image
# (the card holds it). Pattern: R0549's build_r0549_images.sh. Name of 13 characters: r0550-bench-p.
#
#   P    r0550-bench-p  THE DEFAULT KICKSTART IMAGE with R0550's presented area: typed with nothing but the ROM, the name and the diskette (R0546 D8.5:
#                       flip core and cut ON by the computed default, cores ON; NO research option), per title            build-r0550-p-<title>
#   (K = P for State of the Art; C = R0549's shipped image, not built: its sha256 is checked against SHA256SUMS if the file is given)
#   H images are not built for the sitting (Q6 (a)); the identity row (identity_objects.sh) builds them at Gate 4 only.
# Checks, each a PASS/FAIL line: the configure witness ("R0546 flip: ON, cut: ON, cal: OFF", "R0542 cores: ON"), the banner (name, disk=), the boot-line
# literals in the image (grep -a), tools/check_rpi4_boot_image.sh, and the machine diff against the base (src/machine, include, reference, third_party,
# tools, golden: EMPTY; with the optional third argument - a file listing R0551's declared machine files - exactly that list).
# The sizes and sha256 go to <out-dir>/r0550_images.txt.
# Usage:  bash build_r0550_images.sh <commit> <out-dir> [declared-machine-files]     (exit non-zero on a FAIL; AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN,
#         R0550_BASE override)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0550_images.sh <commit> <out-dir> [declared-machine-files]}"
mkdir -p "${2:?usage: build_r0550_images.sh <commit> <out-dir> [declared-machine-files]}"; OUT="$(cd "$2" && pwd)"
DECL="${3:-}"
BASE="${R0550_BASE:-da528858}"     # main at the branch point (R0549's freeze, ledger commit d153215b is its descendant)
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0550_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0550 build_r0550_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
CHG="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/machine include reference third_party tools golden | LC_ALL=C sort | tr '\n' ' ')"
if [ -z "${DECL}" ]; then WANT=""; else WANT="$(LC_ALL=C sort "${DECL}" | tr '\n' ' ')"; fi
if [ "${CHG}" = "${WANT}" ]; then echo "  [PASS] the machine diff against the base ${BASE}: ${WANT:+exactly the declared files (${CHG})}${WANT:-empty (src/machine, include, reference, third_party, tools, golden)}"
else echo "  [FAIL] the machine diff against ${BASE} is '${CHG}', declared '${WANT}'"; FAIL=1; fi
HALCHG="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | LC_ALL=C sort | tr '\n' ' ')"
echo "  [INFO] src/hal files changed against the base: ${HALCHG}"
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
    if build "build-r0550-p-${tk}" r0550-bench-p "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
        check P "build-r0550-p-${tk}" r0550-bench-p "${disk}" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
        row P "build-r0550-p-${tk}" r0550-bench-p "${disk}"
    fi
done
CTRL=/home/francesco/aminds-target-images/kernel8-r0549-shipped.img
if [ -f "${CTRL}" ]; then
    want=2390fd8dd6268cc636d7c5849a006efd34071741bf781d79c90b5e67b6c4092f
    got="$(sha256sum "${CTRL}" | cut -d' ' -f1)"
    [ "${got}" = "${want}" ] && echo "  [PASS] C: the control kernel8-r0549-shipped.img has the recorded sha256 (${got:0:16}...)" || { echo "  [FAIL] C: the control's sha256 is ${got}, not ${want}"; FAIL=1; }
fi
printf '# R0550 board images from %s (build_r0550_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0550_images.txt"
cat "${OUT}/r0550_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0550 IMAGES: ALL CHECKS PASS" || echo "R0550 IMAGES: FAIL"
exit "${FAIL}"
