#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_hu_refusals.sh - R0577 T-HU-REFUSALS (ADR-0090 Amendment A6.2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-5.1..5.3, DS-8.3,
# AT-1, AT-4): THE HASH IMAGE WITH THE USB HOST, AND THE REFUSALS THAT MATTER TO THE NEW DEFAULTS. Configure only, each in a fresh scratch directory outside every work tree (the ROM read in place).
#   A1  H+U (DS-5.1: R0575's H recipe plus the four USB options) CONFIGURES on the real file: the four USB witnesses, `R0572 ext drives: ON` and `R0522 board hash image: ON`; NO flip core (`R0546 flip:
#       OFF`); the configure banner reads `... smp=on smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=...` and no ` flip-core=on` (the image prints
#       `board-hash=on id=<commit>` at run time, from the build identity generated at build time: T-HU-ELF reads it in the built image)
#   A2  H + HOST + KBD (the keyboard-alone hash image, N-12) configures on the real file
#   Then, on a SCRATCH COPY of src/hal/rpi4/CMakeLists.txt in which every numbered refusal of a release other than R0568, R0573, R0574 and R0576 is demoted to message(STATUS ...) (for F7, a copy that keeps
#   R0546's only), each combination fires WITH ITS OWN MESSAGE and EXACTLY ONE `CMake Error` (the real file is configured too and must refuse, by whichever refusal fires first, printed):
#   F1  W+U (H + AMINDS_CORES_FORCE_WAIT + the four): R0568-4's new condition (C-10), its message naming the admitted form
#   F2  the hash image WITHOUT the cores (AMINDS_SMP=OFF) with the four: R0568-2's new condition (DS-5.2), its message naming both ways out
#   F3  the hash image with the host and NO keyboard (H + HOST alone): R0568-4 (DS-5.3 (i))
#   F4  HOST with the USB probe: R0568-1          F5  HOST with the K instrument: R0568-5          F6  HOST with the core-0 probe without the keyboard: R0568-6
#   F7  the hash image with the flip core: refusal (16) (ADR-0084 D15.3)
#   F8  KBD without HOST: R0573-1     F9  PTR without KBD: R0574-1     F10 PAD without PTR: R0576-1   (each parent typed OFF, the dependent typed ON)
# Usage: bash check_hu_refusals.sh [<repo root>]            exit 0 iff every row holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0577_huref.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
echo "=== R0577 check_hu_refusals.sh: the hash image with the host and the refusals (ADR-0090 A6.2; spec DS-5.1..5.3, DS-8.3) ==="
mkdir -p "${X}/copy/src/hal/rpi4"
mkdir -p "${X}/copyf/src/hal/rpi4"
python3 -I -B - "${ROOT}/src/hal/rpi4/CMakeLists.txt" "${X}/copy/src/hal/rpi4/CMakeLists.txt" "${X}/copyf/src/hal/rpi4/CMakeLists.txt" <<'PY' || { echo "[FAIL] the scratch copy could not be made"; exit 2; }
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
for keep, out, what in (("568|573|574|576", sys.argv[2], "R0568's, R0573's, R0574's and R0576's"), ("546", sys.argv[3], "R0546's (for F7)")):
    rx = re.compile(r'^(\s*)message\(FATAL_ERROR "(R0(?!%s)\d{3}:)' % keep, re.M)
    n = len(rx.findall(s))
    if n == 0: sys.exit("demoted 0")
    open(out, "w", encoding="utf-8").write(rx.sub(r'\1message(STATUS "\2', s))
    print("  [INFO] a scratch copy: %d numbered refusals of other releases demoted to STATUS; %s kept" % (n, what))
PY
FAIL=0; K=0
cfg() {   # cfg <name> <source dir> <args...>
    local n="$1" s="$2"; shift 2; K=$((K+1))
    cmake -B "${X}/b${K}" -S "${s}" -DCMAKE_TOOLCHAIN_FILE="${TC}" -DAMINDS_IMAGE_NAME=r0577-huref -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf "$@" > "${X}/${n}.log" 2>&1
    echo $? > "${X}/${n}.rc"
}
first_err() { grep -A3 'CMake Error' "$1" | tr '\n' ' ' | sed 's/  */ /g' | grep -oE 'R0[0-9]{3}: [^.]*' | head -1 | cut -c1-120; }
REAL="${ROOT}/src/hal/rpi4"; COPY="${X}/copy/src/hal/rpi4"; COPYF="${X}/copyf/src/hal/rpi4"
R="-DAMINDS_KICKSTART_ROM=ON"
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
U4="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
# A1
# shellcheck disable=SC2086
cfg a1 "${REAL}" "${R}" ${H} ${U4}
ban="$(grep -m1 'R0460 image name' "${X}/a1.log")"
ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0572 ext drives: ON" "R0546 flip: OFF" "R0522 board hash image: ON"; do grep -qF -- "${w}" "${X}/a1.log" || ok=0; done
# [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08; found by R0583 Gate 3's development pass): H+U is an AMINDS_SMP image, so its banner carries " simd=neon" after usb-pad=on and
#  before ext-drives=on; read with grep -E, the token optional (a -DAMINDS_SIMD_NEON=OFF build reads the old banner). Was the fixed string without the token.]
if [ "$(cat "${X}/a1.rc")" = 0 ] && [ "${ok}" = 1 ] && printf '%s' "${ban}" | grep -qE ' smp=on smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on( simd=neon)? ext-drives=on disk=Wb13_Shell_R0573\.adf' \
   && ! printf '%s' "${ban}" | grep -qF ' flip-core=on'; then
    echo "  [PASS] A1 H+U configures on the real file: the four USB witnesses, 'R0572 ext drives: ON', 'R0546 flip: OFF', 'R0522 board hash image: ON'; banner [${ban#*\[}; no flip-core=on"
