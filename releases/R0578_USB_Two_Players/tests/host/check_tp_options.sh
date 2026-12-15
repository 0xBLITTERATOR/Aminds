#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_tp_options.sh - R0578 T-OPT (ADR-0090 Amendment A7, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.1 - TP-3.4, section 10
# T-OPT, G2-9): THE OPTION AMINDS_USB_PAD2, ITS COMPUTED DEFAULT, ITS REFUSAL, ITS MACRO AND ITS BANNER TOKEN. The form of releases/R0577_USB_Default_Switch/tests/host/check_default_switch.sh
# (which it does not edit).
#   P-TEXT  src/hal/rpi4/CMakeLists.txt: `set(_aminds_usb_pad2_default OFF)` / if(_aminds_usb_default AND AMINDS_USB_PAD) / ON / endif() directly above ONE option(AMINDS_USB_PAD2 ...
#           ${_aminds_usb_pad2_default}), below AMINDS_USB_PAD's option and above the freeze of _img_cfg (TP-3.2); the refusal R0578-1 `if(AMINDS_USB_PAD2 AND NOT AMINDS_USB_PAD)` with its
#           FATAL_ERROR; add_compile_definitions(AM_CORES_USB_PAD2=1) once, under if(AMINDS_USB_PAD2), with the witness `R0578 usb pad2: ON` (TP-3.1: on EVERY unit, so not a per-target
#           definition); the banner token " usb-pad2=on" appended once, under if(AMINDS_USB_PAD2), after the " usb-pad=on" token (TP-3.4)
#   M-rows  configured and never built, each in a fresh scratch directory outside every work tree: the five USB witnesses (host kbd ptr pad pad2) and the banner's five tokens, the token's
#           place (" usb-pad=on usb-pad2=on" then later " disk="), or the refusal's message with exactly one `CMake Error`
#   STALE   a directory configured with -DAMINDS_USB_PAD2=OFF and reconfigured with no option keeps the option OFF (the value first computed stays, as R0577's N-6)
#   C-rows  with --compile: the two images that type a feature of the shipped configuration OFF and keep PAD2 ON (G2-9: -DAMINDS_DISK_MENU=OFF, -DAMINDS_EXT_DRIVES=OFF) BUILD, so the
#           macro assumes neither the menu nor the drives
# Environment: TO_ROOT (the tree to check; default this repository), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN, TO_ROWS (a subset of row labels, for the mutation runner).
# Usage: bash check_tp_options.sh [--compile]
set -u
COMPILE=0; [ "${1:-}" = --compile ] && COMPILE=1
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${TO_ROOT:-${HERE}/../../../..}" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
CML="${ROOT}/src/hal/rpi4/CMakeLists.txt"
TCF="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
J="${R0578_J:-3}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
FAIL=0
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0578_topt.XXXXXX")"; trap 'rm -r "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
want_row() { [ -z "${TO_ROWS:-}" ] && return 0; case " ${TO_ROWS} " in *" $1 "*) return 0;; esac; return 1; }
echo "=== R0578 check_tp_options.sh: AMINDS_USB_PAD2 (ADR-0090 A7; spec TP-3.1 - TP-3.4) ==="

