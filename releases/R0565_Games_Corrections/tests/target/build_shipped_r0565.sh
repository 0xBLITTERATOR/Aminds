#!/usr/bin/env bash
#
# build_shipped_r0565.sh - the SHIPPED image of the R0565 freeze (2026-11-22), and the freeze's identity check (ADR-0026 A3, addendum
# D-A3.1 (A3.2) item 7: the c3 F image's identity, "again at the freeze, on the freeze commit and on the commit that lands on main", as
# R0563's D-A3.8 item 6). Derived from R0563's shipped recipe (releases/R0563_Eon_Interrupt_Sampling/tests/target/build_shipped_r0563.sh)
# and from R0565's image recipe (tests/target/build_r0565_images.sh, its t7c set): the same F configuration (cores on, the flip on core 2,
# the cut, the disk menu on by default) and the same configure line, with R0565's name r0565-f.
#
# R0563's recipe built three images because its sat research image carried a name of its own (r0563v2a-f) beside the release name. R0565's
# sat c3 image already carries the release name r0565-f, so the release-name control would be the c3 recipe again: two images here.
# It builds, from ONE clean clone of <commit> outside every work tree:
#   1. the c3 recipe (build_r0565_images.sh t7c's kernel8-r0565-c3-f-spooky: name r0565-f, disk spooky_town_fixed.adf); it must be
#      cmp-identical to the image sat at Gate 4 boot 3 (SAT_SHA below; and, when present, to the sat files themselves): boot 3's reading
#      (rule L held in all 79 windows) is then a reading of <commit>'s code. If it fails, nothing freezes on boot 3's reading;
#   2. the shipped image (name r0565-f, disk Wb13_1.adf): against 1 the configure comparison (CMakeCache.txt and every flags.make equal
#      once the diskette's name is one token, and different without it); every function compared normalised, only boot.S's hang may
#      differ (its __bss_start literal, the shorter diskette name), and every .bss object at the same address (nm without __bss_start).
#      It is compared with Gate 4's shipped build (GATE4_SHIPPED, d4010980's build_r0565_images.sh run of db70243a).
# Nothing is placed in /home/francesco/aminds-target-images/. No ROM or ADF byte is written to the output records.
# Usage: bash build_shipped_r0565.sh <commit> <out-dir>        (R0565_J = make jobs, default 2)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0565.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0565.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; NAME="r0565-f"
SAT_SHA="8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a"   # kernel8-r0565-c3-f-spooky.img, Gate 4 boot 3 (docs/gate4/sitting_notes.md)
SAT_FILES="${R0565_SAT_FILES:-/home/francesco/aminds-build/r0565-images-t7c/kernel8-r0565-c3-f-spooky/kernel8-r0565-c3-f-spooky.img /home/francesco/aminds-target-images/kernel8-r0565-c3-f-spooky/kernel8-r0565-c3-f-spooky.img}"
GATE4_SHIPPED="84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d"   # the shipped configuration at Gate 4 (db70243a; t7c_record.md section 7)
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_r0565.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== build_shipped_r0565.sh (R0565) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> <disk>
    local dd="${OUT}/$1"
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$2" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0565_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
check() {   # check <dir> <name> <disk>
    local dd="$1" n="$2" disk="$3" img="${OUT}/$1/kernel8.img" elf="${OUT}/$1/aminds_rpi4_boot.elf" ok=1 why="" w
    for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [no name]"; }
    grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [no disk=${disk}]"; }
    grep -qaF " disk-menu=on" "${img}" || { ok=0; why="${why} [no disk-menu=on]"; }
    grep -qa "board-hash=on" "${img}" && { ok=0; why="${why} [board-hash=on in an F image]"; }
    grep -qa "core0-probe=on" "${img}" && { ok=0; why="${why} [core0-probe=on in an F image]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] F ${dd}: the F configuration; name ${n}; disk=${disk}; disk-menu=on; no board-hash, no core0-probe" || { echo "  [FAIL] F ${dd}:${why}"; FAIL=1; }
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] F ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS; $(grep -m1 -o '\.bss is [0-9]* bytes (g_machine [0-9]*' "${OUT}/${dd}.bi.log"))"
    else echo "  [FAIL] F ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
