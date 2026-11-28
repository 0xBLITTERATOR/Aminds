#!/usr/bin/env bash
#
# build_shipped_r0572.sh - the SHIPPED image of the R0572 freeze (2026-11-28; ADR-0086 Amendment A3, ADR-0091 Amendment A1: the F12 menu's tabs F1-F4, the
# drive lights, the external drives ON in the shipped image), and the freeze's identity check. Derived from R0569's recipe
# (releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, untouched): the same F configuration (cores on, the flip on core 2, the cut, the disk
# menu on by default) and the same configure line, with NO flag for the external drives: AMINDS_EXT_DRIVES takes its computed default, ON for this configuration
# (ADR-0091 A1.2), which is what the sitting's F image (kernel8-r0572-f, boots 1 and 3) was built with. No board-hash, core0-probe or usb-probe option.
#
# The image's name is r0572-f (the repository's convention: the shipped F image carries the release's own name, as r0569-f did) and the shipped diskette is
# Wb13_1.adf: exactly the sitting's F recipe (build_images_r0572.sh, k=f). Since no file under src/, include/ or tools/ changed after the sitting's code commit
# 4aae81fe, the shipped bytes ARE the sat bytes: CONTROL = the sat F image, sha256 SAT_F below (read in place; also by cmp against the sitting's folder when present).
# A second build with another name of the same length (r0571-f) is the NAME CHECK: it differs from the shipped one only inside the name's digits.
#
# What it builds, from a `git archive` of <commit> extracted outside every work tree, with SOURCE_DATE_EPOCH fixed:
#   1. SHIPPED  (name r0572-f, Wb13_1.adf), built TWICE, the two kernel8.img (and ELFs) cmp-identical (reproducibility);
#   2. CONTROL: the shipped sha256 equals SAT_F, the F image of the sitting (boots 1 and 3), and cmp-identical to its file when it is still on disk;
#   3. NAMECHECK (name r0571-f): differs from the shipped only in the name's digits, same size;
#   4. the configuration read from the configure log and the image (ext-drives=on, disk-menu=on, no board-hash/core0-probe/usb-probe);
#   5. tools/check_rpi4_boot_image.sh on the shipped ELF and image.
# Usage: bash build_shipped_r0572.sh <commit> <out-dir>        (R0572_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0572.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0572.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"; NAME="r0572-f"; CNAME="r0571-f"
SAT_F="6366562ab379e8d233d4ca8259139b478c8351963e902bde1976bb0bf70e8edd"   # the sitting's F kernel8.img (docs/gate3_record.txt section 10; run sheet)
SAT_FILES="/home/francesco/aminds-build/r0572-images/kernel8-r0572-f/kernel8-r0572-f.img /home/francesco/aminds-target-images/kernel8-r0572-f/kernel8-r0572-f.img"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_r0572f.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_shipped_r0572.sh (R0572) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> <disk>
    local dd="${OUT}/$1"
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$2" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0572_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
sha() { sha256sum "$1" | cut -d' ' -f1; }
for b in shipped-1 shipped-2; do build "${b}" "${NAME}" "${WB13}"; done
build namecheck "${CNAME}" "${WB13}"
[ "${FAIL}" -eq 0 ] || { echo "R0572 SHIPPED: FAIL (a build failed)"; exit 1; }
S1="${OUT}/shipped-1/kernel8.img"; S2="${OUT}/shipped-2/kernel8.img"; CT="${OUT}/namecheck/kernel8.img"
# the F configuration with the external drives (the computed default), read from the configure log and the image
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON" "R0572 ext drives: ON"; do grep -qF -- "${w}" "${OUT}/shipped-1.cfg.log" || { echo "  [FAIL] configure lacks '${w}'"; FAIL=1; }; done
grep -qaF -- "${NAME}" "${S1}" && grep -qaF "disk=${WB13}" "${S1}" && grep -qaF " disk-menu=on" "${S1}" && grep -qaF " ext-drives=on " "${S1}" || { echo "  [FAIL] the image lacks its name, disk, disk-menu=on or ext-drives=on"; FAIL=1; }
for w in "board-hash=on" "core0-probe=on" "usb-probe=on" "usb-host=on"; do grep -qa -- "${w}" "${S1}" && { echo "  [FAIL] ${w} in the shipped image"; FAIL=1; }; done
[ "${FAIL}" -eq 0 ] && echo "  [PASS] the F configuration with the external drives (flip, cut, cores, disk menu, ext-drives=on); name ${NAME}; disk=${WB13}; no board-hash, core0-probe, usb-probe or usb-host"
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${OUT}/shipped-1/aminds_rpi4_boot.elf" "${S1}" > "${OUT}/shipped-1.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/shipped-1.bi.log"; then
    echo "  [PASS] tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/shipped-1.bi.log") PASS)"
