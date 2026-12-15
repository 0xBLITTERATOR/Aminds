#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_ext_drives_default.sh - R0572 T-DEFAULT (ADR-0091 Amendment A1.2, RATIFIED by Francesco 2026-11-25; specs/external_drives_menu.txt 9.1, 9.2, 14.7):
# THE COMPUTED DEFAULT OF AMINDS_EXT_DRIVES.
#   DF1 the text: src/hal/rpi4/CMakeLists.txt computes `_aminds_xd_default` from exactly the spec's fifteen terms (the ROM, the default layout, and the thirteen
#       NOT terms incl. AMINDS_USB_HOST and not AMINDS_BOARD_HASH, AMINDS_CORE0_PROBE, AMINDS_USB_PROBE); the option takes ${_aminds_xd_default}; ONE declaration
#       of the option; it is declared ABOVE the freeze of `_img_cfg` (the add_compile_definitions that freezes AMINDS_IMAGE_CONFIG: the comment's own warning);
#       the old declaration (OFF) is gone
#   DF2 the matrix, configured and never built, in scratch directories outside every work tree: ON for F, H, the core-0-probe image and the USB-probe image;
#       OFF for the calibration image, no ROM, a non-default layout, and every research or bench term that a ROM configuration allows (each in turn), and for the
#       USB host; the banner token `ext-drives=on` on exactly the ON images, after disk-menu=on and before disk=
#   DF3 the refusals: the explicit XD with the USB host is refused with its message; the explicit XD with the menu is NOT (R0571-1 lifted)
# [AMENDED BY NAME at R0577's Gate 3, 2026-12-01 (ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; spec usb_default_switch.md section 7 item 3, DS-3.6): the fourteenth term,
#  NOT AMINDS_USB_HOST, is gone with R0572-1 (the shipped image is the pair). DF1 reads THIRTEEN terms (was fourteen, the last NOT AMINDS_USB_HOST) and its rule "the declaration is below AMINDS_USB_HOST's" is RETIRED
#  with the term (A2.1: the declaration may stay where it is); DF2's row `usb-host` now expects ON (was OFF) and `xd-with-usb-host` now expects ON (was REFUSED by R0572-1). DF3, the banner-order rule, is
#  unchanged. The text above is kept; this file's frozen record of R0572 is not edited.]
# Environment: XD_ROOT (the tree to check), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN.     Usage: bash check_ext_drives_default.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${XD_ROOT:-${HERE}/../../../..}" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-$(ls -d "${HOME}"/.local/opt/arm-gnu-toolchain-15.2.rel1-*/bin | head -1)}"
export PATH="${TCB}:${PATH}"
CML="${ROOT}/src/hal/rpi4/CMakeLists.txt"
TCF="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
FAIL=0
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0572_dflt.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the work tree"; exit 2;; esac
echo "=== R0572 check_ext_drives_default.sh: the computed default of AMINDS_EXT_DRIVES (ADR-0091 A1.2, spec 9.1) ==="

# ---------------------------------------------------------------- DF1
python3 -I -B - "${CML}" > "${X}/df1.out" 2>&1 <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
bad = []
m = re.search(r'set\(_aminds_xd_default OFF\)\nif\((.*?)\)\n    set\(_aminds_xd_default ON\)\nendif\(\)', t, re.S)
if not m:
    bad.append("the computed-default block is not found")
else:
    terms = [x for x in re.split(r'\s+AND\s+', re.sub(r'\s+', ' ', m.group(1)).strip())]
    want = ["AMINDS_KICKSTART_ROM", 'AMINDS_LAYOUT STREQUAL "default"', "NOT AMINDS_FLIP_CAL", "NOT AMINDS_SMP_BARRIER", "NOT AMINDS_SMP_FAULT_TEST",
            "NOT AMINDS_SUBSTRATE_PROBE", "NOT AMINDS_ENGINE_PROFILE", "NOT AMINDS_VSYNC_ALIGN", "NOT AMINDS_CORES_K", "NOT AMINDS_CORES_FORCE_WAIT",
            "NOT AMINDS_NO_MUSIC", "NOT AMINDS_BRINGUP_STAGES", "NOT AMINDS_VSYNC_PROBE"]   # [R0577 (ADR-0091 A2.1), 2026-12-01: "NOT AMINDS_USB_HOST" removed - thirteen terms]
    if terms != want:
        bad.append("the terms are %r, want %r" % (terms, want))
    for forbidden in ("AMINDS_BOARD_HASH", "AMINDS_CORE0_PROBE", "AMINDS_USB_PROBE", "AMINDS_SMP "):
        if forbidden in m.group(1):
            bad.append("%s must not be a term" % forbidden)
decl = [mm.start() for mm in re.finditer(r'^option\(AMINDS_EXT_DRIVES ', t, re.M)]
if len(decl) != 1:
    bad.append("%d declarations of the option, want 1" % len(decl))
