#!/usr/bin/env bash
#
# R0534 (specs/substrate_probe.md 6.1, invariant I1) - THE SHIPPED IMAGES ARE BYTE-IDENTICAL WITH THE OPTION OFF.
#
#   record   build, from the tree as it stands, the plain configuration and the Kickstart bench configuration, both with
#            AMINDS_IMAGE_NAME=r0534-identity, in the fixed directories below, and write sha256 of each kernel8.img and .elf to
#            baseline_hashes.txt.  Run ONCE, on HEAD's source, before any edit (Gate 3's first step).
#   check    rebuild both in the same directories (removed first) and require equality with baseline_hashes.txt; also require
#            that neither OFF configure's generated build files name substrate_probe (rule R7).
#
# The Kickstart ROM is REQUIRED (the configuration is the benchmarked one): a missing ROM FAILS the script, it does not skip.
# The other configurations (layout candidates, music, stages, engine profile, board hash, vsync probe) are not hashed: they are
# covered by check_substrate_probe.sh R6 (preprocessed boot.S) and R7 (generated build files).  The equality is against HEAD at the
# same image name, which is embedded in the image.
#
# Usage: bash offbuild_identity.sh record|check [repo-root]
set -u
MODE="${1:-check}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE="${HERE}/baseline_hashes.txt"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
D_PLAIN="${ROOT}/build-r0534-id-plain"
D_KS="${ROOT}/build-r0534-id-ks"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
case "${MODE}" in record|check) ;; *) echo "usage: $0 record|check [repo-root]"; exit 2;; esac

build() {   # build <dir> [extra cmake args...]
    local d="$1"; shift
    rm -rf "${d}"
    cmake -B "${d}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TC}" \
          -DAMINDS_IMAGE_NAME=r0534-identity "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {  # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
echo "=== R0534 I1: OFF builds identical to HEAD's (mode ${MODE}) ==="
# FINDING (Gate 3, 2026-10-09): at HEAD (8bb73946) the plain configuration (no Kickstart ROM) does not build: main.c:1195 `vs_status`
# is "defined but not used" under -Werror (its one call is inside the AMINDS_KICKSTART block, since R0510-B). The plain configuration is
# therefore built with the warning waived on the command line (a cache flag, no source change): the OFF identity of the PLAIN path is
# still measured, between two trees built the same way. See docs/gate3_implementation_notes.md, Findings.
build "${D_PLAIN}" -DCMAKE_C_FLAGS=-Wno-error=unused-function
build "${D_KS}" -DAMINDS_KICKSTART_ROM="${ROM}"
NOW="$( { hashes plain "${D_PLAIN}"; hashes kickstart "${D_KS}"; } )"
echo "${NOW}"
if [ "${MODE}" = record ]; then
    printf '%s\n' "${NOW}" > "${BASE}"
    echo "recorded ${BASE} (tree: $(git -C "${ROOT}" rev-parse HEAD), status: $(git -C "${ROOT}" status --short -- src tools | wc -l) modified paths under src tools)"
    exit 0
fi
[ -f "${BASE}" ] || { echo "[FAIL] ${BASE} missing"; exit 2; }
if [ "${NOW}" = "$(cat "${BASE}")" ]; then
    echo "  [PASS] all four hashes (plain and Kickstart, image and ELF) equal baseline_hashes.txt"
else
    echo "  [FAIL] the OFF images differ from the recorded baseline:"
    diff <(cat "${BASE}") <(printf '%s\n' "${NOW}") | sed 's/^/    /'
    FAIL=1
fi
for d in "${D_PLAIN}" "${D_KS}"; do
    # R7: the generated build files (not the object files, not the ROM header) do not name the probe unit
    N=$(grep -rIl --include='Makefile' --include='*.make' --include='*.cmake' --include='CMakeCache.txt' --include='build.ninja' \
            --include='*.txt' -e 'substrate_probe' "${d}" 2>/dev/null | wc -l)
    if [ "${N}" -eq 0 ]; then echo "  [PASS] R7: ${d##*/} generated build files do not name substrate_probe"
    else echo "  [FAIL] R7: ${d##*/}: ${N} generated file(s) name substrate_probe"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "I1 OK" || echo "I1 FAILED"
exit "${FAIL}"
