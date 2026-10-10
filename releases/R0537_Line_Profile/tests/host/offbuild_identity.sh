#!/usr/bin/env bash
#
# R0537 (specs/line_profile.md 5.1, invariant J1) - THE SHIPPED IMAGES ARE BYTE-IDENTICAL WITH AMINDS_LINE_PROFILE OFF.
# The form of R0536's offbuild_identity.sh, extended to FIVE configurations because R0537's edits sit in R0535's and R0536's files
# (smp_bar.c, guest.c) and in the model's am_bus.c, and none of those images may move:
#
#   plain          no ROM
#   kickstart      the Kickstart bench (AMINDS_KICKSTART_ROM)
#   k-smp          the Kickstart bench + AMINDS_SMP=ON
#   k-smp-fault    the Kickstart bench + AMINDS_SMP=ON + AMINDS_SMP_FAULT_TEST=ON
#   k-bar          the Kickstart bench + AMINDS_SMP=ON + AMINDS_SMP_BARRIER=ON
#
# every one with AMINDS_IMAGE_NAME=r0537-identity (the name is embedded in the image; the equality is at the same name). Also:
#   (a) K-BAR rebuilt with R0536's SITTING recipe (image name r0536-k-bar, disk "State of the Art (Spaceballs).adf") must be
#       R0536's frozen sitting image 509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00;
#   (b) src/machine/am_bus.c compiled with the project's flags and -fno-lto, from the base commit (git show) and from the working tree:
#       the two objects byte-identical and their -E -P token streams equal;
#   (c) no OFF configure's generated build files name smp_lprof.
#
#   record   build the five from the BASE tree (the commit Gate 3 started from, base_commit.txt) in the fixed directories below and
#            write sha256 and size of each kernel8.img and .elf, the K-BAR sitting image's hash and am_bus.c's object/token hashes to
#            baseline_hashes.txt. Run ONCE, before Gate 3's first source edit.
#   check    rebuild the five in the same directories (removed first) and require equality with baseline_hashes.txt; (a), (b), (c).
#
# The Kickstart ROM is REQUIRED: a missing ROM FAILS the script, it does not skip.
# Needs the Arm toolchain on PATH (aarch64-none-elf-gcc), as the board build does.
# Usage: bash offbuild_identity.sh record|check [repo-root]
set -u
MODE="${1:-check}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE="${HERE}/baseline_hashes.txt"
BASEC="$(cat "${HERE}/base_commit.txt")"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN=/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin
export PATH="${TCBIN}:${PATH}"
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
SOTA="State of the Art (Spaceballs).adf"
KBAR_FROZEN=509263cdb185540a07b113dbace1533ffe63e094786ab2562e306e47bca20a00
D_PLAIN="${ROOT}/build-r0537-id-plain"
D_KS="${ROOT}/build-r0537-id-ks"
D_KSMP="${ROOT}/build-r0537-id-k-smp"
D_KSMPF="${ROOT}/build-r0537-id-k-smp-fault"
D_KBAR="${ROOT}/build-r0537-id-k-bar"
D_SIT="${ROOT}/build-r0537-id-sitting"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
case "${MODE}" in record|check) ;; *) echo "usage: $0 record|check [repo-root]"; exit 2;; esac

