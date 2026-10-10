#!/usr/bin/env bash
#
# R0539 (specs/smp_flip.md 5.1, invariant D7.1; ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE -DAMINDS_SMP=OFF IMAGES ARE
# BYTE-IDENTICAL TO THE R0538 BASE'S, and the default is the explicit ON. The form of R0537's offbuild_identity.sh, with trees extracted
# outside the repository (the board-hash image embeds a build identity - the commit and a dirty flag - which reads "unknown-dirty" in a tree
# that is not a repository; two git extracts therefore agree, two commits would differ by design, spec 5.1):
#
#   plain      no ROM                                     base: no extra arguments            R0539: -DAMINDS_SMP=OFF
#   kickstart  -DAMINDS_KICKSTART_ROM=<rom>               base: no extra arguments            R0539: -DAMINDS_SMP=OFF
#   hash       kickstart + -DAMINDS_BOARD_HASH=ON         (both extracts outside any repository)
#   probe      -DAMINDS_SUBSTRATE_PROBE=ON
# every one with AMINDS_IMAGE_NAME=r0539-identity (the name is embedded in the image; the equality is at the same name), kernel8.img AND the ELF.
# Also:
#   (a) the default Kickstart image (no AMINDS_SMP argument) equals the explicit -DAMINDS_SMP=ON one;
#   (c) no OFF configure's generated build files name smp_rpi4 or smp_entry (as R0535's J1 (c));
#   (e) the sitting's S image: the S recipe of 6.1 (image name r0539-bench-s, the title's diskette name, AMINDS_VSYNC_PROBE/ALIGN OFF) built from the base
#       extract equals, by hash of kernel8.img, the same recipe built from R0539's tree with -DAMINDS_SMP=OFF, for both titles.
#   (b) the per-symbol difference of an ON image is F8's (tests/check_smp_flip.sh), not this script's.
#
#   record   build the configurations from the BASE extract (git archive of base_commit.txt) in the fixed directories below and write the sha256
#            and size of each kernel8.img and ELF to baseline_hashes.txt. Run ONCE, before Gate 3's first source edit - or, as here, from the base
#            commit's extract, which does not depend on the working tree.
#   check    build the R0539 configurations from an extract of the working tree (tracked + untracked-not-ignored files), compare with
#            baseline_hashes.txt, and run (a), (c), (e).
#
# The Kickstart ROM is REQUIRED: a missing ROM FAILS the script, it does not skip.
# Needs the Arm toolchain (aarch64-none-elf-gcc); the build directories are build-r0539-id-* in the repository (ignored by git).
# Usage: bash offbuild_identity.sh record|check [repo-root]
set -u
MODE="${1:-check}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASEF="${HERE}/baseline_hashes.txt"
BASEC="$(cat "${HERE}/base_commit.txt")"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
CAPR="Capricorn One (Cydonia).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
case "${MODE}" in record|check) ;; *) echo "usage: $0 record|check [repo-root]"; exit 2;; esac
X="$(mktemp -d "${TMPDIR:-/tmp}/r0539_ident.XXXXXX")"        # outside every repository
trap 'rm -rf "${X}"' EXIT
DIRS="src include third_party tools firmware reference"

