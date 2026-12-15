#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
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
# Rows: T0 and I1..I6 are the "7 of 7" of spec 11.2. Exit 0 iff all rows pass.
# R0574 (spec usb_mouse_joystick.md MJ-3.2, MJ-11.7) AMENDS IT BY NAME again with three rows (T2, I8, L6P), "15 of 15" in all (see the block at the end).
# R0573 (spec usb_keyboard.md KB-3, KB-12.7; ADR-0090 A3.2) AMENDS THIS FILE BY NAME with five rows, "12 of 12" in all: T1 the keyboard configuration (USB_HOST + USB_KBD) configures,
#   its log carries "R0573 usb kbd: ON" and its banner reads ' usb-host=on usb-kbd=on disk='; I7 R0573-1 (USB_KBD without USB_HOST) fires with its own message; L6 R0568-6 is SILENT with the
#   option (USB_HOST + USB_KBD + CORE0_PROBE configures, on the real file and on the scratch copy) and I6 above is the same configuration WITHOUT it, firing; I4K R0568-4 still fires with
#   USB_KBD (the board-hash image carries no wire at R0573, KB-3.4); I72 R0572-1 (EXT_DRIVES explicit with USB_HOST) fires with its own message. R0568-1, -2, -3, -5 are I1, I2, I3, I5, unchanged.
#   The scratch copy now keeps R0572's and R0573's refusals beside R0568's (it demotes the rest).
# [AMENDED BY NAME at R0577's Gate 3, 2026-12-01 (ADR-0090 Amendment A6, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; spec usb_default_switch.md section 7 item 4,
#  DS-3.3, DS-5.2, DS-5.3): the four USB options now take a computed default (ON with the shipped configuration, the chain HOST -> KBD -> PTR -> PAD) and the drives are no longer denied by the host, so each row
#  re-spells what it typed to keep its meaning: T0 types -DAMINDS_USB_KBD=OFF -DAMINDS_EXT_DRIVES=OFF (the host alone, drive-less, as at R0568), T1 -DAMINDS_USB_PTR=OFF -DAMINDS_EXT_DRIVES=OFF, T2
#  -DAMINDS_USB_PAD=OFF -DAMINDS_EXT_DRIVES=OFF, T3 -DAMINDS_EXT_DRIVES=OFF, so each banner reads as before; R7 and I7 type -DAMINDS_USB_HOST=OFF with -DAMINDS_USB_KBD=ON, I8 -DAMINDS_USB_KBD=OFF with
#  -DAMINDS_USB_PTR=ON, I9 -DAMINDS_USB_PTR=OFF with -DAMINDS_USB_PAD=ON (the parent typed OFF, the dependent typed ON: each fires with its own message, unchanged). I4 (the hash image with the host and NO
#  keyboard) fires as before under R0568-4's new condition (ADR-0090 A6.2). I4K's assertion changes with the ratified rule: R0568-4 is now SILENT for the cores hash image H with the wire (H + HOST + KBD, no flip core,
#  configures on the real file) and FIRES for W with the wire (the forced wait), with its own message. I72 (R0572-1) is RETIRED: the refusal is deleted (ADR-0091 A2.2); R0577's own rows
#  (releases/R0577_USB_Default_Switch/tests/host/check_hu_refusals.sh, T-HU-REFUSALS) replace it. "17 of 17" in all. Every other row is unchanged. The text above is kept.]
# Usage: bash check_usbh_refusals.sh [<repo root>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0568_ref.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
mkdir -p "${X}/copy/src/hal/rpi4"
python3 -I -B - "${ROOT}/src/hal/rpi4/CMakeLists.txt" "${X}/copy/src/hal/rpi4/CMakeLists.txt" <<'PY' || { echo "[FAIL] the scratch copy could not be made"; exit 2; }
import re, sys
s = open(sys.argv[1], encoding="utf-8").read()
rx = re.compile(r'^(\s*)message\(FATAL_ERROR "(R0(?!568|572|573|574|576)\d{3}:)', re.M)   # [R0576, amended by name 2026-12-01: R0576-1 kept too]
n = len(rx.findall(s))
if n == 0:
    sys.exit("demoted %d (want > 0)" % n)