else:
    if not re.search(r'^option\(AMINDS_EXT_DRIVES "[^\n]*" \$\{_aminds_xd_default\}\)$', t[decl[0]:].split("\n", 1)[0], re.M):
        bad.append("the option does not take ${_aminds_xd_default}")
    freeze = t.index("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
    if not decl[0] < freeze:
        bad.append("the declaration is below the freeze of _img_cfg (the comment's own warning)")
    # [R0577 (ADR-0091 A2.1), 2026-12-01: RETIRED with the term - "the declaration is below AMINDS_USB_HOST's, which its default names"; the default no longer names the host]
if 'if(AMINDS_EXT_DRIVES)\n    string(APPEND _img_cfg " ext-drives=on")' not in t:
    bad.append("the banner token's block is missing")
if 'string(APPEND _img_cfg " ext-drives=on")' in t and t.index('string(APPEND _img_cfg " ext-drives=on")') > t.index('string(APPEND _img_cfg " disk=${AMINDS_DISK_IMAGE}")'):
    bad.append("the banner token is after disk=")
if re.search(r'^if\(AMINDS_EXT_DRIVES AND AMINDS_DISK_MENU\)', t, re.M):
    bad.append("R0571-1 (the refusal of XD with the menu) is still there")
print("\n".join(bad) if bad else "ok")
sys.exit(1 if bad else 0)
PY
if [ $? -eq 0 ]; then rule DF1 ok "the thirteen terms in order (R0577: NOT AMINDS_USB_HOST gone), none of BOARD_HASH/CORE0_PROBE/USB_PROBE/SMP, ONE declaration taking the computed default, above the freeze of _img_cfg (R0577: the rule below-USB_HOST retired), the token's block before disk=, R0571-1 gone"
else rule DF1 bad "$(cat "${X}/df1.out")"; fi

# ---------------------------------------------------------------- DF2, DF3
cfg() {   # cfg <label> <args...>: configure only; sets RC, OUT
    rm -rf "${X}/b-$1"; local l="$1"; shift
    OUT="$(cmake -B "${X}/b-${l}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TCF}" -DAMINDS_IMAGE_NAME=r0572-dflt "$@" 2>&1)"; RC=$?
}
BADN=0; BADL=""; N=0
while IFS='|' read -r lab exp args; do
    [ -z "${lab}" ] && continue
    N=$((N + 1))
    cfg "${lab}" ${args}   # R0592 (ADR-0097): the row text is the configure arguments as they stand (the option is a boolean, no ROM path)
    ws="$(printf '%s\n' "${OUT}" | grep -m1 'R0572 ext drives:' | sed 's/.*ext drives: //')"
    tok=""; printf '%s\n' "${OUT}" | grep -m1 'R0460 image name' | grep -q ' ext-drives=on ' && tok=on
    case "${exp}" in
        ON)  [ "${RC}" -eq 0 ] && [ "${ws}" = ON ] && [ "${tok}" = on ] || { BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; '${ws}', token '${tok}'; want ON)"; };;
        OFF) [ "${RC}" -eq 0 ] && [ "${ws}" = OFF ] && [ -z "${tok}" ] || { BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; '${ws}', token '${tok}'; want OFF)"; };;
        REFUSED:*) msg="${exp#REFUSED:}"; if [ "${RC}" -ne 0 ] && printf '%s' "${OUT}" | grep -qF -- "${msg}"; then :; else BADN=$((BADN + 1)); BADL="${BADL} ${lab}(rc ${RC}; want refusal '${msg:0:50}')"; fi;;
    esac
done <<TABLE
F|ON|-DAMINDS_KICKSTART_ROM=ON
F-explicit-OFF|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_EXT_DRIVES=OFF
H|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON
core0-probe|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_CORE0_PROBE=ON
usb-probe|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_USB_PROBE=ON
calibration|OFF|-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON
no-rom|OFF|
smp-off-ks|OFF|-DAMINDS_SMP=OFF
layout-pin|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_LAYOUT=pin
layout-align64|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_LAYOUT=align64
smp-barrier|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_BARRIER=ON
smp-fault-test|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_FAULT_TEST=ON
vsync-align|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_ALIGN=ON
vsync-probe|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_VSYNC_PROBE=ON
cores-k|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
cores-force-wait|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON
no-music|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_NO_MUSIC=ON
bringup|OFF|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_BRINGUP_STAGES=ON
usb-host|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_USB_HOST=ON
xd-explicit-ON-no-rom|OFF|-DAMINDS_EXT_DRIVES=OFF
xd-with-menu|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=ON
xd-without-menu|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_EXT_DRIVES=ON -DAMINDS_DISK_MENU=OFF
xd-with-usb-host|ON|-DAMINDS_KICKSTART_ROM=ON -DAMINDS_EXT_DRIVES=ON -DAMINDS_USB_HOST=ON
TABLE
if [ "${BADN}" -eq 0 ]; then rule DF2 ok "${N} configurations configured as declared: ON for F, H (the board hash is not a deny term), the core-0-probe and USB-probe images, and with the menu on or off; OFF for the calibration image, no ROM, a non-default layout, each research and bench term in turn; R0577: ON with the USB host typed, the explicit XD with the USB host ON (R0572-1 deleted); the banner token on exactly the ON images"
else rule DF2 bad "${BADN} of ${N} differ:${BADL}"; fi

# the banner token's place: after disk-menu=on, before disk=
cfg order -DAMINDS_KICKSTART_ROM=ON
if printf '%s\n' "${OUT}" | grep -m1 'R0460 image name' | grep -q ' disk-menu=on .*ext-drives=on disk=' ; then rule DF3 ok "the banner token sits after disk-menu=on and before disk= ($(printf '%s\n' "${OUT}" | grep -m1 'R0460 image name' | sed 's/.*\[//; s/\].*//'))"
else rule DF3 bad "the token's place is wrong: $(printf '%s\n' "${OUT}" | grep -m1 'R0460 image name')"; fi
[ "${FAIL}" = 0 ] && echo "check_ext_drives_default: PASS" || echo "check_ext_drives_default: FAIL"
exit "${FAIL}"