# ---------------------------------------------------------------- P-TEXT
if want_row P-TEXT; then
python3 -I -B - "${CML}" > "${X}/p.out" 2>&1 <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
bad = []
decl = [m.start() for m in re.finditer(r'^option\(AMINDS_USB_PAD2 ', t, re.M)]
if len(decl) != 1: bad.append("%d declarations of AMINDS_USB_PAD2, want 1" % len(decl))
else:
    line = t[decl[0]:].split("\n", 1)[0]
    if not line.endswith(" ${_aminds_usb_pad2_default})"): bad.append("AMINDS_USB_PAD2 does not take ${_aminds_usb_pad2_default}")
    blk = re.search(r'^set\(_aminds_usb_pad2_default OFF\)\nif\(_aminds_usb_default AND AMINDS_USB_PAD\)\n    set\(_aminds_usb_pad2_default ON\)\nendif\(\)\noption\(AMINDS_USB_PAD2 ', t, re.M)
    if not blk: bad.append("the chain block (OFF, if(_aminds_usb_default AND AMINDS_USB_PAD), ON, endif) is not directly above the option")
    pad = [m.start() for m in re.finditer(r'^option\(AMINDS_USB_PAD ', t, re.M)]
    if len(pad) != 1 or pad[0] > decl[0]: bad.append("AMINDS_USB_PAD2 is not below AMINDS_USB_PAD's option")
    freeze = t.find("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
    if freeze < 0 or decl[0] > freeze: bad.append("AMINDS_USB_PAD2 is below the freeze of _img_cfg")
r = re.findall(r'^if\(AMINDS_USB_PAD2 AND NOT AMINDS_USB_PAD\)[^\n]*\n    message\(FATAL_ERROR "R0578: AMINDS_USB_PAD2=ON needs AMINDS_USB_PAD=ON', t, re.M)
if len(r) != 1: bad.append("the refusal R0578-1 is not found exactly once")
d = re.findall(r'^if\(AMINDS_USB_PAD2\)\n    add_compile_definitions\(AM_CORES_USB_PAD2=1\)[^\n]*\n    message\(STATUS "R0578 usb pad2: ON"\)', t, re.M)
if len(d) != 1: bad.append("add_compile_definitions(AM_CORES_USB_PAD2=1) with its witness under if(AMINDS_USB_PAD2) is not found exactly once")
if len(re.findall(r'AM_CORES_USB_PAD2', t)) != 1: bad.append("AM_CORES_USB_PAD2 occurs %d times in the file (want once: the global definition; no per-target one)" % len(re.findall(r'AM_CORES_USB_PAD2', t)))
tok = re.findall(r'^    if\(AMINDS_USB_PAD2\)\n        string\(APPEND _img_cfg " usb-pad2=on"\)', t, re.M)
p1 = t.find('string(APPEND _img_cfg " usb-pad=on")'); p2 = t.find('string(APPEND _img_cfg " usb-pad2=on")')
if len(tok) != 1 or p1 < 0 or p2 < p1: bad.append("the banner token ' usb-pad2=on' is not appended once under if(AMINDS_USB_PAD2) after ' usb-pad=on'")
print("P-TEXT\t%s\t%s" % ("FAIL" if bad else "OK", "; ".join(bad) if bad else "the chain block directly above the one option (S AND the effective AMINDS_USB_PAD), below AMINDS_USB_PAD's option and above the freeze; R0578-1 once; AM_CORES_USB_PAD2=1 once, global, with its witness; the banner token once, after usb-pad=on"))
PY
while IFS=$'\t' read -r lab st txt; do
    if [ "${st}" = OK ]; then rule "${lab}" ok "${txt}"; else rule "${lab}" bad "${txt}"; fi
done < "${X}/p.out"
grep -qP '^P-TEXT\t' "${X}/p.out" || rule P-TEXT bad "the text check did not run: $(head -3 "${X}/p.out")"
fi

# ---------------------------------------------------------------- the matrix
cfg() {   # cfg <dir> <args...>
    LOG="${X}/b-$1.log"; local dd="${X}/b-$1"; shift
    cmake -B "${dd}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TCF}" -DAMINDS_IMAGE_NAME=r0578-topt -DAMINDS_DISK_IMAGE=Wb13_1.adf "$@" > "${LOG}" 2>&1; RC=$?
}
state() {
    local u="" w tok="" b ord=x
    for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON"; do grep -qF -- "-- ${w}" "${LOG}" && u="${u}1" || u="${u}0"; done
    b="$(grep -m1 'R0460 image name' "${LOG}")"
    for w in " usb-host=on" " usb-kbd=on" " usb-ptr=on" " usb-pad=on" " usb-pad2=on"; do printf '%s' "${b}" | grep -qF -- "${w}" && tok="${tok}1" || tok="${tok}0"; done
    case "${b}" in *" usb-pad=on usb-pad2=on"*" disk="*) ord=ok;; *" usb-pad2=on"*) ord=bad;; esac
    echo "rc=${RC} usb=${u} tok=${tok} ord=${ord}"
}
R="-DAMINDS_KICKSTART_ROM=ON"
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
U4="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
NROW=0
row() {   # row <label> <five bits | REFUSED:<message>> <args...>
    local lab="$1" exp="$2"; shift 2
    want_row "${lab}" || return 0
    NROW=$((NROW + 1)); cfg "${lab}" "$@"
    local got; got="$(state)"
    case "${exp}" in
        REFUSED:*)
            local msg="${exp#REFUSED:}" ne; ne="$(grep -c 'CMake Error' "${LOG}")"
            if [ "${RC}" -ne 0 ] && tr '\n' ' ' < "${LOG}" | sed 's/  */ /g' | grep -qF -- "${msg}" && [ "${ne}" = 1 ]; then echo "  [PASS] ${lab}: refused with '${msg:0:100}' (one CMake Error)"
            else echo "  [FAIL] ${lab}: want the refusal '${msg:0:90}' and one CMake Error; got ${got}, ${ne} CMake Error(s)"; FAIL=1; fi;;
        *)
            local o=x; [ "${exp:4:1}" = 1 ] && o=ok
            local want="rc=0 usb=${exp} tok=${exp} ord=${o}"
            if [ "${got}" = "${want}" ]; then echo "  [PASS] ${lab}: ${got} (host kbd ptr pad pad2; the banner's tokens; usb-pad2 after usb-pad, before disk=)"
            else echo "  [FAIL] ${lab}: got ${got}, want ${want}$( [ "${RC}" -ne 0 ] && echo "; $(grep -A2 -m1 'CMake Error' "${LOG}" | tail -1 | cut -c1-140)")"; FAIL=1; fi;;
    esac
}
echo "--- the shipped default and its spellings (TP-3.2: default ON in the chain)"
row default               11111 "${R}"
row pad2-typed-on         11111 "${R}" -DAMINDS_USB_PAD2=ON
row five-typed-on         11111 "${R}" ${U4} -DAMINDS_USB_PAD2=ON
row pad2-typed-off        11110 "${R}" -DAMINDS_USB_PAD2=OFF
echo "--- the chain: PAD2 follows the effective AMINDS_USB_PAD (the RP2040 recipe, TP-3.2, TP-3.5 (a))"
row rp2040                00000 "${R}" -DAMINDS_USB_HOST=OFF
row kbd-off               10000 "${R}" -DAMINDS_USB_KBD=OFF
row ptr-off               11000 "${R}" -DAMINDS_USB_PTR=OFF
row pad-off               11100 "${R}" -DAMINDS_USB_PAD=OFF
echo "--- the refusal R0578-1 (TP-3.3: the Pico path has one player structurally)"
row refuse-pad-off        "REFUSED:R0578: AMINDS_USB_PAD2=ON needs AMINDS_USB_PAD=ON" "${R}" -DAMINDS_USB_PAD=OFF -DAMINDS_USB_PAD2=ON
row refuse-rp2040         "REFUSED:R0578: AMINDS_USB_PAD2=ON needs AMINDS_USB_PAD=ON" "${R}" -DAMINDS_USB_HOST=OFF -DAMINDS_USB_PAD2=ON
echo "--- the feature spellings that keep the USB host (G2-9: they compute PAD2 ON) and their UART forms"
row menu-off              11111 "${R}" -DAMINDS_DISK_MENU=OFF
row xd-off                11111 "${R}" -DAMINDS_EXT_DRIVES=OFF
row menu-off-uart         00000 "${R}" -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF
row xd-off-uart           00000 "${R}" -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF
echo "--- images S excludes: no PAD2 by default (TP-3.5 (c)); the hash image only if typed"
row H                     00000 "${R}" ${H}
row HU                    11110 "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4}
row HU-pad2-typed         11111 "${R}" -DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf ${H} ${U4} -DAMINDS_USB_PAD2=ON
row K                     00000 "${R}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
row C-preflip             00000 "${R}" -DAMINDS_FLIP_CORE=OFF
row usb-probe             00000 "${R}" -DAMINDS_USB_PROBE=ON
row core0-probe           00000 "${R}" -DAMINDS_CORE0_PROBE=ON
row bootstrap-no-rom      00000
echo "  [INFO] ${NROW} configuration rows"
if want_row STALE; then
    cfg stale "${R}" -DAMINDS_USB_PAD2=OFF; s1="$(state)"
    cfg stale "${R}"; s2="$(state)"
    [ "${s1}" = "rc=0 usb=11110 tok=11110 ord=x" ] && [ "${s2}" = "${s1}" ] && rule STALE ok "a directory first configured with -DAMINDS_USB_PAD2=OFF and reconfigured with no option keeps it OFF (${s2}): the value first computed stays (use a fresh, named directory)" \
        || rule STALE bad "first -DAMINDS_USB_PAD2=OFF then nothing: ${s1} -> ${s2}"