extract_base() {     # the base commit's tree (git archive), the directories the board project needs
    mkdir -p "${X}/base"
    git -C "${ROOT}" archive "${BASEC}" -- ${DIRS} | tar -x -C "${X}/base"
}
extract_tree() {     # the working tree: tracked and untracked-not-ignored files (the tree being checked, committed or not)
    mkdir -p "${X}/new"
    ( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard -- ${DIRS} | tar --null -T - -c ) | tar -x -C "${X}/new"
}
build() {   # build <tree> <dir> <image-name> [extra cmake args...]
    local t="$1" d="$2" nm="$3"; shift 3
    rm -rf "${d}"
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          -DAMINDS_IMAGE_NAME="${nm}" "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {  # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
D="${ROOT}/build-r0539-id"
sitting_args() {   # sitting_args <diskette>: the S recipe of spec 6.1, minus the SMP options
    echo "-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_IMAGE_NAME=r0539-bench-s -DAMINDS_DISK_IMAGE=${1} -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF"
}
build_set() {   # build_set <tree> <tag> <extra args for the OFF-able configurations (empty for the base)>
    local t="$1" tag="$2"; shift 2
    local off=("$@")
    build "${t}" "${D}-${tag}-plain"  r0539-identity "${off[@]}"
    build "${t}" "${D}-${tag}-ks"     r0539-identity -DAMINDS_KICKSTART_ROM="${ROM}" "${off[@]}"
    build "${t}" "${D}-${tag}-hash"   r0539-identity -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_BOARD_HASH=ON "${off[@]}"
    build "${t}" "${D}-${tag}-probe"  r0539-identity -DAMINDS_SUBSTRATE_PROBE=ON "${off[@]}"
    build "${t}" "${D}-${tag}-s-sota" r0539-bench-s -DAMINDS_KICKSTART_ROM="${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "${off[@]}"
    build "${t}" "${D}-${tag}-s-capr" r0539-bench-s -DAMINDS_KICKSTART_ROM="${ROM}" "-DAMINDS_DISK_IMAGE=${CAPR}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "${off[@]}"
}
table() {   # table <tag>
    local tag="$1"
    for c in plain ks hash probe s-sota s-capr; do hashes "${c}" "${D}-${tag}-${c}"; done
}
echo "=== R0539 D7.1: -DAMINDS_SMP=OFF builds identical to the base's ${BASEC:0:8} (mode ${MODE}) ==="
extract_base
if [ "${MODE}" = record ]; then
    build_set "${X}/base" base
    table base | tee "${BASEF}"
    echo "recorded ${BASEF} (base ${BASEC}, extracted by git archive; ROM sha256 $(sha256sum "${ROM}" | cut -c1-16)...)"
    exit 0
fi
[ -f "${BASEF}" ] || { echo "[FAIL] ${BASEF} missing"; exit 2; }
extract_tree
build_set "${X}/new" off -DAMINDS_SMP=OFF
NOW="$(table off)"
echo "${NOW}"
if [ "${NOW}" = "$(cat "${BASEF}")" ]; then
    echo "  [PASS] all twelve image hashes (plain, Kickstart, board hash, probe, S-sota, S-capricorn; image and ELF) equal baseline_hashes.txt"
else
    echo "  [FAIL] the OFF images differ from the recorded baseline:"
    diff <(cat "${BASEF}") <(printf '%s\n' "${NOW}") | sed 's/^/    /'
    FAIL=1
fi
# the baseline itself is the base commit's: rebuild two of its configurations here and compare (a toolchain change would show)
build "${X}/base" "${D}-recheck-ks" r0539-identity -DAMINDS_KICKSTART_ROM="${ROM}"
if [ "$(hashes ks "${D}-recheck-ks")" = "$(grep '^ks ' "${BASEF}")" ]; then echo "  [PASS] the base Kickstart image rebuilt now equals the recorded one (the toolchain and the ROM are the baseline's)"
else echo "  [FAIL] the base Kickstart image rebuilt now differs from the recorded baseline (a toolchain change?)"; FAIL=1; fi
# (a) the default is the explicit ON
build "${X}/new" "${D}-new-default" r0539-identity -DAMINDS_KICKSTART_ROM="${ROM}"
build "${X}/new" "${D}-new-on"      r0539-identity -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON
if [ "$(hashes x "${D}-new-default")" = "$(hashes x "${D}-new-on")" ]; then
    echo "  [PASS] (a) the default Kickstart image equals the explicit -DAMINDS_SMP=ON one ($(sha256sum "${D}-new-default/kernel8.img" | cut -c1-16)..., $(stat -c %s "${D}-new-default/kernel8.img") bytes)"
else echo "  [FAIL] (a) the default Kickstart image differs from the explicit -DAMINDS_SMP=ON one"; FAIL=1; fi
if grep -q "R0535 secondary release: ON" "${D}-new-default.cfg.log" && ! grep -q "R0535 secondary release: OFF" "${D}-new-default.cfg.log"; then
    echo "  [PASS] (a) and the default configure prints 'R0535 secondary release: ON'"
else echo "  [FAIL] (a) the default configure does not print 'R0535 secondary release: ON'"; FAIL=1; fi
if cmp -s "${D}-new-default/kernel8.img" "${D}-off-ks/kernel8.img"; then echo "  [FAIL] (a) the default image equals the OFF image (the flip changed nothing?)"; FAIL=1
else echo "  [PASS] (a) and the default image differs from the OFF one (the substrate is in it)"; fi
# (c) the generated build files of the OFF configures do not name the SMP units
for c in plain ks hash probe s-sota s-capr; do
    N=$(grep -rIl --include='Makefile' --include='*.make' --include='*.cmake' --include='CMakeCache.txt' --include='build.ninja' --include='*.txt' \
            -e 'smp_rpi4' -e 'smp_entry' "${D}-off-${c}" 2>/dev/null | wc -l)
    if [ "${N}" -eq 0 ]; then echo "  [PASS] (c) off-${c}: generated build files do not name smp_rpi4 or smp_entry"
    else echo "  [FAIL] (c) off-${c}: ${N} generated file(s) name smp_rpi4 or smp_entry"; FAIL=1; fi
done
# (e) the sitting's S images from the base equal the same recipe at R0539 with the substrate OFF (rows s-sota and s-capr of the table above)
for c in s-sota s-capr; do
    if [ "$(grep "^${c} kernel8.img" "${BASEF}" | cut -d' ' -f3)" = "$(sha256sum "${D}-off-${c}/kernel8.img" | cut -d' ' -f1)" ]; then
        echo "  [PASS] (e) ${c}: the S image built from the base commit equals R0539's recipe with -DAMINDS_SMP=OFF ($(sha256sum "${D}-off-${c}/kernel8.img" | cut -c1-16)..., $(stat -c %s "${D}-off-${c}/kernel8.img") bytes)"
    else echo "  [FAIL] (e) ${c}: the S image differs"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "D7.1 OK" || echo "D7.1 FAILED"
exit "${FAIL}"
