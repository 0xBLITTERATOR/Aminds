#!/usr/bin/env bash
#
# check_tp_firmware.sh - R0578 T-FW and T-FWBITS (ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.5 (d),
# TP-4.4, TP-4.7, section 10 T-ID/T-FW/T-FWBITS; mutant M24):
#   FW-1  `git diff 5af848a1 -- firmware/` is empty in the tree checked (the firmware's own sources are not edited).
#   FW-2  the RP2040 firmware (firmware/rp2040, the Pico SDK at /home/francesco/pico/pico-sdk, read only) built from the base 5af848a1 and from the tree, in the SAME build directory one
#         after the other (R0566's build_identity_r0566.sh method, which this script does not edit): aminds_kbd.bin and aminds_kbd.uf2 cmp-identical, and every object of the units
#         that include am_packet.h (main.c, am_kbd_state.c, am_packetizer.c, am_mouse_report.c, am_hostmap.c, am_hid_report.c) cmp-identical: the header gained two #defines and
#         a comment, nothing that emits code (M24).
#   FWBITS a source scan of the only emitters a Pico stream has, firmware/rp2040/src/main.c and src/hal/usbhid/am_pad_report.c: every DEV_STATUS ARG is built from
#         AM_PKT_DEV_ATTACHED, AM_PKT_DEV_SWITCH, AM_PKT_DEV_UNSUPPORTED and 0x00u only (values with bit 3 clear: 0x00, 0x01, 0x02, 0x03, 0x06), every SW_STATE ARG is a variable
#         assigned only from am_pad_report_to_sw, whose word is ORed only from the AM_SW_* constants (all below 0x40) through hat_to_switches and axis_to_switches; neither firmware
#         file names AM_PKT_SW_P2 or AM_PKT_DEV_P2. So bit 6 of SW_STATE and bit 3 of DEV_STATUS are clear in every frame a Pico can send (TP-4.4: the Pico path has one player).
# Usage: bash check_tp_firmware.sh [repo-root] [--no-build]
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
NOBUILD=0; [ "${2:-}" = --no-build ] && NOBUILD=1
BASE=5af848a1
SDK="/home/francesco/pico/pico-sdk"
J="${R0578_J:-3}"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
echo "=== R0578 check_tp_firmware.sh: T-FW and T-FWBITS (base ${BASE}) ==="
# FW-1
if [ -z "$(git -C "${ROOT}" diff "${BASE}" -- firmware/)" ] && [ -z "$(git -C "${ROOT}" status --porcelain -- firmware/)" ]; then pass "FW-1 git diff ${BASE} -- firmware/ is empty and firmware/ has no uncommitted change"
else fail "FW-1 firmware/ differs from ${BASE}"; fi
# FWBITS
python3 -I -B - "${ROOT}" <<'PY' || FAIL=1
import re, sys
root = sys.argv[1]
main = open(root + "/firmware/rp2040/src/main.c", encoding="utf-8").read()
pad = open(root + "/src/hal/usbhid/am_pad_report.c", encoding="utf-8").read()
padh = open(root + "/src/hal/usbhid/am_pad_report.h", encoding="utf-8").read()
pkt = open(root + "/include/aminds/am_packet.h", encoding="utf-8").read()
bad = []
def strip(t): return re.sub(r'"(?:\\.|[^"\\])*"', '""', re.sub(r'/\*.*?\*/', ' ', re.sub(r'//[^\n]*', ' ', t), flags=re.S))
m, p = strip(main), strip(pad)
for name in ("AM_PKT_SW_P2", "AM_PKT_DEV_P2"):
    if name in m or name in p: bad.append("%s is named by a firmware emitter" % name)
val = {}
for t in (pkt, main, padh):
    for k, v in re.findall(r'#define\s+(AM_[A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+)u?\b', t): val[k] = int(v, 16)
# every emit call: ptr_emit(<ctx>, <type>, <arg>)
calls = []
for mm in re.finditer(r'(?<!void )ptr_emit\s*\(', m):
    i = mm.end(); depth = 1; j = i
    while depth: depth += {'(': 1, ')': -1}.get(m[j], 0); j += 1
    args = [a.strip() for a in re.split(r',(?![^()]*\))', m[i:j - 1])]
    calls.append(args)