else echo "  [FAIL] tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/shipped-1.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
# 1. reproducibility
cmp "${S1}" "${S2}" && echo "  [PASS] the shipped image built twice is cmp-identical (kernel8.img $(sha "${S1}"))" || { echo "  [FAIL] the two shipped builds differ"; FAIL=1; }
cmp "${OUT}/shipped-1/aminds_rpi4_boot.elf" "${OUT}/shipped-2/aminds_rpi4_boot.elf" && echo "  [PASS] the two ELFs are cmp-identical ($(sha "${OUT}/shipped-1/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] the two ELFs differ"; FAIL=1; }
# 2. control: the sitting's F image
got="$(sha "${S1}")"
[ "${got}" = "${SAT_F}" ] && echo "  [PASS] CONTROL: the shipped image equals the sitting's F image (${SAT_F}): what boots 1 and 3 read is what ships" \
    || { echo "  [FAIL] CONTROL: the shipped image is ${got}, not the sitting's F ${SAT_F}"; FAIL=1; }
for sf in ${SAT_FILES}; do [ -f "${sf}" ] && { cmp "${S1}" "${sf}" && echo "  [PASS] CONTROL: cmp-identical to ${sf}" || { echo "  [FAIL] CONTROL: cmp differs from ${sf}"; FAIL=1; }; }; done
# 3. name check: another name of the same length changes only the name's digits
nd="$(cmp -l "${S1}" "${CT}" | wc -l)"; sz1="$(stat -c %s "${S1}")"; sz2="$(stat -c %s "${CT}")"
echo "  [INFO] shipped vs name check (${CNAME}): sizes ${sz1} / ${sz2}, differing bytes ${nd}: $(cmp -l "${S1}" "${CT}" | awk '{printf "%d(%s>%s) ", $1, $2, $3}')"
if [ "${sz1}" = "${sz2}" ] && [ "${nd}" -le 16 ] && [ "${nd}" -gt 0 ]; then
    ok=1; for off in $(cmp -l "${S1}" "${CT}" | awk '{print $1-1}'); do
        a="$(dd if="${S1}" bs=1 skip=$((off>20?off-20:0)) count=40 2>/dev/null | tr -c '[:print:]' '.')"
        echo "${a}" | grep -qF "r057" || ok=0; done
    [ "${ok}" -eq 1 ] && echo "  [PASS] shipped vs name check: only the image name's digits differ (${nd} bytes, same size): the name moves no code or layout" || { echo "  [FAIL] a differing byte lies outside the name"; FAIL=1; }
else echo "  [FAIL] shipped vs name check: sizes ${sz1}/${sz2}, ${nd} differing bytes"; FAIL=1; fi
printf 'SHIPPED %s %s %s %s %s\n' "${NAME}" "${WB13}" "$(stat -c %s "${S1}")" "$(sha "${S1}")" "$(sha "${OUT}/shipped-1/aminds_rpi4_boot.elf")" > "${OUT}/shipped_r0572_image.txt"; cat "${OUT}/shipped_r0572_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0572 SHIPPED: ALL CHECKS PASS" || echo "R0572 SHIPPED: FAIL"
exit ${FAIL}