OD="${TCBIN}/aarch64-none-elf-objdump"; NMT="${TCBIN}/aarch64-none-elf-nm"
# 1. the c3 recipe: THE IDENTITY CHECK
if build build-c3-spooky "${NAME}" "${SPOOKY}"; then
    check build-c3-spooky "${NAME}" "${SPOOKY}"; row C3 build-c3-spooky "${NAME}" "${SPOOKY}"
    got="$(sha256sum "${OUT}/build-c3-spooky/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${SAT_SHA}" ] && echo "  [PASS] IDENTITY: the c3 recipe's kernel8.img from ${CC:0:12} has the sat c3 sha256 ${SAT_SHA}" \
        || { echo "  [FAIL] IDENTITY: the c3 recipe's kernel8.img is ${got}, not the sat c3 ${SAT_SHA}: nothing freezes on boot 3's reading"; FAIL=1; }
    nsat=0
    for sf in ${SAT_FILES}; do
        [ -f "${sf}" ] || { echo "  [INFO] the sat file ${sf} is not present"; continue; }
        nsat=$((nsat+1))
        cmp "${OUT}/build-c3-spooky/kernel8.img" "${sf}" && echo "  [PASS] IDENTITY: cmp-identical to the sat file ${sf}" \
            || { echo "  [FAIL] IDENTITY: cmp differs from ${sf}"; FAIL=1; }
    done
    [ "${nsat}" -gt 0 ] || echo "  [INFO] no sat file is present; the identity rests on the sha256 above"
fi
# 2. the shipped image
if build build-shipped-wb13 "${NAME}" "${WB13}"; then
    check build-shipped-wb13 "${NAME}" "${WB13}"; row SHIPPED build-shipped-wb13 "${NAME}" "${WB13}"
    got="$(sha256sum "${OUT}/build-shipped-wb13/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${GATE4_SHIPPED}" ] && echo "  [PASS] the shipped kernel8.img equals Gate 4's shipped configuration (${GATE4_SHIPPED:0:16}..., db70243a)" \
        || echo "  [INFO] the shipped kernel8.img (${got:0:16}...) differs from Gate 4's ${GATE4_SHIPPED:0:16}...: to be explained"
fi
[ "${FAIL}" -eq 0 ] || { echo "R0565 SHIPPED: FAIL (a build failed or the identity does not hold)"; exit 1; }
for b in build-c3-spooky build-shipped-wb13; do
    "${OD}" -d "${OUT}/${b}/aminds_rpi4_boot.elf" > "${X}/${b}.lst"
    "${NMT}" "${OUT}/${b}/aminds_rpi4_boot.elf" | grep -E ' [bB] ' | sort > "${X}/${b}.bss"
    echo "  [INFO] sections ${b}: $("${OD}" -h "${OUT}/${b}/aminds_rpi4_boot.elf" | awk '$2 ~ /^\.(text|rodata|data|bss)$/ {printf "%s %s %s; ", $2, $4, $3}')"
done
# 3. the configure comparison, shipped vs c3
norm() { sed -e "s#${OUT}/$1#<BUILD>#g" -e "s#$3#<DISK>#g" "$2"; }
DIFF="${OUT}/shipped_vs_c3_configure.diff"; : > "${DIFF}"
nf=0; nraw=0
for f in CMakeCache.txt $(cd "${OUT}/build-shipped-wb13" && find . -name flags.make | sort); do
    a="${OUT}/build-shipped-wb13/${f}"; b="${OUT}/build-c3-spooky/${f}"
    [ -f "${b}" ] || { echo "missing in c3: ${f}" >> "${DIFF}"; continue; }
    nf=$((nf+1))
    diff <(norm build-shipped-wb13 "${a}" "${WB13}") <(norm build-c3-spooky "${b}" "${SPOOKY}") >> "${DIFF}"
    diff -q <(sed -e "s#${OUT}/build-shipped-wb13#<BUILD>#g" "${a}") <(sed -e "s#${OUT}/build-c3-spooky#<BUILD>#g" "${b}") > /dev/null || nraw=$((nraw+1))
