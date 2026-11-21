#!/usr/bin/env bash
#
# build_shipped_r0564.sh - the SHIPPED image of the R0564 freeze (2026-11-21): the F image (the shipped configuration: cores on, the flip on
# core 2, the cut, the disk menu on by default) on Workbench 1.3 (Wb13_1.adf). Derived from R0559's shipped recipe
# (releases/R0562_Core0_HAL/tests/target/build_shipped_r0559.sh, T-ID's "shipped recipe"): the same configure line, with the image name of
# the sat F images (r0564-f, build_r0564_images.sh), so that the shipped image differs from the sat F images (boots 1 and 4,
# kernel8-r0564-c1-f-spooky.img = kernel8-r0564-c4-f-spooky-menu.img, sha256 357b3311...) in one configure input only, the power-on
# diskette (his option text, 2026-11-21: "cambia solo il disco di accensione, Workbench 1.3, come per R0559").
#
# It builds, from ONE clean clone of <commit> outside every work tree:
#   1. the shipped image: name r0564-f, disk Wb13_1.adf;
#   2. the control: name r0564-f, disk spooky_town_fixed.adf, the sat F image's configure line; it must be byte-identical to the sat kernel
#      (SAT_SHA below), which proves that <commit>'s code is the code that was sat (R0559's method, stack4_f_named.txt item 5);
#   3. the configure comparison: the two build trees' CMakeCache.txt and every flags.make, with the build directory's own path and the
#      diskette's name each replaced by one token, must be equal (and must differ without the diskette's token).
#   4. (evidence) every function of the two ELFs compared normalised; only boot.S's hang may differ, by its __bss_start literal;
# Nothing is placed in /home/francesco/aminds-target-images/. No ROM or ADF byte is written to the output records.
# Usage: bash build_shipped_r0564.sh <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0564.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0564.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; NAME="r0564-f"
SAT_SHA="357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9"   # build_r0564_images.sh at 5833160e; boots 1 and 4 (r0564_images.txt)
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_img.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== build_shipped_r0564.sh (R0564) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> [options...]
    local dd="${OUT}/$1" n="$2"; shift 2
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    cmake --build "${dd}" -j"${R0564_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <dir> <name> <disk> <witness...>
    local dd="$1" n="$2" disk="$3" img="${OUT}/$1/kernel8.img" elf="${OUT}/$1/aminds_rpi4_boot.elf" ok=1 why="" w; shift 3
    for w in "$@"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    grep -qaF " disk-menu=on" "${img}" || { ok=0; why="${why} [no disk-menu=on]"; }
    grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] F ${dd}: configure '$*'; name ${n}; disk=${disk}; disk-menu=on" || { echo "  [FAIL] F ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] F ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${OUT}/${dd}.bi.log"))"
    else echo "  [FAIL] F ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
W=("R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON")
# 1. the shipped image
if build "build-shipped-wb13" "${NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${WB13}"; then
    check "build-shipped-wb13" "${NAME}" "${WB13}" "${W[@]}"; row SHIPPED "build-shipped-wb13" "${NAME}" "${WB13}"
fi
# 2. the control: the sat F image's configure line, from the same clone
if build "build-control-spooky" "${NAME}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SPOOKY}"; then
    check "build-control-spooky" "${NAME}" "${SPOOKY}" "${W[@]}"; row CONTROL "build-control-spooky" "${NAME}" "${SPOOKY}"
    got="$(sha256sum "${OUT}/build-control-spooky/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${SAT_SHA}" ] && echo "  [PASS] the control kernel8.img is byte-identical to the sat F image (sha256 ${SAT_SHA}): ${CC:0:12}'s code is the code sat at boots 1 and 4" \
        || { echo "  [FAIL] the control kernel8.img (sha256 ${got}) is not the sat F image (${SAT_SHA})"; FAIL=1; }
