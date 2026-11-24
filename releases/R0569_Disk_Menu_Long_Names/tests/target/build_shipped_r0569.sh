#!/usr/bin/env bash
#
# build_shipped_r0569.sh - the SHIPPED image of the R0569 freeze (2026-11-23; ADR-0086 Amendment A2, the Disk Menu's long names), and the
# freeze's identity check. Derived from R0565's recipe (releases/R0565_Games_Corrections/tests/target/build_shipped_r0565.sh): the same F
# configuration (cores on, the flip on core 2, the cut, the disk menu on by default) and the same configure line; the shipped diskette is
# Wb13_1.adf and the image's name is r0569-f.
#
# What it builds, from a `git archive` of <commit> extracted outside every work tree, with SOURCE_DATE_EPOCH fixed:
#   1. SHIPPED  (name r0569-f, Wb13_1.adf), built TWICE, the two kernel8.img cmp-identical (reproducibility);
#   2. CONTROL  (name r0565-f, Wb13_1.adf), the F recipe the stacked sitting tree used (its name, same length as r0569-f): its kernel8.img
#      must equal STACK_F, the F image of the stacked tree R0567 + R0569 (branch stack-r0567-r0569, a867917f), whose probe sibling was
#      sat on 2026-11-23 (R0569 AT-7); R0567's AT-2 says R0567's F is cmp-identical to the shipped image, so R0569 alone must equal it;
#   3. SHIPPED vs CONTROL: cmp -l lists only the name's digits (the two names differ in four characters at most, no length change).
#   4. tools/check_rpi4_boot_image.sh on the shipped ELF and image.
# Usage: bash build_shipped_r0569.sh <commit> <out-dir>        (R0569_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0569.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0569.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
WB13="Wb13_1.adf"; NAME="r0569-f"; CNAME="r0565-f"
STACK_F="b01d846d676605e2fe65b6cfbe3cb05a2a9f0bd78d8c7db4a7439527454e90df"   # the stacked tree's F kernel8.img (stack_s1_r0569.txt)
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_r0569.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"; mkdir -p "${T}"; git -C "${REPO}" archive "${CC}" | tar -x -C "${T}" || { echo "[FAIL] cannot archive ${CC}"; exit 2; }
echo "=== build_shipped_r0569.sh (R0569) from ${CC:0:12} (a git archive outside every work tree); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> <disk>
    local dd="${OUT}/$1"
    [ -e "${dd}" ] && rm -r "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$2" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0569_J:-3}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
sha() { sha256sum "$1" | cut -d' ' -f1; }
for b in shipped-1 shipped-2; do build "${b}" "${NAME}" "${WB13}"; done
build control "${CNAME}" "${WB13}"
[ "${FAIL}" -eq 0 ] || { echo "R0569 SHIPPED: FAIL (a build failed)"; exit 1; }
S1="${OUT}/shipped-1/kernel8.img"; S2="${OUT}/shipped-2/kernel8.img"; CT="${OUT}/control/kernel8.img"
# the F configuration, read from the configure log and the image
for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${OUT}/shipped-1.cfg.log" || { echo "  [FAIL] configure lacks '${w}'"; FAIL=1; }; done
grep -qaF -- "${NAME}" "${S1}" && grep -qaF "disk=${WB13}" "${S1}" && grep -qaF " disk-menu=on" "${S1}" || { echo "  [FAIL] the image lacks its name, disk or disk-menu=on"; FAIL=1; }
for w in "board-hash=on" "core0-probe=on" "usb-probe=on"; do grep -qa -- "${w}" "${S1}" && { echo "  [FAIL] ${w} in the shipped image"; FAIL=1; }; done
[ "${FAIL}" -eq 0 ] && echo "  [PASS] the F configuration (flip, cut, cores, disk menu on); name ${NAME}; disk=${WB13}; no board-hash, core0-probe or usb-probe"
if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${OUT}/shipped-1/aminds_rpi4_boot.elf" "${S1}" > "${OUT}/shipped-1.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/shipped-1.bi.log"; then
    echo "  [PASS] tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/shipped-1.bi.log") PASS)"
else echo "  [FAIL] tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/shipped-1.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
# 1. reproducibility
cmp "${S1}" "${S2}" && echo "  [PASS] the shipped image built twice is cmp-identical (kernel8.img $(sha "${S1}"))" || { echo "  [FAIL] the two shipped builds differ"; FAIL=1; }
cmp "${OUT}/shipped-1/aminds_rpi4_boot.elf" "${OUT}/shipped-2/aminds_rpi4_boot.elf" && echo "  [PASS] the two ELFs are cmp-identical ($(sha "${OUT}/shipped-1/aminds_rpi4_boot.elf"))" || { echo "  [FAIL] the two ELFs differ"; FAIL=1; }
# 2. control against the stacked tree's F
got="$(sha "${CT}")"
[ "${got}" = "${STACK_F}" ] && echo "  [PASS] CONTROL: the r0565-f recipe from ${CC:0:12} equals the stacked tree's F image (${STACK_F})" \
    || { echo "  [FAIL] CONTROL: the r0565-f recipe gives ${got}, not the stacked F ${STACK_F}"; FAIL=1; }
for sf in /home/francesco/aminds-build/stack-s1/build-F/kernel8.img; do [ -f "${sf}" ] && { cmp "${CT}" "${sf}" && echo "  [PASS] CONTROL: cmp-identical to ${sf}" || { echo "  [FAIL] CONTROL: cmp differs from ${sf}"; FAIL=1; }; }; done
# 3. shipped vs control: the name only
nd="$(cmp -l "${S1}" "${CT}" | wc -l)"; sz1="$(stat -c %s "${S1}")"; sz2="$(stat -c %s "${CT}")"
echo "  [INFO] shipped vs control: sizes ${sz1} / ${sz2}, differing bytes ${nd}: $(cmp -l "${S1}" "${CT}" | awk '{printf "%d(%s>%s) ", $1, $2, $3}')"
if [ "${sz1}" = "${sz2}" ] && [ "${nd}" -le 16 ] && [ "${nd}" -gt 0 ]; then
    # every differing byte lies inside an occurrence of the name
    ok=1; for off in $(cmp -l "${S1}" "${CT}" | awk '{print $1-1}'); do
        a="$(dd if="${S1}" bs=1 skip=$((off>20?off-20:0)) count=40 2>/dev/null | tr -c '[:print:]' '.')"
        echo "${a}" | grep -qF "r056" || ok=0; done
    [ "${ok}" -eq 1 ] && echo "  [PASS] shipped vs control: only the image name's digits differ (${nd} bytes, same size)" || { echo "  [FAIL] a differing byte lies outside the name"; FAIL=1; }
else echo "  [FAIL] shipped vs control: sizes ${sz1}/${sz2}, ${nd} differing bytes"; FAIL=1; fi
printf 'SHIPPED %s %s %s %s %s\n' "${NAME}" "${WB13}" "$(stat -c %s "${S1}")" "$(sha "${S1}")" "$(sha "${OUT}/shipped-1/aminds_rpi4_boot.elf")" > "${OUT}/shipped_r0569_image.txt"; cat "${OUT}/shipped_r0569_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0569 SHIPPED: ALL CHECKS PASS" || echo "R0569 SHIPPED: FAIL"
exit ${FAIL}