k = s.count('message(FATAL_ERROR "R0568:')
if k != 6:   # [Gate 3 fix: reported, not fatal, so that the row of the missing refusal (I1..I5) is the one that fails]
    print("  [INFO] the file holds %d R0568 refusals, not 6" % k)
open(sys.argv[2], "w", encoding="utf-8").write(rx.sub(r'\1message(STATUS "\2', s))
print("  [INFO] the scratch copy: %d numbered refusals of other releases demoted to STATUS; R0568's six, R0572's, R0573's, R0574's and R0576's kept" % n)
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
cfg t0 "${REAL}" "${P[@]}" "-DAMINDS_KICKSTART_ROM=ON" -DAMINDS_USB_KBD=OFF -DAMINDS_EXT_DRIVES=OFF   # [R0577, 2026-12-01: the host alone, drive-less, as at R0568]
# [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08; found by R0583 Gate 3's dev5 re-run, TA-10: the first amendment covered T1-T3 and missed T0): T0's banner accepts " simd=neon" the same way, optional]
if [ "$(cat "${X}/t0.rc")" = 0 ] && grep -qE "R0460 image name: r0568-tref \[.* flip-core=on flip-cut=on disk-menu=on usb-host=on( simd=neon)? disk=Wb13_1.adf\]" "${X}/t0.log" && grep -qF "R0568 usb host: ON" "${X}/t0.log"; then
    echo "  [PASS] T0 the USB-host configuration configures (R0568 usb host: ON); its banner reads '... flip-core=on flip-cut=on disk-menu=on usb-host=on disk=Wb13_1.adf'"