done
nc="$(cd "${OUT}/build-c3-spooky" && find . -name flags.make | wc -l)"
if [ "${nf}" -gt 1 ] && [ "${nf}" -eq "$((nc+1))" ] && [ ! -s "${DIFF}" ] && [ "${nraw}" -gt 0 ]; then
    echo "  [PASS] configure comparison (shipped vs c3): CMakeCache.txt and $((nf-1)) flags.make files are equal once the diskette's name is one token; ${nraw} of them differ without it: the power-on diskette is the one configure difference"
else echo "  [FAIL] configure comparison: ${nf} files compared (c3 has ${nc} flags.make); $(wc -l < "${DIFF}") diff lines after the diskette token (${DIFF}); ${nraw} differ raw"; FAIL=1; fi
# 4. c3 -> shipped: only hang may differ, every .bss object at the same address
python3 -I "${T}/releases/R0564_Disk_Menu/tests/host/image_compare.py" "${X}/build-c3-spooky.lst" "${X}/build-shipped-wb13.lst" shipped > "${OUT}/image_compare_c3_vs_shipped.txt"
head -1 "${OUT}/image_compare_c3_vs_shipped.txt" | sed 's/^/  [INFO] /'
others="$(sed -n '/^functions that differ/,/^only in base/p' "${OUT}/image_compare_c3_vs_shipped.txt" | grep -E '^  [A-Za-z_]' | awk '{print $1}' | grep -v -x hang | wc -l)"
br="$("${NMT}" "${OUT}/build-c3-spooky/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"; bs="$("${NMT}" "${OUT}/build-shipped-wb13/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"
hd="$(diff <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/build-c3-spooky.lst") <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/build-shipped-wb13.lst") | grep -E '^[<>]' | awk '{print $1, $3}' | tr '\n' ' ')"
if [ "${others}" -eq 0 ] && grep -q 'only in base: none' "${OUT}/image_compare_c3_vs_shipped.txt" && grep -q 'only in shipped: none' "${OUT}/image_compare_c3_vs_shipped.txt"; then
    echo "  [PASS] c3 vs shipped: no function but hang differs normalised; hang's differing words: ${hd:-none} (__bss_start c3 0x${br#00000000}, shipped 0x${bs#00000000})"
    echo "hang's differing words (c3 <, shipped >): ${hd:-none}; __bss_start c3 ${br}, shipped ${bs}" >> "${OUT}/image_compare_c3_vs_shipped.txt"
else echo "  [FAIL] c3 vs shipped: ${others} functions besides hang differ, or a function is in one image only"; FAIL=1; fi
if cmp -s <(grep -v ' __bss_start$' "${X}/build-c3-spooky.bss") <(grep -v ' __bss_start$' "${X}/build-shipped-wb13.bss"); then
    echo "  [PASS] c3 vs shipped: every .bss object at the same address (nm without the linker label __bss_start); g_machine $(grep -E ' g_machine(\.lto_priv\.0)?$' "${X}/build-shipped-wb13.bss" | awk '{print $1, $3}')"
else echo "  [FAIL] c3 vs shipped: a .bss object moved"; FAIL=1; fi
echo "  [INFO] c3 vs shipped: cmp -l differing bytes: $(cmp -l "${OUT}/build-c3-spooky/kernel8.img" "${OUT}/build-shipped-wb13/kernel8.img" 2>/dev/null | wc -l) (sizes $(stat -c %s "${OUT}/build-c3-spooky/kernel8.img") / $(stat -c %s "${OUT}/build-shipped-wb13/kernel8.img"))"
echo "${ROWS}" > "${OUT}/shipped_r0565_image.txt"; cat "${OUT}/shipped_r0565_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0565 SHIPPED: ALL CHECKS PASS" || echo "R0565 SHIPPED: FAIL"
exit ${FAIL}
