#!/usr/bin/env bash
#
# R0535 (specs/secondary_release.md 5.1, invariant I1) - THE SHIPPED IMAGES ARE BYTE-IDENTICAL WITH AMINDS_SMP OFF.
# Adapted from R0534's offbuild_identity.sh (same shape, same fixed-directory discipline).
#
#   record   build, from the BASE tree (the commit Gate 3 started from, tests/host/base_commit.txt), the plain configuration and
#            the Kickstart bench configuration, both with AMINDS_IMAGE_NAME=r0535-identity, in the fixed directories below, and
#            write sha256 and size of each kernel8.img and .elf to baseline_hashes.txt.  Run ONCE, before any edit (Gate 3's
#            first step).  At the base the plain configuration needs -Wno-error=unused-function (R-PLAIN-WERROR: main.c's
#            vs_status is unused without the ROM), so record mode passes that waiver for the plain build.
#   check    rebuild both in the same directories (removed first) - the plain one WITHOUT the waiver (spec 2.6 edit 5, the
#            vs_status attribute, makes it build) - and require equality with baseline_hashes.txt; also require that neither OFF
#            configure's generated build files name smp_rpi4 or smp_entry.
#
# The Kickstart ROM is REQUIRED (the configuration is the benchmarked one): a missing ROM FAILS the script, it does not skip.
# The other configurations are not hashed: for them OFF identity is argued, graded [inferred] (spec 2.6, m2): edit 5 is
# code-generation-neutral, edits 1-4 vanish in the preprocessor, boot.S has no diff (check_smp_release.sh R8) and the generated
# build files are checked here.  The equality is against the base at the same image name, which is embedded in the image.
#
# Usage: bash offbuild_identity.sh record|check [repo-root]
set -u
MODE="${1:-check}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE="${HERE}/baseline_hashes.txt"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
D_PLAIN="${ROOT}/build-r0535-id-plain"
D_KS="${ROOT}/build-r0535-id-ks"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
case "${MODE}" in record|check) ;; *) echo "usage: $0 record|check [repo-root]"; exit 2;; esac

build() {   # build <dir> [extra cmake args...]
    local d="$1"; shift
    rm -rf "${d}"
    cmake -B "${d}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TC}" \
          -DAMINDS_IMAGE_NAME=r0535-identity "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {  # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
echo "=== R0535 I1: OFF builds identical to the base's (mode ${MODE}) ==="
if [ "${MODE}" = record ]; then
    # R-PLAIN-WERROR at the base: the waiver R0534 used on both sides of its check (a cache flag, no source change).
    build "${D_PLAIN}" -DCMAKE_C_FLAGS=-Wno-error=unused-function
else
    # After R0535's edit 5 (spec 2.6): the plain configuration builds with the project's own flags, no waiver.
    build "${D_PLAIN}"
fi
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
    # the generated build files (not the object files, not the ROM header) do not name the new units
    N=$(grep -rIl --include='Makefile' --include='*.make' --include='*.cmake' --include='CMakeCache.txt' --include='build.ninja' \
            --include='*.txt' -e 'smp_rpi4' -e 'smp_entry' "${d}" 2>/dev/null | wc -l)
    if [ "${N}" -eq 0 ]; then echo "  [PASS] ${d##*/}: generated build files name neither smp_rpi4 nor smp_entry"
    else echo "  [FAIL] ${d##*/}: ${N} generated file(s) name smp_rpi4 or smp_entry"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "I1 OK" || echo "I1 FAILED"
exit "${FAIL}"