fi
if [ "${COMPILE}" -eq 1 ]; then
    for c in menu-off xd-off; do
        want_row "C-${c}" || continue
        case "${c}" in menu-off) a=-DAMINDS_DISK_MENU=OFF;; xd-off) a=-DAMINDS_EXT_DRIVES=OFF;; esac
        cfg "c-${c}" "${R}" "${a}"
        if [ "${RC}" -eq 0 ] && grep -qF -- "-- R0578 usb pad2: ON" "${LOG}" && nice -n 19 cmake --build "${X}/b-c-${c}" -j"${J}" > "${X}/c-${c}.build.log" 2>&1 && [ -f "${X}/b-c-${c}/kernel8.img" ]; then
            rule "C-${c}" ok "${a} with AMINDS_USB_PAD2 ON builds ($(stat -c %s "${X}/b-c-${c}/kernel8.img") B): the macro assumes neither the menu nor the drives (G2-9)"
        else rule "C-${c}" bad "${a} with AMINDS_USB_PAD2 ON does not build ($(grep -m1 -E 'error' "${X}/c-${c}.build.log" 2>/dev/null | cut -c1-160))"; fi
    done
fi
[ "${FAIL}" = 0 ] && echo "check_tp_options: PASS (every row holds)" || echo "check_tp_options: FAIL"
exit "${FAIL}"