else echo "  [FAIL] T0 the USB-host configuration does not configure as required ($(first_err "${X}/t0.log"))"; FAIL=1; fi
# the five combinations: name, message prefix, args
COMBO=(
  "1|R0568: AMINDS_USB_HOST=ON with AMINDS_USB_PROBE=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_USB_PROBE=ON"
  "2|R0568: AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_FLIP_CORE=OFF"
  "3|R0568: AMINDS_USB_HOST=ON needs AMINDS_KICKSTART_ROM|-DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "4|R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "5|R0568: AMINDS_USB_HOST=ON with AMINDS_CORES_K=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORES_K=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON"
  "6|R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE=ON is refused|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORE0_PROBE=ON"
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
# ---- R0573's rows (KB-12.7)
PK=(-DAMINDS_IMAGE_NAME=r0573-tref -DAMINDS_DISK_IMAGE=Wb13_1.adf)
KA=(-DAMINDS_KICKSTART_ROM=ON)
cfg t1 "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=OFF -DAMINDS_EXT_DRIVES=OFF   # [R0577, 2026-12-01: re-spelled]
# [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08; found by R0583 Gate 3's development pass): an AMINDS_SMP image's banner carries " simd=neon" after the USB tokens, before disk=; T1-T3 accept it (optional: a -DAMINDS_SIMD_NEON=OFF build reads the old banner)]
if [ "$(cat "${X}/t1.rc")" = 0 ] && grep -qF "R0573 usb kbd: ON" "${X}/t1.log" && grep -qE "R0460 image name: r0573-tref \[.* disk-menu=on usb-host=on usb-kbd=on( simd=neon)? disk=Wb13_1.adf\]" "${X}/t1.log"; then
    echo "  [PASS] T1 the keyboard configuration (USB_HOST + USB_KBD) configures (R0573 usb kbd: ON); its banner reads '... disk-menu=on usb-host=on usb-kbd=on disk=Wb13_1.adf'"
else echo "  [FAIL] T1 the keyboard configuration does not configure as required ($(first_err "${X}/t1.log"))"; FAIL=1; fi
cfg r7 "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=OFF -DAMINDS_USB_KBD=ON   # [R0577, 2026-12-01: the host defaults ON now, so it is typed OFF]
[ "$(cat "${X}/r7.rc")" != 0 ] && grep -q 'CMake Error' "${X}/r7.log" && echo "  [INFO] R7 real file: USB_KBD without USB_HOST is refused, by '$(first_err "${X}/r7.log")'" || { echo "  [FAIL] R7 real file: USB_KBD without USB_HOST configures"; FAIL=1; }
cfg i7 "${COPY}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=OFF -DAMINDS_USB_KBD=ON   # [R0577, 2026-12-01: the parent typed OFF]
got="$(grep -A3 'CMake Error' "${X}/i7.log" | tr '\n' ' ' | sed 's/  */ /g')"
if [ "$(cat "${X}/i7.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "R0573: AMINDS_USB_KBD=ON needs AMINDS_USB_HOST=ON" && [ "$(grep -c 'CMake Error' "${X}/i7.log")" = 1 ]; then
    echo "  [PASS] I7 R0573-1 fires with its own message: 'R0573: AMINDS_USB_KBD=ON needs AMINDS_USB_HOST=ON ...'"
else echo "  [FAIL] I7 R0573-1 does not fire with its message (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
cfg l6r "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_CORE0_PROBE=ON
cfg l6c "${COPY}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_CORE0_PROBE=ON
if [ "$(cat "${X}/l6r.rc")" = 0 ] && ! grep -q 'R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE' "${X}/l6r.log" "${X}/l6c.log"; then
    echo "  [PASS] L6 R0568-6 is silent with the option: USB_HOST + USB_KBD + CORE0_PROBE configures (the same without USB_KBD is I6, refused)"
else echo "  [FAIL] L6 R0568-6 is not silent with the option (real rc $(cat "${X}/l6r.rc"): $(first_err "${X}/l6r.log"); copy: $(first_err "${X}/l6c.log"))"; FAIL=1; fi
# [R0577, 2026-12-01 (ADR-0090 A6.2, DS-5.3): I4K's assertion changes with the ratified rule - R0568-4 is SILENT for the cores hash image H with the wire (H + HOST + KBD, no flip core: configures on the REAL
#  file) and FIRES for W with the wire (-DAMINDS_CORES_FORCE_WAIT=ON), with its own message, on the scratch copy. Was: "R0568-4 still fires with USB_KBD (the board-hash image carries no wire at R0573)".]
cfg i4kh "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
cfg i4k "${COPY}" "${PK[@]}" "${KA[@]}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON
got="$(grep -A3 'CMake Error' "${X}/i4k.log" | tr '\n' ' ' | sed 's/  */ /g')"
if [ "$(cat "${X}/i4kh.rc")" = 0 ] && ! grep -q 'R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH' "${X}/i4kh.log" && grep -qF "R0573 usb kbd: ON" "${X}/i4kh.log" \
   && [ "$(cat "${X}/i4k.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused, except in the cores hash image H with the wire" && [ "$(grep -c 'CMake Error' "${X}/i4k.log")" = 1 ]; then
    echo "  [PASS] I4K R0568-4 is silent for H with the wire (H + HOST + KBD configures) and fires for W with the wire, with its own message (ADR-0090 A6.2)"
else echo "  [FAIL] I4K R0568-4 under A6.2: H with the wire rc $(cat "${X}/i4kh.rc") ($(first_err "${X}/i4kh.log")); W with the wire rc $(cat "${X}/i4k.rc") (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
# [R0577, 2026-12-01 (ADR-0091 A2.2): row I72 (R0572-1, EXT_DRIVES explicit with USB_HOST, fires) RETIRED - the refusal is deleted; R0577's T-HU-REFUSALS (check_hu_refusals.sh) replaces it.]
# ---- R0574's rows (MJ-3.2, MJ-3.3, MJ-11.7; a dated note of Gate 3, 2026-11-29: "15 of 15" in all): T2 the pointing configuration (USB_HOST + USB_KBD + USB_PTR) configures, its log carries "R0574 usb ptr: ON" and
#   its banner reads ' usb-host=on usb-kbd=on usb-ptr=on disk='; I8 R0574-1 (USB_PTR without USB_KBD) fires with its own message, named fix included; L6P R0568-6 is SILENT with USB_PTR too (the candidate with the core-0 probe).
cfg t2 "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=OFF -DAMINDS_EXT_DRIVES=OFF   # [R0577, 2026-12-01: re-spelled]
# [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08; found by R0583 Gate 3's development pass): an AMINDS_SMP image's banner carries " simd=neon" after the USB tokens, before disk=; T1-T3 accept it (optional: a -DAMINDS_SIMD_NEON=OFF build reads the old banner)]
if [ "$(cat "${X}/t2.rc")" = 0 ] && grep -qF "R0574 usb ptr: ON" "${X}/t2.log" && grep -qE "R0460 image name: r0573-tref \[.* disk-menu=on usb-host=on usb-kbd=on usb-ptr=on( simd=neon)? disk=Wb13_1.adf\]" "${X}/t2.log"; then
    echo "  [PASS] T2 the pointing configuration (USB_HOST + USB_KBD + USB_PTR) configures (R0574 usb ptr: ON); its banner reads '... usb-host=on usb-kbd=on usb-ptr=on disk=Wb13_1.adf'"
else echo "  [FAIL] T2 the pointing configuration does not configure as required ($(first_err "${X}/t2.log"))"; FAIL=1; fi
cfg i8 "${COPY}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=OFF -DAMINDS_USB_PTR=ON   # [R0577, 2026-12-01: the parent typed OFF]
got="$(grep -A3 'CMake Error' "${X}/i8.log" | tr '\n' ' ' | sed 's/  */ /g')"
if [ "$(cat "${X}/i8.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "R0574: AMINDS_USB_PTR=ON needs AMINDS_USB_KBD=ON" && printf '%s' "${got}" | grep -qF -e "-DAMINDS_USB_KBD=ON" && [ "$(grep -c 'CMake Error' "${X}/i8.log")" = 1 ]; then
    echo "  [PASS] I8 R0574-1 fires with its own message and names the fix: 'R0574: AMINDS_USB_PTR=ON needs AMINDS_USB_KBD=ON ...'"
else echo "  [FAIL] I8 R0574-1 does not fire with its message (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
cfg l6p "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_CORE0_PROBE=ON
if [ "$(cat "${X}/l6p.rc")" = 0 ] && ! grep -q 'R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE' "${X}/l6p.log"; then
    echo "  [PASS] L6P R0568-6 is silent with the pointing option: USB_HOST + USB_KBD + USB_PTR + CORE0_PROBE configures"
else echo "  [FAIL] L6P R0568-6 is not silent with the pointing option (rc $(cat "${X}/l6p.rc"): $(first_err "${X}/l6p.log"))"; FAIL=1; fi
# ---- R0576's rows (ADR-0090 A5, ADR-0093 A2, RATIFIED by Francesco 2026-11-30; spec usb_other_pads.md OP-3.2, OP-3.4, OP-3.5; AMENDED BY NAME at R0576's Gate 3, 2026-12-01: "18 of 18" in all): T3 the pad
#   configuration (USB_HOST + USB_KBD + USB_PTR + USB_PAD) configures, its log carries "R0576 usb pad: ON" and its banner reads ' usb-host=on usb-kbd=on usb-ptr=on usb-pad=on disk='; I9 R0576-1 (USB_PAD without
#   USB_PTR) fires with its own message, named fix included; L6D R0568-6 is SILENT with USB_PAD too (OP-3.5's second changed image: the pad candidate with the core-0 probe).
# [AMENDED BY NAME at R0578's Gate 3, 2026-12-03 (ADR-0090 Amendment A7, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.1-3.4): the option
#  AMINDS_USB_PAD2 takes a computed default (S and the effective AMINDS_USB_PAD), so T3's configuration now computes it ON and its banner gains ' usb-pad2=on'; T3 types -DAMINDS_USB_PAD2=OFF so the row
#  keeps its meaning (R0576's pad configuration) and its banner reads as before, as R0577 re-spelled T0-T3. Found by R0578's first clean-clone verify (VERIFY_EXIT=2 at this row), not in the spec's
#  list of amended checks. Every other row is unchanged.]
cfg t3 "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_PAD2=OFF   # [R0577, 2026-12-01: re-spelled; R0578, 2026-12-03: PAD2 typed OFF]
# [Amended by R0583 (ADR-0094 D3, NP-5.7, RATIFIED 2026-12-08; found by R0583 Gate 3's development pass): an AMINDS_SMP image's banner carries " simd=neon" after the USB tokens, before disk=; T1-T3 accept it (optional: a -DAMINDS_SIMD_NEON=OFF build reads the old banner)]
if [ "$(cat "${X}/t3.rc")" = 0 ] && grep -qF "R0576 usb pad: ON" "${X}/t3.log" && grep -qE "R0460 image name: r0573-tref \[.* disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on( simd=neon)? disk=Wb13_1.adf\]" "${X}/t3.log"; then
    echo "  [PASS] T3 the pad configuration (USB_HOST + USB_KBD + USB_PTR + USB_PAD) configures (R0576 usb pad: ON); its banner reads '... usb-host=on usb-kbd=on usb-ptr=on usb-pad=on disk=Wb13_1.adf'"
else echo "  [FAIL] T3 the pad configuration does not configure as required ($(first_err "${X}/t3.log"))"; FAIL=1; fi
cfg i9 "${COPY}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=OFF -DAMINDS_USB_PAD=ON   # [R0577, 2026-12-01: the parent typed OFF]
got="$(grep -A3 'CMake Error' "${X}/i9.log" | tr '\n' ' ' | sed 's/  */ /g')"
if [ "$(cat "${X}/i9.rc")" != 0 ] && printf '%s' "${got}" | grep -qF "R0576: AMINDS_USB_PAD=ON needs AMINDS_USB_PTR=ON" && printf '%s' "${got}" | grep -qF -e "-DAMINDS_USB_PTR=ON" && [ "$(grep -c 'CMake Error' "${X}/i9.log")" = 1 ]; then
    echo "  [PASS] I9 R0576-1 fires with its own message and names the fix: 'R0576: AMINDS_USB_PAD=ON needs AMINDS_USB_PTR=ON ...'"
else echo "  [FAIL] I9 R0576-1 does not fire with its message (got: $(printf '%s' "${got}" | cut -c1-160))"; FAIL=1; fi
cfg l6d "${REAL}" "${PK[@]}" "${KA[@]}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON -DAMINDS_CORE0_PROBE=ON
if [ "$(cat "${X}/l6d.rc")" = 0 ] && ! grep -q 'R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE' "${X}/l6d.log"; then
    echo "  [PASS] L6D R0568-6 is silent with the pad option: USB_HOST + USB_KBD + USB_PTR + USB_PAD + CORE0_PROBE configures"
else echo "  [FAIL] L6D R0568-6 is not silent with the pad option (rc $(cat "${X}/l6d.rc"): $(first_err "${X}/l6d.log"))"; FAIL=1; fi
[ "${FAIL}" = 0 ] && echo "check_usbh_refusals: PASS (17 of 17)" || echo "check_usbh_refusals: FAIL"   # [R0577, 2026-12-01: 17 (I72 retired); was 18]
exit "${FAIL}"
