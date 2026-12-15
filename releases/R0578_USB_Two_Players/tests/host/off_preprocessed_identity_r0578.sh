#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# off_preprocessed_identity_r0578.sh - R0578 T-ID (e) (i) and (ii) (ADR-0034 A3, ADR-0068 A3, ADR-0069 A2, ADR-0086 A7, ADR-0090 A7, ADR-0093 A3, RATIFIED by Francesco 2026-12-03,
# "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.5 (e), G2-4, mutant M44). The method of releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh
# (which it does not edit), ONE base and no declared hunks: WITH AM_CORES_USB_PAD2 UNDEFINED every C file and header R0578 edits preprocesses byte-identical to the base's text.
#   (i)  `-E -P`, blank lines removed. The host files (include/aminds's three headers through a one-line includer, src/hal/am_input_bridge.c, src/hal/am_input_port.c,
#        src/machine/am_pointing_model.c, and the menu's two files as the host libraries build them, -DAMINDS_DISK_MENU=1) with the host gcc -std=c17 -I include; the board files
#        (src/hal/rpi4/am_disk_menu.c, am_disk_menu.h, usb_boot.c, usb_cells.h, usb_host.h, usb_ptr.c) with aarch64-none-elf-gcc -std=gnu17 -ffreestanding and THE DEFINITIONS OF IMAGE
#        F's COMPILE LINE LESS AM_CORES_USB_PAD2, read from a board build's flags.make (C_DEFINES) [G3: the source of the definitions, TP-3.5 (e) (i)].
#   (ii) with --objects: the same files compiled -O2 -g0 -ffile-prefix-map (the host files -std=c17 with gcc; the board .c files with the board's compiler and definitions,
#        -mgeneral-regs-only), base against tree: sha256 equal, unit by unit.
# The tree checked is the working tree. The base is 5af848a1 (R0577's freeze; `git diff 5af848a1 16762947 -- src include` is empty).
# Usage: bash off_preprocessed_identity_r0578.sh [--objects] <board-build-dir> [repo-root]
set -u
OBJ=0; [ "${1:-}" = "--objects" ] && { OBJ=1; shift; }
BBARG="${1:?usage: off_preprocessed_identity_r0578.sh [--objects] <board-build-dir> [repo-root]}"
ROOT="$(cd "${2:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
# [G3] a directory without flags.make is CONFIGURED here (configure only, no build) with image F's default recipe from the tree checked, so the test runs by name from ctest
if [ ! -f "${BBARG}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" ]; then
    mkdir -p "${BBARG}"
    cmake -B "${BBARG}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0578-f \
        "-DAMINDS_KICKSTART_ROM=ON" -DAMINDS_DISK_IMAGE=Wb13_1.adf > "${BBARG}.cfg.log" 2>&1 \
        || { echo "  [FAIL] cannot configure image F in ${BBARG} (${BBARG}.cfg.log)"; exit 2; }
fi
BB="$(cd "${BBARG}" && pwd)"
BASE=5af848a1
CC="${CC:-gcc}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
XCC="${TCBIN}/aarch64-none-elf-gcc"
FAIL=0
HOSTC="src/hal/am_input_bridge.c src/hal/am_input_port.c src/machine/am_pointing_model.c"
HOSTH="include/aminds/am_input_port.h include/aminds/am_packet.h include/aminds/am_pointing_model.h"
BOARD="src/hal/rpi4/am_disk_menu.c src/hal/rpi4/am_disk_menu.h src/hal/rpi4/usb_boot.c src/hal/rpi4/usb_cells.h src/hal/rpi4/usb_host.h src/hal/rpi4/usb_ptr.c"
FL="${BB}/CMakeFiles/aminds_rpi4_boot.dir/flags.make"
[ -f "${FL}" ] || { echo "  [FAIL] no flags.make in ${BB}"; exit 2; }
[ -x "${XCC}" ] || { echo "  [FAIL] ${XCC} not found"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0578_offpp.XXXXXX")"
trap 'rm -r "${X}"' EXIT
mkdir -p "${X}/base" "${X}/new"
git -C "${ROOT}" archive "${BASE}" -- src include third_party | tar -x -C "${X}/base" || { echo "  [FAIL] cannot extract ${BASE}"; exit 1; }
( cd "${ROOT}" && tar -c src include third_party ) | tar -x -C "${X}/new"
# image F's definitions, AM_CORES_USB_PAD2 removed; the image name and configuration string kept (both sides get the same)
DEFS="$(sed -n 's/^C_DEFINES = //p' "${FL}")"
grep -q -- "-DAM_CORES_USB_PAD2=1" <<< "${DEFS}" || { echo "  [FAIL] ${FL} is not image F's (no -DAM_CORES_USB_PAD2=1): the definitions must be the option-ON image's less the macro"; exit 2; }
DEFS="${DEFS//-DAM_CORES_USB_PAD2=1/}"
eval "BDEFS=(${DEFS})"
echo "=== R0578 T-ID (e): the files R0578 edits, with AM_CORES_USB_PAD2 undefined, against ${BASE} (${CC} $(${CC} -dumpfullversion); $(${XCC} -dumpfullversion) for the board files) ==="
echo "  board definitions (F's less AM_CORES_USB_PAD2, from ${FL}): ${#BDEFS[@]} -D options"
hpp() { "${CC}" -std=c17 -E -P -DAMINDS_DISK_MENU=1 -I "$1/include" -I "$1/src/hal/rpi4" "$2" 2>&1 | grep -v '^[[:space:]]*$'; }
bpp() { "${XCC}" -std=gnu17 -ffreestanding -E -P "${BDEFS[@]}" -I "${BB}" -I "$1/include" -I "$1/third_party/fatfs" -I "$1/src/hal/rpi4" -I "$1/src/hal/usbhid" "$2" 2>&1 | grep -v '^[[:space:]]*$'; }
cmp_pp() {   # <kind> <rel>
    local k="$1" rel="$2" a b src
    src="${rel}"
    if [ "${k}" = host ]; then
        case "${rel}" in include/aminds/*.h) printf '#include "aminds/%s"\n' "$(basename "${rel}")" > "${X}/i.c"; a="$(hpp "${X}/base" "${X}/i.c" | sha256sum)"; b="$(hpp "${X}/new" "${X}/i.c" | sha256sum)";;
            *.h) printf '#include "%s/%s"\n' "${X}/base" "${rel}" > "${X}/ib.c"; printf '#include "%s/%s"\n' "${X}/new" "${rel}" > "${X}/in.c"; a="$(hpp "${X}/base" "${X}/ib.c" | sha256sum)"; b="$(hpp "${X}/new" "${X}/in.c" | sha256sum)";;
            *) a="$(hpp "${X}/base" "${X}/base/${src}" | sha256sum)"; b="$(hpp "${X}/new" "${X}/new/${src}" | sha256sum)";; esac
    else
        case "${rel}" in *.h) printf '#include "%s"\n' "$(basename "${rel}")" > "${X}/i.c"; a="$(bpp "${X}/base" "${X}/i.c" | sha256sum)"; b="$(bpp "${X}/new" "${X}/i.c" | sha256sum)";;
            *) a="$(bpp "${X}/base" "${X}/base/${src}" | sha256sum)"; b="$(bpp "${X}/new" "${X}/new/${src}" | sha256sum)";; esac
    fi
    if [ "${a}" = "${b}" ]; then echo "  [PASS] (i) ${k} ${rel}: preprocesses to ${BASE}'s text (${a:0:16})"
    else echo "  [FAIL] (i) ${k} ${rel}: the preprocessing with AM_CORES_USB_PAD2 undefined differs from ${BASE}'s (M44)"; FAIL=1; fi
}
for f in ${HOSTH} ${HOSTC} src/hal/rpi4/am_disk_menu.c src/hal/rpi4/am_disk_menu.h; do cmp_pp host "${f}"; done
for f in ${BOARD}; do cmp_pp board "${f}"; done
# a preprocessing that FAILED (an #error, a missing header) prints nothing comparable: each side must also be non-trivial
for f in ${HOSTC}; do [ "$(hpp "${X}/new" "${X}/new/${f}" | grep -c 'error:')" = 0 ] && [ "$(hpp "${X}/new" "${X}/new/${f}" | wc -l)" -gt 100 ] || { echo "  [FAIL] (i) ${f}: the host preprocessing failed or is trivial"; FAIL=1; }; done
for f in src/hal/rpi4/usb_ptr.c src/hal/rpi4/usb_boot.c src/hal/rpi4/am_disk_menu.c; do [ "$(bpp "${X}/new" "${X}/new/${f}" | grep -c 'error:')" = 0 ] && [ "$(bpp "${X}/new" "${X}/new/${f}" | wc -l)" -gt 100 ] || { echo "  [FAIL] (i) ${f}: the board preprocessing failed or is trivial"; FAIL=1; }; done
if [ "${OBJ}" -eq 1 ]; then
    OF=0
    for t in base new; do
        for f in ${HOSTC}; do
            "${CC}" -std=c17 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. -DAMINDS_DISK_MENU=1 -I "${X}/${t}/include" -I "${X}/${t}/src/hal/rpi4" -c "${X}/${t}/${f}" -o "${X}/${t}/${f%.c}.host.o" || { echo "  [FAIL] (ii) compile ${t} ${f}"; OF=1; }
        done
        "${CC}" -std=c17 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. -DAMINDS_DISK_MENU=1 -I "${X}/${t}/include" -I "${X}/${t}/src/hal/rpi4" -c "${X}/${t}/src/hal/rpi4/am_disk_menu.c" -o "${X}/${t}/src/hal/rpi4/am_disk_menu.host.o" || { echo "  [FAIL] (ii) compile ${t} am_disk_menu.c (host)"; OF=1; }
        for f in src/hal/rpi4/am_disk_menu.c src/hal/rpi4/usb_boot.c src/hal/rpi4/usb_ptr.c; do
            "${XCC}" -std=gnu17 -ffreestanding -fno-builtin -mgeneral-regs-only -mcpu=cortex-a72 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. "${BDEFS[@]}" -I "${BB}" -I "${X}/${t}/include" -I "${X}/${t}/third_party/fatfs" \
                -I "${X}/${t}/src/hal/rpi4" -I "${X}/${t}/src/hal/usbhid" -c "${X}/${t}/${f}" -o "${X}/${t}/${f%.c}.board.o" || { echo "  [FAIL] (ii) compile ${t} ${f} (board)"; OF=1; }
        done
    done
    for o in src/hal/am_input_bridge.host.o src/hal/am_input_port.host.o src/machine/am_pointing_model.host.o src/hal/rpi4/am_disk_menu.host.o src/hal/rpi4/am_disk_menu.board.o \
             src/hal/rpi4/usb_boot.board.o src/hal/rpi4/usb_ptr.board.o; do
        if [ -f "${X}/base/${o}" ] && cmp -s "${X}/base/${o}" "${X}/new/${o}"; then echo "  [PASS] (ii) ${o}: the object (-O2 -g0) equals ${BASE}'s ($(sha256sum < "${X}/new/${o}" | cut -c1-16))"
        else echo "  [FAIL] (ii) ${o}: the object differs from ${BASE}'s or is missing"; OF=1; fi
    done
    [ "${OF}" -eq 0 ] || FAIL=1
fi
echo "T-ID (e) $([ "${OBJ}" -eq 1 ] && echo '(i)+(ii)' || echo '(i)'): $([ "${FAIL}" -eq 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
