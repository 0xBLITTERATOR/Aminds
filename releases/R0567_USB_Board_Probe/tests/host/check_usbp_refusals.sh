#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_usbp_refusals.sh - R0567 Gate 3, T-REF (spec 2, 11; AT-3). Model in force: Opus 5.5.
#
# Configure only, no build, each in a fresh scratch build directory outside every work tree (the toolchain from ~/.local/opt; the ROM read
# in place):
#   T0  the probe configuration (the shipped configuration plus -DAMINDS_USB_PROBE=ON) configures, and its banner
#       carries " usb-probe=on" after " disk-menu=on" and before " disk=";
#   R1..R5, on the REAL file: each combination R0567-n names is refused (configure fails with a FATAL_ERROR); the message that fires is
#       printed. In the real file R0567-2, -3 and -4 are SHADOWED by earlier refusals (R0542's "AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM",
#       R0535's "AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON", R0542's (6) and R0546's (16)), as spec 2 itself says of -3 and -4 ("also implied
#       by R0546's refusal at :720", ":723"): the combination is refused either way;
#   I1..I5, on a SCRATCH COPY of src/hal/rpi4/CMakeLists.txt in which every single-line numbered refusal of another release
#       (`message(FATAL_ERROR "R0nnn:` with nnn != 567) is demoted to message(STATUS ...) - an edit that must apply at least once and leaves
#       R0567's lines and the ROM's own checks untouched - each R0567-n fires WITH ITS OWN MESSAGE. The configure stops at the refusal, before
#       the file first names ${AMINDS_ROOT} (:878 and after), so the copy needs no tree beside it.
# Rows: T0 and I1..I5 are the "6 of 6" of spec 11 (R1..R5 are printed beside them, informational). Exit 0 iff all six pass.
# Usage: bash check_usbp_refusals.sh [<repo root>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0567_ref.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
mkdir -p "${X}/copy/src/hal/rpi4"
python3 -I -B - "${ROOT}/src/hal/rpi4/CMakeLists.txt" "${X}/copy/src/hal/rpi4/CMakeLists.txt" <<'PY' || { echo "[FAIL] the scratch copy could not be made"; exit 2; }
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
rx = re.compile(r'^(\s*)message\(FATAL_ERROR "(R0(?!567)\d{3}:)', re.M)
n = len(rx.findall(s))
if n == 0:
    sys.exit("demoted %d (want > 0)" % n)
k = s.count('message(FATAL_ERROR "R0567:')
if k != 5:   # [Gate 3 fix: reported, not fatal, so that the row of the missing refusal (I1..I5) is the one that fails]
    print("  [INFO] the file holds %d R0567 refusals, not 5" % k)
open(sys.argv[2], "w", encoding="utf-8").write(rx.sub(r'\1message(STATUS "\2', s))
print("  [INFO] the scratch copy: %d numbered refusals of other releases demoted to STATUS; R0567's five kept" % n)
PY
FAIL=0; K=0
cfg() {   # cfg <name> <source dir> <args...>: configure; prints the log path
    local n="$1" s="$2"; shift 2; K=$((K+1))
    cmake -B "${X}/b${K}" -S "${s}" -DCMAKE_TOOLCHAIN_FILE="${TC}" "$@" > "${X}/${n}.log" 2>&1
    echo $? > "${X}/${n}.rc"
}
first_err() { grep -A2 'CMake Error' "$1" | grep -m1 -oE 'R0[0-9]{3}: [^.]*' | cut -c1-110; }
REAL="${ROOT}/src/hal/rpi4"; COPY="${X}/copy/src/hal/rpi4"
P=(-DAMINDS_IMAGE_NAME=r0567-tref -DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_USB_PROBE=ON)
# T0
cfg t0 "${REAL}" "${P[@]}" "-DAMINDS_KICKSTART_ROM=ON"
if [ "$(cat "${X}/t0.rc")" = 0 ] && grep -qE "R0460 image name: r0567-tref \[.* flip-core=on flip-cut=on disk-menu=on usb-probe=on( simd=neon)?( ext-drives=on)? disk=Wb13_1.adf\]" "${X}/t0.log"; then   # [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08): an AMINDS_SMP image carries " simd=neon" after the USB tokens and before ext-drives=on (optional: an image built with -DAMINDS_SIMD_NEON=OFF reads the old banner)] [Amended by R0572 (ADR-0091 A1.2, RATIFIED 2026-11-25): the probe image is the shipped configuration plus the probe, so it carries the computed default's banner token ext-drives=on before disk= (the token is optional here: a build that types -DAMINDS_EXT_DRIVES=OFF reads the old banner)]
    echo "  [PASS] T0 the probe configuration configures; its banner reads '... flip-core=on flip-cut=on disk-menu=on usb-probe=on [simd=neon] [ext-drives=on] disk=Wb13_1.adf'"
else echo "  [FAIL] T0 the probe configuration does not configure as required ($(first_err "${X}/t0.log"))"; FAIL=1; fi
# the five combinations: name, message prefix, args
COMBO=(
  "1|R0567: AMINDS_USB_PROBE=ON needs AMINDS_FLIP_CORE=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=OFF"
  "2|R0567: AMINDS_USB_PROBE=ON needs AMINDS_KICKSTART_ROM|-DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "3|R0567: AMINDS_USB_PROBE=ON with AMINDS_BOARD_HASH=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "4|R0567: AMINDS_USB_PROBE=ON with AMINDS_CORES_K=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORES_K=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "5|R0567: AMINDS_USB_PROBE=ON with AMINDS_CORE0_PROBE=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORE0_PROBE=ON"
)
for c in "${COMBO[@]}"; do
    n="${c%%|*}"; r="${c#*|}"; msg="${r%%|*}"; args="${r#*|}"
    # shellcheck disable=SC2086
    cfg "r${n}" "${REAL}" "${P[@]}" ${args}
    if [ "$(cat "${X}/r${n}.rc")" != 0 ] && grep -q 'CMake Error' "${X}/r${n}.log"; then
        echo "  [INFO] R${n} real file: the combination is refused, by '$(first_err "${X}/r${n}.log")'"
    else echo "  [FAIL] R${n} real file: the combination of R0567-${n} configures"; FAIL=1; fi
    # shellcheck disable=SC2086
    cfg "i${n}" "${COPY}" "${P[@]}" ${args}
    got="$(grep -A3 'CMake Error' "${X}/i${n}.log" | tr '\n' ' ' | sed 's/  */ /g')"
    if [ "$(cat "${X}/i${n}.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "${msg}" && [ "$(grep -c 'CMake Error' "${X}/i${n}.log")" = 1 ]; then
        echo "  [PASS] I${n} R0567-${n} fires with its own message: '${msg} ...'"
    else echo "  [FAIL] I${n} R0567-${n} does not fire with its message (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
done
[ "${FAIL}" = 0 ] && echo "check_usbp_refusals: PASS (6 of 6)" || echo "check_usbp_refusals: FAIL"
exit "${FAIL}"
