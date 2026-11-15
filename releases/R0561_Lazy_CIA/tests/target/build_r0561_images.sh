#!/usr/bin/env bash
#
# build_r0561_images.sh - R0561 Gate 3 (ADR-0022 Amendment A1, RATIFIED by Francesco 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a").
# GATE 3 EVIDENCE ONLY, NOT A SITTING'S IMAGE: by his Q1 a no image of R0561 goes on the board until he has seen the numbers of R0559's sitting
# and decides; the visit's image (3) is R0559 + R0562 A + R0561 STACKED and is built at integration, not here. This script builds, from a
# COMMIT in a clean clone outside every work tree, with aarch64-none-elf-gcc (the toolchain file's absolute path), the two images the brief
# names - K, the shipped Kickstart image (the Kickstart ROM, every option at its default: the substrate, Denise on core 1, the flip on core 2,
# the cut; no diskette), and D, the default image (no option at all) - runs tools/check_rpi4_boot_image.sh on each, and reports the board
# compiler's sizeof(am_chipset_t), sizeof(am_machine_t) (OFF and AM_CORES) and the tail offsets, measured by _Static_assert probes compiled
# with the board's flags (A1 D7.5 (v): measured, never predicted). R0559's build_r0559_images.sh (read, copied, adapted) is the shape.
# The Kickstart ROM is read in place (AMINDS_KICKSTART_ROM); nothing is placed in /home/francesco/aminds-target-images/ and nothing is sat.
# Usage: bash build_r0561_images.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0561_images.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_r0561_images.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0561_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== R0561 build_r0561_images.sh from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0561_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <arm> <dir> <name> <disk> <witness...>
    local k="$1" dd="$2" n="$3" disk="$4" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf" ok=1 why="" w; shift 4
    for w in "$@"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    if [ -n "${disk}" ]; then grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }; fi
    grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in a shipped image]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '$*'; name ${n}; disk=${disk}" || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${OUT}/${dd}.bi.log"))"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
# K: the shipped Kickstart image (ROM, defaults)
if build "build-r0561-k-shipped" r0561-g3-k "-DAMINDS_KICKSTART_ROM=${ROM}"; then
    check K "build-r0561-k-shipped" r0561-g3-k "" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON"
    row K "build-r0561-k-shipped" r0561-g3-k ""
fi
# D: the default image (no option)
if build "build-r0561-d-default" r0561-g3-d; then
    check D "build-r0561-d-default" r0561-g3-d ""
    row D "build-r0561-d-default" r0561-g3-d ""
fi
# the board compiler's sizes, by _Static_assert probes compiled with the board's flags (OFF and AM_CORES)
for cfg in off cores; do
    def=""; [ "${cfg}" = cores ] && def="-DAM_CORES=1"
    for want in "sizeof(am_chipset_t) == 576" "sizeof(am_machine_t) == $([ "${cfg}" = cores ] && echo 5060736 || echo 1486048)" \
                "offsetof(am_chipset_t, aud_lazy_debt) == 560" "offsetof(am_chipset_t, cia_lazy_debt) == 568" "offsetof(am_chipset_t, cia_lazy_left) == 572"; do
        printf '#include <stddef.h>\n#include "aminds/am_machine.h"\n_Static_assert(%s, "probe");\n' "${want}" > "${X}/probe.c"
        if aarch64-none-elf-gcc -std=c17 -O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -mgeneral-regs-only ${def} -I"${T}/include" -c "${X}/probe.c" -o "${X}/probe.o" 2> "${X}/probe.err"; then
            echo "  [PASS] board compiler (${cfg}): ${want}"
        else echo "  [FAIL] board compiler (${cfg}): ${want} does not hold: $(grep -m1 error "${X}/probe.err")"; FAIL=1; fi
    done
done
D="${OUT}/build-r0561-cmp"; rm -rf "${D}"
cmake -S "${T}" -B "${D}" -DCMAKE_BUILD_TYPE=Release > "${D}.cfg.log" 2>&1 && cmake --build "${D}" -j"${R0561_J:-3}" --target refexport_new oracle > "${D}.build.log" 2>&1 \
    || { echo "  [FAIL] the comparison tools did not build"; FAIL=1; }
XID="$("${D}/refexport_new" --version 2>/dev/null | sed -n 's/^refexport id=//p')"
[ "${XID}" = "${CC}" ] && echo "  [PASS] build-r0561-cmp: refexport_new --version is ${XID:0:12}..., the images' identity" || { echo "  [FAIL] build-r0561-cmp: refexport_new --version is '${XID}', not ${CC}"; FAIL=1; }
printf '# R0561 Gate 3 board images (EVIDENCE ONLY, not a sitting image) from %s (build_r0561_images.sh): arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s' "${CC}" "${ROWS}" > "${OUT}/r0561_images.txt"
cat "${OUT}/r0561_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0561 IMAGES: ALL CHECKS PASS" || echo "R0561 IMAGES: FAIL"
exit "${FAIL}"
