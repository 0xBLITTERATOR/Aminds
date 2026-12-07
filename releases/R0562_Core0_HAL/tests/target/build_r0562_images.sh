#!/usr/bin/env bash
#
# build_r0562_images.sh - R0562 Gate 1 (his Q2 a, "R0562: Q1 a; Q2 a; Q3 a", 2026-11-15; specs/core0_probe.md sections 3 and 4): THE IDENTITY PROOF AND THE INSTRUMENT IMAGE.
# From two CLEAN CLONES outside every work tree (no work-tree state can leak into an image) it builds, with the board toolchain and CMAKE_TOOLCHAIN_FILE an absolute path:
#   D0  the DEFAULT image of <base> (main's tree: the commit the branch was cut from or main itself), the shipped recipe: ROM and spooky_town_fixed.adf, AMINDS_IMAGE_NAME=r0562-default
#   D1  the DEFAULT image of <commit> (the branch's head), the same configure line and name
#   P   the PROBE image of <commit> (-DAMINDS_CORE0_PROBE=ON), name r0562-probe
# and compares D0 and D1 byte for byte (kernel8.img and the ELF): "# identity: IDENTICAL" or "# identity: DIFFERS". It checks the banner tokens, runs tools/check_rpi4_boot_image.sh on D1 and P, and prints the
# probe ELF's call-site evidence for the one linker wrap (specs/core0_probe.md section 4: --wrap is not assumed to survive -flto). The manifest (arm, dir, name, disk, bytes, sha256 of kernel8.img and of the ELF, the
# commit) is written to <out-dir>/r0562_images.txt; the probe's kernel8.img is copied to <out-dir>/kernel8-r0562-probe.img. NOTHING is placed in /home/francesco/aminds-target-images/ and nothing is sat.
# Environment: R0562_J (parallel jobs, default 2), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN, TMPDIR (use a directory under /home/francesco/aminds-build/, outside every work tree).
# Usage: bash build_r0562_images.sh <base-commit-or-ref> <commit> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BASE="${1:?usage: build_r0562_images.sh <base> <commit> <out-dir>}"; C="${2:?usage: build_r0562_images.sh <base> <commit> <out-dir>}"
mkdir -p "${3:?usage: build_r0562_images.sh <base> <commit> <out-dir>}"; OUT="$(cd "$3" && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
DISK="spooky_town_fixed.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CB="$(git -C "${REPO}" rev-parse --verify "${BASE}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BASE} is not a commit of ${REPO}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0562_build.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
clone() {   # clone <commit> <dir>
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "$2" && git -C "$2" checkout --quiet --detach "$1" || { echo "[FAIL] cannot clone ${REPO} at $1"; exit 2; }
    [ -z "$(git -C "$2" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone $2 is not clean"; exit 2; }
}
clone "${CB}" "${X}/base"; clone "${CC}" "${X}/head"
echo "=== R0562 build_r0562_images.sh: base ${CB:0:12}, head ${CC:0:12} (clean clones outside every work tree); build directories in ${OUT} ==="
build() {   # build <tree> <dir> <name> [options...]
    local t="$1" dd="${OUT}/$2" n="$3"; shift 3
    rm -rf "${dd}"
    nice -n 19 cmake -B "${dd}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${DISK}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0562_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
ROWS=""
row() { ROWS="${ROWS}$1 $2 $3 \"${DISK}\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf") $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" | cut -d' ' -f1)
"; }
bootcheck() {   # bootcheck <dir>
    local dd="$1"
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${X}/head/tools/check_rpi4_boot_image.sh" "${OUT}/${dd}/aminds_rpi4_boot.elf" "${OUT}/${dd}/kernel8.img" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS)"
    else echo "  [FAIL] ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
}
SHIPPED="R0546 flip: ON, cut: ON, cal: OFF"
build "${X}/base" build-r0562-d0-main r0562-default && row D0 build-r0562-d0-main r0562-default
build "${X}/head" build-r0562-d1-head r0562-default && row D1 build-r0562-d1-head r0562-default
build "${X}/head" build-r0562-probe r0562-probe -DAMINDS_CORE0_PROBE=ON && row P build-r0562-probe r0562-probe
for dd in build-r0562-d0-main build-r0562-d1-head; do
    [ -f "${OUT}/${dd}.cfg.log" ] && { grep -qF "${SHIPPED}" "${OUT}/${dd}.cfg.log" && ! grep -q "core0-probe" "${OUT}/${dd}/kernel8.img" 2>/dev/null \
        && echo "  [PASS] ${dd}: the shipped configuration ('${SHIPPED}'), no core0-probe token in the image" || { echo "  [FAIL] ${dd}: not the shipped configuration, or a probe token present"; FAIL=1; }; }
done
if [ -f "${OUT}/build-r0562-probe/kernel8.img" ]; then
    grep -qa " smp-cores=on flip-core=on flip-cut=on core0-probe=on " "${OUT}/build-r0562-probe/kernel8.img" && grep -qaF "disk=${DISK}" "${OUT}/build-r0562-probe/kernel8.img" \
        && echo "  [PASS] probe: banner tokens ' smp-cores=on flip-core=on flip-cut=on core0-probe=on ' and disk=${DISK}" || { echo "  [FAIL] probe: banner tokens"; FAIL=1; }
    grep -qF "R0562 core0 probe: ON" "${OUT}/build-r0562-probe.cfg.log" && echo "  [PASS] probe: configure line 'R0562 core0 probe: ON'" || { echo "  [FAIL] probe: configure line"; FAIL=1; }
    bootcheck build-r0562-probe
    bootcheck build-r0562-d1-head
    # the wrap's evidence: where __wrap_am_bus_present is called, and the one place am_bus_present is called outside the wrapper's own __real_ call
    ELF="${OUT}/build-r0562-probe/aminds_rpi4_boot.elf"
    "${TCBIN}/aarch64-none-elf-objdump" -d "${ELF}" > "${OUT}/probe.dis" 2>/dev/null
    awk '/^[0-9a-f]+ <.*>:$/{fn=$2} /bl.*<(__wrap_am_bus_present|am_bus_present)(\.[a-z0-9_.]+)?>/{print fn, $NF}' "${OUT}/probe.dis" | sort | uniq -c > "${OUT}/probe.wrapsites.txt"
    NW="$(grep -c "__wrap_am_bus_present" "${OUT}/probe.wrapsites.txt")"
    echo "  probe ELF, callers of the present drain (count, caller, callee):"; sed 's/^/    /' "${OUT}/probe.wrapsites.txt"
    [ "${NW}" -ge 1 ] && echo "  [PASS] probe: the stage loop calls __wrap_am_bus_present (the per-step drain is bracketed)" || { echo "  [FAIL] probe: no call reaches __wrap_am_bus_present: the wrap did not survive -flto"; FAIL=1; }
    # the brackets' cycle-counter reads, per function (LTO inlines the hooks, so the symbols are gone; the reads are the evidence)
    awk '/^[0-9a-f]+ <.*>:$/{fn=$2} /mrs.*pmccntr_el0/{c[fn]++} END{for(k in c)print c[k], k}' "${OUT}/probe.dis" | sort -rn > "${OUT}/probe.pmccntr_reads.txt"
    echo "  probe ELF, PMCCNTR_EL0 reads per function (count, function):"; sed 's/^/    /' "${OUT}/probe.pmccntr_reads.txt"
    # [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/specs/
    #  clean_core2.md CC-9.5, CC-15.12 row 11): the publication's clean and its bracket moved off core 0 - the draw's and the sink's brackets (two) are
    #  required and the publication's bracket must be ABSENT. Not exercised by R0582 (it builds no probe image): read through and bash -n only.]
    [ "$(awk '$2 ~ /^<(fb_on_line_c0p|audio_on_sample_c0p)/ {n++} END{print n+0}' "${OUT}/probe.pmccntr_reads.txt")" -ge 2 ] \
        && [ "$(awk '$2 ~ /^<am_fb_rpi4_fc_publish_closing/ {n++} END{print n+0}' "${OUT}/probe.pmccntr_reads.txt")" = 0 ] \
        && echo "  [PASS] probe: the draw and the sink each hold their bracket; the publication holds none (R0582: core 2 cleans)" \
        || { echo "  [FAIL] probe: a draw or sink bracket is missing, or the publication holds one (R0582: it must not)"; FAIL=1; }
fi
IDENT="DIFFERS"
if [ -f "${OUT}/build-r0562-d0-main/kernel8.img" ] && [ -f "${OUT}/build-r0562-d1-head/kernel8.img" ] \
   && cmp -s "${OUT}/build-r0562-d0-main/kernel8.img" "${OUT}/build-r0562-d1-head/kernel8.img" && cmp -s "${OUT}/build-r0562-d0-main/aminds_rpi4_boot.elf" "${OUT}/build-r0562-d1-head/aminds_rpi4_boot.elf"; then
    IDENT="IDENTICAL"; echo "  [PASS] identity: the branch's DEFAULT image (kernel8.img and ELF) is byte-identical to the base's"
else echo "  [FAIL] identity: the default images differ (or one did not build)"; FAIL=1; fi
[ -f "${OUT}/build-r0562-probe/kernel8.img" ] && cp "${OUT}/build-r0562-probe/kernel8.img" "${OUT}/kernel8-r0562-probe.img"
printf '# R0562 board images (build_r0562_images.sh): base %s, head %s; arm dir name "disk" kernel8-bytes kernel8-sha256 elf-bytes elf-sha256\n%s# identity: %s (D0 = base %s, D1 = head %s, the default recipe, one image name)\n# the probe image is kernel8-r0562-probe.img (sha256 of P'"'"'s row), NOT in /home/francesco/aminds-target-images/\n' \
    "${CB}" "${CC}" "${ROWS}" "${IDENT}" "${CB:0:12}" "${CC:0:12}" > "${OUT}/r0562_images.txt"
cat "${OUT}/r0562_images.txt"
[ "${FAIL}" -eq 0 ] && echo "R0562 IMAGES: ALL CHECKS PASS" || echo "R0562 IMAGES: FAIL"
exit "${FAIL}"