else echo "  [FAIL] A1 H+U does not configure as DS-5.1 says (rc $(cat "${X}/a1.rc"); $(first_err "${X}/a1.log"); banner '${ban}')"; FAIL=1; fi
# A2
# shellcheck disable=SC2086
cfg a2 "${REAL}" "${R}" ${H} -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
if [ "$(cat "${X}/a2.rc")" = 0 ] && grep -qF "R0573 usb kbd: ON" "${X}/a2.log" && ! grep -qF "R0574 usb ptr: ON" "${X}/a2.log"; then
    echo "  [PASS] A2 H + HOST + KBD (the keyboard-alone hash image, N-12) configures; the mouse and the pad OFF (S is OFF in a hash image, so the chain does not turn them on)"
else echo "  [FAIL] A2 H + HOST + KBD does not configure (rc $(cat "${X}/a2.rc"); $(first_err "${X}/a2.log"))"; FAIL=1; fi
# F1..F10
ROWS=(
  "F1|R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused, except in the cores hash image H with the wire, AMINDS_USB_KBD=ON, and without the forced wait, AMINDS_CORES_FORCE_WAIT=OFF - ADR-0090 A6|W+U (C-10)|${R} ${H} -DAMINDS_CORES_FORCE_WAIT=ON ${U4}"
  "F2|R0568: AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON, or AMINDS_BOARD_HASH=ON with AMINDS_SMP_CORES=ON (the cores hash image, ADR-0090 A6)|the hash image without the cores (DS-5.2)|${R} -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP=OFF ${U4}"
  "F3|R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused, except in the cores hash image H with the wire|the hash image with the host and no keyboard (DS-5.3 (i))|${R} ${H} -DAMINDS_USB_HOST=ON"
  "F4|R0568: AMINDS_USB_HOST=ON with AMINDS_USB_PROBE=ON is refused|HOST with the USB probe (R0568-1)|${R} -DAMINDS_USB_HOST=ON -DAMINDS_USB_PROBE=ON"
  "F5|R0568: AMINDS_USB_HOST=ON with AMINDS_CORES_K=ON is refused|HOST with the K instrument (R0568-5)|${R} -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_CORES_K=ON -DAMINDS_USB_HOST=ON"
  "F6|R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE=ON is refused|HOST with the core-0 probe without the keyboard (R0568-6)|${R} -DAMINDS_USB_HOST=ON -DAMINDS_CORE0_PROBE=ON"
  "F7|R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused|the hash image with the flip core (16)|${R} ${H} -DAMINDS_FLIP_CORE=ON"
  "F8|R0573: AMINDS_USB_KBD=ON needs AMINDS_USB_HOST=ON|KBD without HOST (R0573-1)|${R} -DAMINDS_USB_HOST=OFF -DAMINDS_USB_KBD=ON"
  "F9|R0574: AMINDS_USB_PTR=ON needs AMINDS_USB_KBD=ON|PTR without KBD (R0574-1)|${R} -DAMINDS_USB_KBD=OFF -DAMINDS_USB_PTR=ON"
  "F10|R0576: AMINDS_USB_PAD=ON needs AMINDS_USB_PTR=ON|PAD without PTR (R0576-1)|${R} -DAMINDS_USB_PTR=OFF -DAMINDS_USB_PAD=ON"
)
for r in "${ROWS[@]}"; do
    IFS='|' read -r n msg lab args <<< "${r}"
    # shellcheck disable=SC2086
    cfg "r${n}" "${REAL}" ${args}
    # shellcheck disable=SC2086
    src="${COPY}"; [ "${n}" = F7 ] && src="${COPYF}"
    cfg "c${n}" "${src}" ${args}
    got="$(grep -A4 'CMake Error' "${X}/c${n}.log" | tr '\n' ' ' | sed 's/  */ /g')"
    if [ "$(cat "${X}/r${n}.rc")" != 0 ] && grep -q 'CMake Error' "${X}/r${n}.log" \
       && [ "$(cat "${X}/c${n}.rc")" != 0 ] && printf '%s' "${got}" | grep -qF -- "${msg}" && [ "$(grep -c 'CMake Error' "${X}/c${n}.log")" = 1 ]; then
        echo "  [PASS] ${n} ${lab}: refused on the real file (by '$(first_err "${X}/r${n}.log")'); on the copy with its own message, one CMake Error: '${msg:0:100}...'"
    else echo "  [FAIL] ${n} ${lab}: real rc $(cat "${X}/r${n}.rc"); copy rc $(cat "${X}/c${n}.rc"), $(grep -c 'CMake Error' "${X}/c${n}.log") CMake Error(s): $(printf '%s' "${got}" | cut -c1-200)"; FAIL=1; fi
done
[ "${FAIL}" = 0 ] && echo "check_hu_refusals: PASS (12 of 12)" || echo "check_hu_refusals: FAIL"
exit "${FAIL}"