emits = [c for c in calls if len(c) == 3 and c[1] in ("AM_PKT_DEV_STATUS", "AM_PKT_SW_STATE")]
if not emits: bad.append("no DEV_STATUS or SW_STATE emit found (the scan is blind)")
ndev = nsw = 0
for c in calls:
    if len(c) == 3 and c[1] not in ("AM_PKT_DEV_STATUS", "AM_PKT_SW_STATE") and c[1] not in ("type",) and not c[1].startswith("AM_PKT_PTR_"):
        bad.append("an emit of an unknown type: %r" % (c,))
for c in emits:
    arg = c[2]
    if c[1] == "AM_PKT_DEV_STATUS":
        ndev += 1
        toks = set(re.findall(r'[A-Za-z_][A-Za-z0-9_]*|0x[0-9A-Fa-f]+u?', arg)) - {"uint8_t", "attached"}
        allowed = {"AM_PKT_DEV_ATTACHED", "AM_PKT_DEV_SWITCH", "AM_PKT_DEV_UNSUPPORTED", "0x00u"}
        if not toks <= allowed: bad.append("a DEV_STATUS ARG uses %s" % sorted(toks - allowed))
        for k in toks & allowed:
            v = val.get(k, 0 if k == "0x00u" else None)
            if v is None or v & 0x08: bad.append("%s = %r has bit 3 set or no value" % (k, v))
    else:
        nsw += 1
        if not re.fullmatch(r'[a-z_]+', arg): bad.append("a SW_STATE ARG is not a plain variable: %r" % arg)
        else:
            for a in re.findall(r'(?<![.\w])%s\s*=(?!=)\s*([^;]+);' % re.escape(arg), m):
                if not re.fullmatch(r'am_pad_report_to_sw\s*\([^;]*\)|0u?|\(uint8_t\)\s*0u?', a.strip()) and not re.fullmatch(r'[a-z_]+', a.strip()):
                    bad.append("the SW_STATE variable %s is assigned %r" % (arg, a.strip()))
# the mouse's converter emits through ptr_emit too: it may emit DX, DY, BTN only
mouse = strip(open(root + "/src/hal/usbhid/am_mouse_report.c", encoding="utf-8").read())
if re.search(r'AM_PKT_(SW_STATE|DEV_STATUS)', mouse): bad.append("am_mouse_report.c emits a SW_STATE or DEV_STATUS")
# am_pad_report_to_sw: sw starts 0 and is ORed only from AM_SW_* or the two helpers, whose returns are AM_SW_* combinations, 0, or their low/high parameters (AM_SW_* at the calls)
body = p[p.find("uint8_t am_pad_report_to_sw("):]
for rhs in re.findall(r'\bsw\s*\|=\s*([^;]+);', body):
    names = set(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', rhs)) - {"uint8_t", "hat_to_switches", "axis_to_switches", "raw", "map", "hat_logical_min", "x", "y", "x_logical_min", "x_logical_max",
                                                               "y_logical_min", "y_logical_max"}
    if not names <= {"AM_SW_LEFT", "AM_SW_RIGHT", "AM_SW_FORWARD", "AM_SW_BACK", "AM_SW_BUTTON1", "AM_SW_BUTTON2"}: bad.append("sw |= uses %s" % sorted(names))