fi
# 3. the configure comparison: with the build directory's path and the power-on diskette's name each replaced by one token, the two build
#    trees' CMakeCache.txt and every flags.make are equal; without the diskette's token they differ (so the name is the one difference)
norm() { sed -e "s#${OUT}/$1#<BUILD>#g" -e "s#$3#<DISK>#g" "$2"; }
DIFF="${OUT}/shipped_vs_control_configure.diff"; : > "${DIFF}"
nf=0; nraw=0
for f in CMakeCache.txt $(cd "${OUT}/build-shipped-wb13" && find . -name flags.make | sort); do
    a="${OUT}/build-shipped-wb13/${f}"; b="${OUT}/build-control-spooky/${f}"
    [ -f "${b}" ] || { echo "missing in control: ${f}" >> "${DIFF}"; continue; }
    nf=$((nf+1))
    diff <(norm build-shipped-wb13 "${a}" "${WB13}") <(norm build-control-spooky "${b}" "${SPOOKY}") >> "${DIFF}"
    diff -q <(sed -e "s#${OUT}/build-shipped-wb13#<BUILD>#g" "${a}") <(sed -e "s#${OUT}/build-control-spooky#<BUILD>#g" "${b}") > /dev/null || nraw=$((nraw+1))
done
nc="$(cd "${OUT}/build-control-spooky" && find . -name flags.make | wc -l)"
if [ "${nf}" -gt 1 ] && [ "${nf}" -eq "$((nc+1))" ] && [ ! -s "${DIFF}" ] && [ "${nraw}" -gt 0 ]; then
    echo "  [PASS] configure comparison: CMakeCache.txt and $((nf-1)) flags.make files are equal once the diskette's name is one token; ${nraw} of them differ without it: the power-on diskette is the one configure difference"
else echo "  [FAIL] configure comparison: ${nf} files compared (control has ${nc} flags.make); $(wc -l < "${DIFF}") diff lines after the diskette token (${DIFF}); ${nraw} differ raw"; FAIL=1; fi
# 4. evidence: every function of the two ELFs, normalised (tests/host/image_compare.py, R0564's C-3 tool); a function that differs is
#    accepted only if it is boot.S's hang, whose literal pool holds __bss_start (the shorter diskette name moves .bss's start)
OD="${TCBIN}/aarch64-none-elf-objdump"; NMT="${TCBIN}/aarch64-none-elf-nm"
"${OD}" -d "${OUT}/build-control-spooky/aminds_rpi4_boot.elf" > "${X}/ct.lst" && "${OD}" -d "${OUT}/build-shipped-wb13/aminds_rpi4_boot.elf" > "${X}/sh.lst"
python3 -I "${T}/releases/R0564_Disk_Menu/tests/host/image_compare.py" "${X}/ct.lst" "${X}/sh.lst" shipped | sed 's/^image_compare: base vs/image_compare: control (sat F code) vs/' > "${OUT}/image_compare_shipped_vs_control.txt"
head -1 "${OUT}/image_compare_shipped_vs_control.txt" | sed 's/^/  [INFO] /'
others="$(sed -n '/^functions that differ/,/^only in base/p' "${OUT}/image_compare_shipped_vs_control.txt" | grep -E '^  [A-Za-z_]' | awk '{print $1}' | grep -v -x hang | wc -l)"
bc="$("${NMT}" "${OUT}/build-control-spooky/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"; bs="$("${NMT}" "${OUT}/build-shipped-wb13/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"
hd="$(diff <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/ct.lst") <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/sh.lst") | grep -E '^[<>]' | awk '{print $1, $3}' | tr '\n' ' ')"
if [ "${others}" -eq 0 ] && grep -q 'only in base: none' "${OUT}/image_compare_shipped_vs_control.txt" && grep -q 'only in shipped: none' "${OUT}/image_compare_shipped_vs_control.txt"; then
    echo "  [PASS] image comparison: no function but hang differs normalised; hang's differing words: ${hd:-none} (__bss_start control 0x${bc#00000000}, shipped 0x${bs#00000000})"
    echo "hang's differing words (control <, shipped >): ${hd:-none}; __bss_start control ${bc}, shipped ${bs}" >> "${OUT}/image_compare_shipped_vs_control.txt"
else echo "  [FAIL] image comparison: ${others} functions besides hang differ, or a function is in one image only"; FAIL=1; fi
echo "${ROWS}" > "${OUT}/shipped_r0564_image.txt"; cat "${OUT}/shipped_r0564_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0564 SHIPPED: ALL CHECKS PASS" || echo "R0564 SHIPPED: FAIL"
exit ${FAIL}