build() {   # build <dir> <image-name> [extra cmake args...]
    local d="$1" nm="$2"; shift 2
    rm -rf "${d}"
    cmake -B "${d}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TC}" \
          -DAMINDS_IMAGE_NAME="${nm}" "$@" > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -5 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -5 "${d}.build.log"; exit 2; }
}
hashes() {  # hashes <label> <dir>
    echo "$1 kernel8.img $(sha256sum "$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "$2/kernel8.img")"
    echo "$1 aminds_rpi4_boot.elf $(sha256sum "$2/aminds_rpi4_boot.elf" | cut -d' ' -f1) $(stat -c %s "$2/aminds_rpi4_boot.elf")"
}
CFLAGS_BUS="-c -O3 -mcpu=cortex-a72 -fno-lto -ffreestanding -fno-builtin -mgeneral-regs-only -std=gnu17 -Wall -Wextra -Werror -I${ROOT}/include"
bus_obj() {   # bus_obj <label> <source-file> : compile as a file named am_bus.c in a scratch dir; print "<label> am_bus.o <sha> / am_bus.i <sha>"
    local w; w="$(mktemp -d)"
    cp "$2" "${w}/am_bus.c"
    ( cd "${w}" && aarch64-none-elf-gcc ${CFLAGS_BUS} am_bus.c -o am_bus.o && aarch64-none-elf-gcc ${CFLAGS_BUS%% -c*} -E -P am_bus.c -o am_bus.i ) 2>"${w}/err" \
        || { echo "[FAIL] compile am_bus.c ($1)"; head -5 "${w}/err"; rm -rf "${w}"; exit 2; }
    echo "$1 am_bus.o $(sha256sum "${w}/am_bus.o" | cut -d' ' -f1)"
    echo "$1 am_bus.i $(sha256sum "${w}/am_bus.i" | cut -d' ' -f1)"
    rm -rf "${w}"
}
bus_tok() {   # bus_tok <source-file> : the preprocessed token stream (-E -P, all whitespace collapsed: a macro that expands to nothing leaves only blanks)
    local w; w="$(mktemp -d)"
    cp "$1" "${w}/am_bus.c"
    ( cd "${w}" && aarch64-none-elf-gcc ${CFLAGS_BUS%% -c*} -E -P am_bus.c -o am_bus.i ) 2>"${w}/err" || { echo "[FAIL] preprocess am_bus.c"; head -5 "${w}/err"; rm -rf "${w}"; exit 2; }
    tr -s '[:space:]' '\n' < "${w}/am_bus.i" | sha256sum | cut -d' ' -f1
    rm -rf "${w}"
}
BASE_BUS="$(mktemp)"; git -C "${ROOT}" show "${BASEC}:src/machine/am_bus.c" > "${BASE_BUS}"
trap 'rm -f "${BASE_BUS}"' EXIT
echo "=== R0537 J1: OFF builds identical to the base's ${BASEC:0:8} (mode ${MODE}) ==="
build "${D_PLAIN}" r0537-identity
build "${D_KS}"    r0537-identity -DAMINDS_KICKSTART_ROM="${ROM}"
build "${D_KSMP}"  r0537-identity -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON
build "${D_KSMPF}" r0537-identity -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON -DAMINDS_SMP_FAULT_TEST=ON
build "${D_KBAR}"  r0537-identity -DAMINDS_KICKSTART_ROM="${ROM}" -DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON
build "${D_SIT}"   r0536-k-bar    -DAMINDS_KICKSTART_ROM="${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
                                  -DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON
NOW="$( { hashes plain "${D_PLAIN}"; hashes kickstart "${D_KS}"; hashes k-smp "${D_KSMP}"; hashes k-smp-fault "${D_KSMPF}"; hashes k-bar "${D_KBAR}"; \
          hashes k-bar-sitting "${D_SIT}"; bus_obj base "${BASE_BUS}"; } )"
echo "${NOW}"
if [ "${MODE}" = record ]; then
    printf '%s\n' "${NOW}" > "${BASE}"
    echo "recorded ${BASE} (tree: $(git -C "${ROOT}" rev-parse HEAD), status: $(git -C "${ROOT}" status --short -- src include tools CMakeLists.txt | wc -l) modified paths under src include tools CMakeLists.txt)"
    exit 0