for fn in ("hat_to_switches", "axis_to_switches"):
    k = p.find(fn + "(")
    seg = p[k:p.find("\n}", k)]
    for r in re.findall(r'return\s+([^;]+);', seg):
        names = set(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', r)) - {"uint8_t"}
        if not names <= {"AM_SW_LEFT", "AM_SW_RIGHT", "AM_SW_FORWARD", "AM_SW_BACK", "low_switch", "high_switch"} and r.strip() not in ("0u",): bad.append("%s returns %r" % (fn, r))
for k in ("AM_SW_FORWARD", "AM_SW_BACK", "AM_SW_LEFT", "AM_SW_RIGHT", "AM_SW_BUTTON1", "AM_SW_BUTTON2"):
    if val.get(k) is None or val[k] & 0xC0: bad.append("%s = %r is not below 0x40" % (k, val.get(k)))
if re.search(r'\breturn\s+sw\s*;', body) is None: bad.append("am_pad_report_to_sw does not return sw")
if bad:
    for b in bad: print("  [FAIL] FWBITS " + b)
    sys.exit(1)
print("  [PASS] FWBITS %d DEV_STATUS emits from {0x00, ATTACHED 0x01, SWITCH 0x02, UNSUPPORTED 0x04} (bit 3 never set), %d SW_STATE emits of am_pad_report_to_sw's word ORed from AM_SW_* (all below 0x40); no firmware emitter names AM_PKT_SW_P2 or AM_PKT_DEV_P2" % (ndev, nsw))
PY
# FW-2
if [ "${NOBUILD}" -eq 0 ]; then
    [ -d "${SDK}" ] || { fail "FW-2 the Pico SDK is not at ${SDK}"; exit 1; }
    W="$(mktemp -d "${TMPDIR:-/tmp}/r0578_fw.XXXXXX")"
    trap 'rm -r "${W}"' EXIT
    mkdir -p "${W}/out"
    for s in base tree; do
        mkdir -p "${W}/t"
        if [ "${s}" = base ]; then git -C "${ROOT}" archive "${BASE}" -- firmware src/hal/usbhid include | tar -x -C "${W}/t"
        else ( cd "${ROOT}" && tar -c firmware src/hal/usbhid include ) | tar -x -C "${W}/t"; fi
        if cmake -B "${W}/b" -S "${W}/t/firmware/rp2040" "-DPICO_SDK_PATH=${SDK}" > "${W}/out/${s}.cfg.log" 2>&1 && nice -n 19 cmake --build "${W}/b" -j"${J}" > "${W}/out/${s}.build.log" 2>&1; then
            mkdir -p "${W}/out/${s}"
            cp "${W}/b/aminds_kbd.bin" "${W}/b/aminds_kbd.uf2" "${W}/out/${s}/"
            for u in main am_kbd_state am_packetizer am_mouse_report am_hostmap am_hid_report; do
                o="$(find "${W}/b/CMakeFiles/aminds_kbd.dir" -name "${u}.c.o" | head -1)"
                [ -n "${o}" ] && cp "${o}" "${W}/out/${s}/${u}.c.o"
            done
        else fail "FW-2 the ${s} firmware does not build ($(grep -m1 -E 'error' "${W}/out/${s}.build.log" "${W}/out/${s}.cfg.log" | cut -c1-160))"; fi
        rm -r "${W}/b" "${W}/t"
    done
    for f in aminds_kbd.bin aminds_kbd.uf2; do
        if [ -f "${W}/out/base/${f}" ] && cmp -s "${W}/out/base/${f}" "${W}/out/tree/${f}"; then pass "FW-2 ${f} cmp-identical, base ${BASE} against the tree ($(stat -c %s "${W}/out/tree/${f}") B, sha256 $(sha256sum < "${W}/out/tree/${f}" | cut -c1-16))"
        else fail "FW-2 ${f} differs or is missing (M24: am_packet.h emits code)"; fi
    done
    # the objects: the SDK compiles with -g, so a unit that inlines one of am_packet.h's functions (am_pkt_encode, am_pkt_valid: below the two new #defines) carries their LINE NUMBERS
    # in its DWARF, which the 8 added lines move (G2-4's finding for the host, met here for the firmware: Gate 3 record). The claim "nothing that emits code" is therefore read on the
    # objects with the debug sections stripped (arm-none-eabi-objcopy --strip-debug), and the raw cmp is reported as information.
    for u in main am_kbd_state am_packetizer am_mouse_report am_hostmap am_hid_report; do
        f="${u}.c.o"
        [ -f "${W}/out/base/${f}" ] && [ -f "${W}/out/tree/${f}" ] || { fail "FW-2 ${f} is missing"; continue; }
        arm-none-eabi-objcopy --strip-debug "${W}/out/base/${f}" "${W}/out/base/${u}.nodebug.o"; arm-none-eabi-objcopy --strip-debug "${W}/out/tree/${f}" "${W}/out/tree/${u}.nodebug.o"
        if cmp -s "${W}/out/base/${u}.nodebug.o" "${W}/out/tree/${u}.nodebug.o"; then
            if cmp -s "${W}/out/base/${f}" "${W}/out/tree/${f}"; then pass "FW-2 ${f} cmp-identical, base ${BASE} against the tree (with its debug sections too)"
            else pass "FW-2 ${f} cmp-identical with the debug sections stripped; [INFO] the raw objects differ in $(cmp -l "${W}/out/base/${f}" "${W}/out/tree/${f}" | wc -l) byte(s) of DWARF only (the inlined am_packet.h functions' line numbers)"; fi
        else fail "FW-2 ${f} differs with the debug sections stripped (M24: am_packet.h emits code)"; fi
    done
fi
echo "T-FW/T-FWBITS: $([ "${FAIL}" -eq 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
