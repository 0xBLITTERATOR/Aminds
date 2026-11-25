#!/usr/bin/env bash
#
# check_usbh_refusals.sh - R0568 Gate 3, T-REF2 (spec revision 5, 2, 11.2; AT-4). Model in force: Opus 5.5. R0567's check_usbp_refusals.sh
# taken over (releases/R0567_USB_Board_Probe/tests/host/check_usbp_refusals.sh), for R0568's option and refusals.
#
# Configure only, no build, each in a fresh scratch build directory outside every work tree (the toolchain from ~/.local/opt; the ROM read
# in place):
#   T0  the USB-host configuration (the shipped configuration plus -DAMINDS_USB_HOST=ON) configures, its configure log carries
#       "R0568 usb host: ON", and its banner carries " usb-host=on" after " disk-menu=on" and before " disk=";
#   R1..R6, on the REAL file: each combination R0568-n names is refused (configure fails with a FATAL_ERROR); the message that fires is
#       printed (some are shadowed by earlier refusals of other releases, as R0567's were: refused either way);
#   I1..I6, on a SCRATCH COPY of src/hal/rpi4/CMakeLists.txt in which every single-line numbered refusal of another release
#       (`message(FATAL_ERROR "R0nnn:` with nnn != 568) is demoted to message(STATUS ...), each R0568-n fires WITH ITS OWN MESSAGE.
# Rows: T0 and I1..I6 are the "7 of 7" of spec 11.2. Exit 0 iff all seven pass.
# Usage: bash check_usbh_refusals.sh [<repo root>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0568_ref.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
mkdir -p "${X}/copy/src/hal/rpi4"
python3 -I -B - "${ROOT}/src/hal/rpi4/CMakeLists.txt" "${X}/copy/src/hal/rpi4/CMakeLists.txt" <<'PY' || { echo "[FAIL] the scratch copy could not be made"; exit 2; }
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
rx = re.compile(r'^(\s*)message\(FATAL_ERROR "(R0(?!568)\d{3}:)', re.M)
n = len(rx.findall(s))
if n == 0:
    sys.exit("demoted %d (want > 0)" % n)
k = s.count('message(FATAL_ERROR "R0568:')
if k != 6:   # [Gate 3 fix: reported, not fatal, so that the row of the missing refusal (I1..I5) is the one that fails]
    print("  [INFO] the file holds %d R0568 refusals, not 6" % k)
open(sys.argv[2], "w", encoding="utf-8").write(rx.sub(r'\1message(STATUS "\2', s))
print("  [INFO] the scratch copy: %d numbered refusals of other releases demoted to STATUS; R0568's six kept" % n)
PY
FAIL=0; K=0
cfg() {   # cfg <name> <source dir> <args...>: configure; prints the log path
    local n="$1" s="$2"; shift 2; K=$((K+1))
    cmake -B "${X}/b${K}" -S "${s}" -DCMAKE_TOOLCHAIN_FILE="${TC}" "$@" > "${X}/${n}.log" 2>&1
    echo $? > "${X}/${n}.rc"
}
first_err() { grep -A2 'CMake Error' "$1" | grep -m1 -oE 'R0[0-9]{3}: [^.]*' | cut -c1-110; }
REAL="${ROOT}/src/hal/rpi4"; COPY="${X}/copy/src/hal/rpi4"
P=(-DAMINDS_IMAGE_NAME=r0568-tref -DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_USB_HOST=ON)
# T0
cfg t0 "${REAL}" "${P[@]}" "-DAMINDS_KICKSTART_ROM=${ROM}"
if [ "$(cat "${X}/t0.rc")" = 0 ] && grep -qE "R0460 image name: r0568-tref \[.* flip-core=on flip-cut=on disk-menu=on usb-host=on disk=Wb13_1.adf\]" "${X}/t0.log" && grep -qF "R0568 usb host: ON" "${X}/t0.log"; then
    echo "  [PASS] T0 the USB-host configuration configures (R0568 usb host: ON); its banner reads '... flip-core=on flip-cut=on disk-menu=on usb-host=on disk=Wb13_1.adf'"
else echo "  [FAIL] T0 the USB-host configuration does not configure as required ($(first_err "${X}/t0.log"))"; FAIL=1; fi
# the five combinations: name, message prefix, args
COMBO=(
  "1|R0568: AMINDS_USB_HOST=ON with AMINDS_USB_PROBE=ON is refused|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_USB_PROBE=ON"
  "2|R0568: AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_FLIP_CORE=OFF"
  "3|R0568: AMINDS_USB_HOST=ON needs AMINDS_KICKSTART_ROM|-DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "4|R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_BOARD_HASH=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "5|R0568: AMINDS_USB_HOST=ON with AMINDS_CORES_K=ON is refused|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_CORES_K=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "6|R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE=ON is refused|-DAMINDS_KICKSTART_ROM=${ROM} -DAMINDS_CORE0_PROBE=ON"
)
for c in "${COMBO[@]}"; do
    n="${c%%|*}"; r="${c#*|}"; msg="${r%%|*}"; args="${r#*|}"
    # shellcheck disable=SC2086
    cfg "r${n}" "${REAL}" "${P[@]}" ${args}
    if [ "$(cat "${X}/r${n}.rc")" != 0 ] && grep -q 'CMake Error' "${X}/r${n}.log"; then
        echo "  [INFO] R${n} real file: the combination is refused, by '$(first_err "${X}/r${n}.log")'"
    else echo "  [FAIL] R${n} real file: the combination of R0568-${n} configures"; FAIL=1; fi
    # shellcheck disable=SC2086
    cfg "i${n}" "${COPY}" "${P[@]}" ${args}
    got="$(grep -A3 'CMake Error' "${X}/i${n}.log" | tr '\n' ' ' | sed 's/  */ /g')"
    if [ "$(cat "${X}/i${n}.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "${msg}" && [ "$(grep -c 'CMake Error' "${X}/i${n}.log")" = 1 ]; then
        echo "  [PASS] I${n} R0568-${n} fires with its own message: '${msg} ...'"
    else echo "  [FAIL] I${n} R0568-${n} does not fire with its message (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
done
[ "${FAIL}" = 0 ] && echo "check_usbh_refusals: PASS (7 of 7)" || echo "check_usbh_refusals: FAIL"
exit "${FAIL}"
