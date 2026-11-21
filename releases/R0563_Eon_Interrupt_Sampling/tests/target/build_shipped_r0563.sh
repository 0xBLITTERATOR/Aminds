#!/usr/bin/env bash
#
# build_shipped_r0563.sh - the SHIPPED image of the R0563 freeze (2026-11-21), and the freeze's identity check (ADR-0023 A3, addendum
# D-A3.8 item 6: "THE IDENTITY CHECK, MANDATORY at the Gate 3 commit and again at the freeze commit", and on the commit that actually lands
# on main). Derived from R0564's shipped recipe (releases/R0564_Disk_Menu/tests/target/build_shipped_r0564.sh) and from Gate 3's identity
# script (gate3_d_a3_8_record.md section 9; evidence/d_a3_8_gate3_identity.txt): the same F configuration (cores on, the flip on core 2,
# the cut, the disk menu on by default) and the same configure line, with R0563's release name.
#
# It builds, from ONE clean clone of <commit> outside every work tree:
#   1. the research recipe's image (build_r0563_v2a_image.sh's configuration and name: r0563v2a-f, disk spooky_town_fixed.adf); it must be
#      cmp-identical to the image sat at boot x1 (SAT_SHA below; and, when present, to the sat file itself): x1's reading (rule L held in
#      all 76 windows) is then a reading of <commit>'s code. If it fails, nothing freezes on x1's reading (the addendum's item 6);
#   2. the release-name control (name r0563a3-f, disk spooky_town_fixed.adf): only the name differs from 1, so image_compare.py must find
#      every function identical normalised;
#   3. the shipped image (name r0563a3-f, disk Wb13_1.adf): against 2 the configure comparison (CMakeCache.txt and every flags.make equal
#      once the diskette's name is one token, and different without it); against 1 every function compared normalised, only boot.S's hang
#      may differ (its __bss_start literal, the shorter diskette name), and every .bss object at the same address (nm without __bss_start).
# Nothing is placed in /home/francesco/aminds-target-images/. No ROM or ADF byte is written to the output records.
# Usage: bash build_shipped_r0563.sh <commit> <out-dir>        (R0563_J = make jobs, default 2)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_shipped_r0563.sh <commit> <out-dir>}"
mkdir -p "${2:?usage: build_shipped_r0563.sh <commit> <out-dir>}"; OUT="$(cd "$2" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
WB13="Wb13_1.adf"; SPOOKY="spooky_town_fixed.adf"; NAME="r0563a3-f"; RNAME="r0563v2a-f"
SAT_SHA="3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1"   # kernel8-r0563-x1-f-spooky-v2a.img, boot x1 (docs/gate3_a3/sitting_notes.md)
SAT_FILE="${R0563_SAT_FILE:-/home/francesco/aminds-target-images/kernel8-r0563-x1-f-spooky-v2a/kernel8-r0563-x1-f-spooky-v2a.img}"
GATE3_SHIPPED="93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831"   # the shipped configuration at Gate 3 (38164c11)
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/shipped_r0563.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/t" && git -C "${X}/t" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${X}/t" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone is not clean"; exit 2; }
T="${X}/t"
echo "=== build_shipped_r0563.sh (R0563) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT}; $(aarch64-none-elf-gcc --version | head -1) ==="
build() {   # build <dir> <name> <disk>
    local dd="${OUT}/$1"
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$2" \
        "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=$3" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $1"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0563_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $1: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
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
# 1. the research recipe's image: THE IDENTITY CHECK
if build build-research-spooky "${RNAME}" "${SPOOKY}"; then
    check build-research-spooky "${RNAME}" "${SPOOKY}"; row RESEARCH build-research-spooky "${RNAME}" "${SPOOKY}"
    got="$(sha256sum "${OUT}/build-research-spooky/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${SAT_SHA}" ] && echo "  [PASS] IDENTITY: the research recipe's kernel8.img from ${CC:0:12} has the sat x1 sha256 ${SAT_SHA}" \
        || { echo "  [FAIL] IDENTITY: the research recipe's kernel8.img is ${got}, not the sat x1 ${SAT_SHA}: nothing freezes on x1's reading"; FAIL=1; }
    if [ -f "${SAT_FILE}" ]; then
        cmp "${OUT}/build-research-spooky/kernel8.img" "${SAT_FILE}" && echo "  [PASS] IDENTITY: cmp-identical to the sat file ${SAT_FILE}" \
            || { echo "  [FAIL] IDENTITY: cmp differs from ${SAT_FILE}"; FAIL=1; }
    else echo "  [INFO] the sat file ${SAT_FILE} is not present; the identity rests on the sha256 above"; fi
fi
# 2. the release-name control (only the banner name differs from 1)
if build build-release-spooky "${NAME}" "${SPOOKY}"; then
    check build-release-spooky "${NAME}" "${SPOOKY}"; row CONTROL build-release-spooky "${NAME}" "${SPOOKY}"
fi
# 3. the shipped image
if build build-shipped-wb13 "${NAME}" "${WB13}"; then
    check build-shipped-wb13 "${NAME}" "${WB13}"; row SHIPPED build-shipped-wb13 "${NAME}" "${WB13}"
    got="$(sha256sum "${OUT}/build-shipped-wb13/kernel8.img" | cut -d' ' -f1)"
    [ "${got}" = "${GATE3_SHIPPED}" ] && echo "  [PASS] the shipped kernel8.img equals Gate 3's shipped configuration (${GATE3_SHIPPED:0:16}..., 38164c11)" \
        || echo "  [INFO] the shipped kernel8.img (${got:0:16}...) differs from Gate 3's ${GATE3_SHIPPED:0:16}...: to be explained"
fi
[ "${FAIL}" -eq 0 ] || { echo "R0563 SHIPPED: FAIL (a build failed or the identity does not hold)"; exit 1; }
for b in build-research-spooky build-release-spooky build-shipped-wb13; do
    "${OD}" -d "${OUT}/${b}/aminds_rpi4_boot.elf" > "${X}/${b}.lst"
    "${NMT}" "${OUT}/${b}/aminds_rpi4_boot.elf" | grep -E ' [bB] ' | sort > "${X}/${b}.bss"
    echo "  [INFO] sections ${b}: $("${OD}" -h "${OUT}/${b}/aminds_rpi4_boot.elf" | awk '$2 ~ /^\.(text|rodata|data|bss)$/ {printf "%s %s %s; ", $2, $4, $3}')"
done
# 4. research -> release name: every function identical normalised
echo "  [INFO] research vs release name: cmp -l offsets: $(cmp -l "${OUT}/build-research-spooky/kernel8.img" "${OUT}/build-release-spooky/kernel8.img" | awk '{print $1}' | tr '\n' ' ')"
python3 -I "${T}/releases/R0564_Disk_Menu/tests/host/image_compare.py" "${X}/build-research-spooky.lst" "${X}/build-release-spooky.lst" release-name > "${OUT}/image_compare_research_vs_release.txt"
head -1 "${OUT}/image_compare_research_vs_release.txt" | sed 's/^/  [INFO] /'
if grep -q ' 0 differ; 0 only in base, 0 only in release-name' "${OUT}/image_compare_research_vs_release.txt"; then echo "  [PASS] research vs release name: every function identical normalised"
else echo "  [FAIL] research vs release name: a function differs"; FAIL=1; fi
cmp -s "${X}/build-research-spooky.bss" "${X}/build-release-spooky.bss" && echo "  [PASS] research vs release name: every .bss symbol at the same address" || { echo "  [FAIL] research vs release name: .bss symbols differ"; FAIL=1; }
# 5. the configure comparison, shipped vs the release-name control
norm() { sed -e "s#${OUT}/$1#<BUILD>#g" -e "s#$3#<DISK>#g" "$2"; }
DIFF="${OUT}/shipped_vs_control_configure.diff"; : > "${DIFF}"
nf=0; nraw=0
for f in CMakeCache.txt $(cd "${OUT}/build-shipped-wb13" && find . -name flags.make | sort); do
    a="${OUT}/build-shipped-wb13/${f}"; b="${OUT}/build-release-spooky/${f}"
    [ -f "${b}" ] || { echo "missing in control: ${f}" >> "${DIFF}"; continue; }
    nf=$((nf+1))
    diff <(norm build-shipped-wb13 "${a}" "${WB13}") <(norm build-release-spooky "${b}" "${SPOOKY}") >> "${DIFF}"
    diff -q <(sed -e "s#${OUT}/build-shipped-wb13#<BUILD>#g" "${a}") <(sed -e "s#${OUT}/build-release-spooky#<BUILD>#g" "${b}") > /dev/null || nraw=$((nraw+1))
done
nc="$(cd "${OUT}/build-release-spooky" && find . -name flags.make | wc -l)"
if [ "${nf}" -gt 1 ] && [ "${nf}" -eq "$((nc+1))" ] && [ ! -s "${DIFF}" ] && [ "${nraw}" -gt 0 ]; then
    echo "  [PASS] configure comparison (shipped vs release-name control): CMakeCache.txt and $((nf-1)) flags.make files are equal once the diskette's name is one token; ${nraw} of them differ without it: the power-on diskette is the one configure difference"
else echo "  [FAIL] configure comparison: ${nf} files compared (control has ${nc} flags.make); $(wc -l < "${DIFF}") diff lines after the diskette token (${DIFF}); ${nraw} differ raw"; FAIL=1; fi
# 6. research -> shipped: only hang may differ, every .bss object at the same address
python3 -I "${T}/releases/R0564_Disk_Menu/tests/host/image_compare.py" "${X}/build-research-spooky.lst" "${X}/build-shipped-wb13.lst" shipped > "${OUT}/image_compare_research_vs_shipped.txt"
head -1 "${OUT}/image_compare_research_vs_shipped.txt" | sed 's/^/  [INFO] /'
others="$(sed -n '/^functions that differ/,/^only in base/p' "${OUT}/image_compare_research_vs_shipped.txt" | grep -E '^  [A-Za-z_]' | awk '{print $1}' | grep -v -x hang | wc -l)"
br="$("${NMT}" "${OUT}/build-research-spooky/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"; bs="$("${NMT}" "${OUT}/build-shipped-wb13/aminds_rpi4_boot.elf" | awk '$3=="__bss_start"{print $1}')"
hd="$(diff <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/build-research-spooky.lst") <(awk '/<hang>:$/{p=1} p&&/^$/{exit} p' "${X}/build-shipped-wb13.lst") | grep -E '^[<>]' | awk '{print $1, $3}' | tr '\n' ' ')"
if [ "${others}" -eq 0 ] && grep -q 'only in base: none' "${OUT}/image_compare_research_vs_shipped.txt" && grep -q 'only in shipped: none' "${OUT}/image_compare_research_vs_shipped.txt"; then
    echo "  [PASS] research vs shipped: no function but hang differs normalised; hang's differing words: ${hd:-none} (__bss_start research 0x${br#00000000}, shipped 0x${bs#00000000})"
    echo "hang's differing words (research <, shipped >): ${hd:-none}; __bss_start research ${br}, shipped ${bs}" >> "${OUT}/image_compare_research_vs_shipped.txt"
else echo "  [FAIL] research vs shipped: ${others} functions besides hang differ, or a function is in one image only"; FAIL=1; fi
if cmp -s <(grep -v ' __bss_start$' "${X}/build-research-spooky.bss") <(grep -v ' __bss_start$' "${X}/build-shipped-wb13.bss"); then
    echo "  [PASS] research vs shipped: every .bss object at the same address (nm without the linker label __bss_start); g_machine $(grep -E ' g_machine(\.lto_priv\.0)?$' "${X}/build-shipped-wb13.bss" | awk '{print $1, $3}')"
else echo "  [FAIL] research vs shipped: a .bss object moved"; FAIL=1; fi
echo "${ROWS}" > "${OUT}/shipped_r0563_image.txt"; cat "${OUT}/shipped_r0563_image.txt"
[ "${FAIL}" -eq 0 ] && echo "R0563 SHIPPED: ALL CHECKS PASS" || echo "R0563 SHIPPED: FAIL"
exit ${FAIL}