fi
[ -f "${BASE}" ] || { echo "[FAIL] ${BASE} missing"; exit 2; }
# the five OFF configurations and the base object, against the recorded baseline (the sitting image has its own rows, below)
IMG_NOW="$(printf '%s\n' "${NOW}" | grep -v -e '^k-bar-sitting ')"
IMG_BASE="$(grep -v -e '^k-bar-sitting ' "${BASE}")"
if [ "${IMG_NOW}" = "${IMG_BASE}" ]; then
    echo "  [PASS] all ten image hashes (plain, Kickstart, K-SMP, K-SMP-FAULT, K-BAR; image and ELF) equal baseline_hashes.txt"
else
    echo "  [FAIL] the OFF images differ from the recorded baseline:"
    diff <(printf '%s\n' "${IMG_BASE}") <(printf '%s\n' "${IMG_NOW}") | sed 's/^/    /'
    FAIL=1
fi
# (a) the sitting recipe
SIT_NOW="$(sha256sum "${D_SIT}/kernel8.img" | cut -d' ' -f1)"
if [ "${SIT_NOW}" = "${KBAR_FROZEN}" ]; then echo "  [PASS] (a) K-BAR rebuilt with R0536's sitting recipe = ${KBAR_FROZEN:0:16}... (R0536's frozen image, $(stat -c %s "${D_SIT}/kernel8.img") bytes)"
else echo "  [FAIL] (a) K-BAR sitting recipe gives ${SIT_NOW}, not ${KBAR_FROZEN}"; FAIL=1; fi
if [ "$(grep '^k-bar-sitting kernel8.img' "${BASE}" | cut -d' ' -f3)" = "${SIT_NOW}" ]; then echo "  [PASS] (a) and equals the hash recorded on the base"
else echo "  [FAIL] (a) the sitting image differs from the one recorded on the base"; FAIL=1; fi
# (b) am_bus.c, non-LTO, from the base commit and from the working tree
OB="$(bus_obj base "${BASE_BUS}")"; OW="$(bus_obj tree "${ROOT}/src/machine/am_bus.c")"
if [ "$(printf '%s\n' "${OB}" | grep am_bus.o | cut -d' ' -f3)" = "$(printf '%s\n' "${OW}" | grep am_bus.o | cut -d' ' -f3)" ]; then
    echo "  [PASS] (b) am_bus.c compiled -fno-lto: the object of the working tree equals the base's ($(printf '%s\n' "${OW}" | grep am_bus.o | cut -d' ' -f3 | cut -c1-16)...)"
else echo "  [FAIL] (b) am_bus.c object differs from the base's"; FAIL=1; fi
TB="$(bus_tok "${BASE_BUS}")"; TW="$(bus_tok "${ROOT}/src/machine/am_bus.c")"
if [ "${TB}" = "${TW}" ]; then
    echo "  [PASS] (b) the preprocessed token streams (-E -P, whitespace collapsed) are equal (${TW:0:16}...)"
else echo "  [FAIL] (b) the preprocessed token streams differ"; FAIL=1; fi
if printf '%s\n' "${OB}" | grep am_bus.o | cut -d' ' -f3 | grep -q "$(grep '^base am_bus.o' "${BASE}" | cut -d' ' -f3)"; then echo "  [PASS] (b) and the base object equals the one recorded"
else echo "  [FAIL] (b) the base object differs from the recorded one (a toolchain change?)"; FAIL=1; fi
# (c) the generated build files do not name the new unit
for d in "${D_PLAIN}" "${D_KS}" "${D_KSMP}" "${D_KSMPF}" "${D_KBAR}" "${D_SIT}"; do
    N=$(grep -rIl --include='Makefile' --include='*.make' --include='*.cmake' --include='CMakeCache.txt' --include='build.ninja' \
            --include='*.txt' -e 'smp_lprof' "${d}" 2>/dev/null | wc -l)
    if [ "${N}" -eq 0 ]; then echo "  [PASS] (c) ${d##*/}: generated build files do not name smp_lprof"
    else echo "  [FAIL] (c) ${d##*/}: ${N} generated file(s) name smp_lprof"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "J1 OK" || echo "J1 FAILED"
exit "${FAIL}"
