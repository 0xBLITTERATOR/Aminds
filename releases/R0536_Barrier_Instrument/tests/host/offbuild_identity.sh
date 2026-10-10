#!/usr/bin/env bash
#
# R0536 (specs/barrier_instrument.md 5.1, invariant J1) - THE SHIPPED IMAGES ARE BYTE-IDENTICAL WITH AMINDS_SMP_BARRIER OFF.
# The form of R0535's offbuild_identity.sh (releases/R0535_Secondary_Release/tests/host/), extended to FOUR configurations because
# R0536's edits sit in R0535's files and R0535's own images must not move (spec 0.9):
#
#   plain          no ROM (R0535 resolved R-PLAIN-WERROR: no waiver on either side)
#   kickstart      the Kickstart bench (AMINDS_KICKSTART_ROM)
#   k-smp          the Kickstart bench + AMINDS_SMP=ON
#   k-smp-fault    the Kickstart bench + AMINDS_SMP=ON + AMINDS_SMP_FAULT_TEST=ON
#
# every one with AMINDS_IMAGE_NAME=r0536-identity (the name is embedded in the image; the equality is at the same name).
#
#   record   build the four from the BASE tree (the commit Gate 3 started from, base_commit.txt) in the fixed directories below and
#            write sha256 and size of each kernel8.img and .elf to baseline_hashes.txt. Run ONCE, before Gate 3's first source edit.
#   check    rebuild the four in the same directories (removed first) and require equality with baseline_hashes.txt; also require that
#            no OFF configure's generated build files name smp_bar.
#
# The Kickstart ROM is REQUIRED: a missing ROM FAILS the script, it does not skip.
# Usage: bash offbuild_identity.sh record|check [repo-root]
set -u
MODE="${1:-check}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE="${HERE}/baseline_hashes.txt"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
D_PLAIN="${ROOT}/build-r0536-id-plain"
D_KS="${ROOT}/build-r0536-id-ks"
D_KSMP="${ROOT}/build-r0536-id-k-smp"
D_KSMPF="${ROOT}/build-r0536-id-k-smp-fault"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
case "${MODE}" in record|check) ;; *) echo "usage: $0 record|check [repo-root]"; exit 2;; esac

build() {   # build <dir> [extra cmake args...]
    local d="$1"; shift
    rm -rf "${d}"
    cmake -B "${d}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TC}" \
          -DAMINDS_IMAGE_NAME=r0536-identity "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {  # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
echo "=== R0536 J1: OFF builds identical to the base's (mode ${MODE}) ==="
build "${D_PLAIN}"
build "${D_KS}"    -DAMINDS_KICKSTART_ROM="${ROM}"
build "${D_KSMP}"  -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON
build "${D_KSMPF}" -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON -DAMINDS_SMP_FAULT_TEST=ON
NOW="$( { hashes plain "${D_PLAIN}"; hashes kickstart "${D_KS}"; hashes k-smp "${D_KSMP}"; hashes k-smp-fault "${D_KSMPF}"; } )"
echo "${NOW}"
if [ "${MODE}" = record ]; then
    printf '%s\n' "${NOW}" > "${BASE}"
    echo "recorded ${BASE} (tree: $(git -C "${ROOT}" rev-parse HEAD), status: $(git -C "${ROOT}" status --short -- src tools CMakeLists.txt | wc -l) modified paths under src tools CMakeLists.txt)"
    exit 0
fi
[ -f "${BASE}" ] || { echo "[FAIL] ${BASE} missing"; exit 2; }
if [ "${NOW}" = "$(cat "${BASE}")" ]; then
    echo "  [PASS] all eight hashes (plain, Kickstart, K-SMP, K-SMP-FAULT; image and ELF) equal baseline_hashes.txt"
else
    echo "  [FAIL] the OFF images differ from the recorded baseline:"
    diff <(cat "${BASE}") <(printf '%s\n' "${NOW}") | sed 's/^/    /'
    FAIL=1
fi
for d in "${D_PLAIN}" "${D_KS}" "${D_KSMP}" "${D_KSMPF}"; do
    # the generated build files (not the object files, not the ROM header) do not name the new units
    N=$(grep -rIl --include='Makefile' --include='*.make' --include='*.cmake' --include='CMakeCache.txt' --include='build.ninja' \
            --include='*.txt' -e 'smp_bar' "${d}" 2>/dev/null | wc -l)
    if [ "${N}" -eq 0 ]; then echo "  [PASS] ${d##*/}: generated build files do not name smp_bar"
    else echo "  [FAIL] ${d##*/}: ${N} generated file(s) name smp_bar"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "J1 OK" || echo "J1 FAILED"
exit "${FAIL}"
