#!/usr/bin/env bash
#
# mutate_wire_h.sh - R0577 Gate 3 (specs/usb_default_switch.md revision 2b, DS-8.5, DS-8.6; RATIFIED by Francesco 2026-12-01): THE DISCRIMINATING POWER OF T-WIRE-H AND T-HU-CAP.
# Both tests read FROZEN code (DS-1.3: R0577 edits none of the bridge, the record, kbd_input.c, usb_*.c, board_hash.c, tools/board_compare.sh), so on the base they PASS by
# design; their red runs are these hand-applied mutants, each ONE anchored edit (the anchor must match exactly once, or the mutant is reported PLANT-FAIL) of a SCRATCH copy
# outside every work tree, the killer being the named test:
#   WH1 the wire body hands the bridge one byte fewer per call (kbd_input.c)                         T-WIRE-H (the captures differ)
#   WH2 the hash image's record sink keys a record one line later on the WIRE path only (kbd_input.c) T-WIRE-H (the captures differ; the wire build's typed golden)
#   WH3 the mouse's floor is not published by core 3 (usb_ptr.c)                                     T-WIRE-H (the captures differ)
#   WH4 a standard pad's switch word is inverted in bit 0 on the pool path (usb_ptr.c, R0576's)      T-WIRE-H (the captures differ)
#   WH5 the shared formatter spells "key make" otherwise (am_input_record.c: BOTH paths alike)       T-WIRE-H (the typed golden: equal captures cannot pass)
#   WH6 board_hash.c does not count a [BI] line in its span (BOTH paths alike)                       T-WIRE-H (the typed golden's bi_count)
#   WH7 core 3's mouse repeat every two seconds, not one (usb_ptr.c; the typed golden has no repeat)  T-WIRE-H (the comparison alone)
#   HC1 board_compare.sh's step 2 reads [USBH] lines into a [BH] span                                T-HU-CAP (usb)
#   HC2 the [BF] step reads [USBH] lines as [BF] lines                                               T-HU-CAP (usb)
#   HC3 a damaged span is reported as a divergence (FAIL) instead of DAMAGED                         T-HU-CAP (usbcut, statcut)
#   HC4 the cut-tail rule is dropped (CT-UNTERMINATED)                                               T-HU-CAP (tail)
# M0 (no mutant) must pass both tests. Usage: bash mutate_wire_h.sh <tree root> <oracle>      exit 0 iff M0 passes and every mutant is KILLED
set -u
R="$(cd "${1:?usage: mutate_wire_h.sh <tree root> <oracle>}" && pwd)"; ORA="${2:?oracle}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0577_mutwh.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}/" in "${R}"/*) echo "[FAIL] the scratch directory is inside the tree"; exit 2;; esac
mkdir -p "${X}/t/releases" "${X}/t/tools"
cp -a "${R}/src" "${R}/include" "${X}/t/"
for d in R0573_USB_Keyboard R0574_USB_Mouse_Joystick R0577_USB_Default_Switch; do mkdir -p "${X}/t/releases/${d}/tests"; cp -a "${R}/releases/${d}/tests/host" "${X}/t/releases/${d}/tests/"; done
cp -a "${R}/tools/board_compare.sh" "${R}/tools/board_compare_exit.sh" "${X}/t/tools/"
T="${X}/t"; H="${T}/releases/R0577_USB_Default_Switch/tests/host"
build() {   # the two T-WIRE-H executables, with the root CMakeLists' host flags (cmake_block_wire.txt)
    local FL="-std=c17 -O0 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -Wno-unused-function"
    local INC="-I${T}/src/hal/rpi4 -I${T}/src/hal/usbhid -I${T}/include -I${T}/releases/R0574_USB_Mouse_Joystick/tests/host -I${T}/releases/R0573_USB_Keyboard/tests/host"
    local U73="${T}/src/hal/rpi4/usb_worker.c ${T}/src/hal/rpi4/usb_xhci.c ${T}/src/hal/rpi4/usb_enum.c ${T}/src/hal/rpi4/usb_hub.c"
    local H73="${T}/src/hal/usbhid/am_hid_report.c ${T}/src/hal/usbhid/am_hid_mount.c ${T}/src/hal/usbhid/am_kbd_state.c ${T}/src/hal/usbhid/am_packetizer.c ${T}/src/hal/usbhid/am_keymap.c ${T}/src/hal/usbhid/am_hostmap.c"
    local I73="${T}/src/hal/am_input_bridge.c ${T}/src/hal/am_input_port.c ${T}/src/hal/am_input_record.c ${T}/src/hal/rpi4/am_disk_select.c ${T}/src/hal/rpi4/am_disk_menu.c"
    local U74="${T}/src/hal/usbhid/am_mouse_report.c ${T}/src/hal/usbhid/am_pad_report.c ${T}/src/hal/usbhid/am_hid_descriptor.c ${T}/src/hal/usbhid/am_pad_quirk.c"
    # shellcheck disable=SC2086
    gcc ${FL} ${INC} -DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1 -DAMINDS_DISK_MENU=1 -DAMINDS_BOARD_HASH=1 -DAMINDS_KICKSTART=1 \
        -o "${X}/wire" "${H}/test_wire_h.c" ${U73} "${T}/src/hal/rpi4/usb_ptr.c" "${T}/src/hal/rpi4/am_hid_select.c" ${H73} ${I73} ${U74} "${T}/src/hal/rpi4/board_hash.c" 2> "${X}/cc.log" || return 1
    # shellcheck disable=SC2086
    gcc ${FL} ${INC} -DAMINDS_DISK_MENU=1 -DAMINDS_BOARD_HASH=1 -DAMINDS_KICKSTART=1 \
        -o "${X}/uart" "${H}/test_wire_h.c" ${H73} ${I73} ${U74} "${T}/src/hal/rpi4/board_hash.c" 2>> "${X}/cc.log" || return 1
}
plant() {   # plant <file> <anchor> <replacement>: exactly one occurrence, or 1
    python3 -I -B - "$1" "$2" "$3" <<'PY'
import sys
p, a, b = sys.argv[1], sys.argv[2].encode().decode("unicode_escape"), sys.argv[3].encode().decode("unicode_escape")
t = open(p, encoding="utf-8").read()
if t.count(a) != 1:
    sys.exit(1)
open(p, "w", encoding="utf-8").write(t.replace(a, b))
PY
}
wire_h() { build || return 2; python3 -I -B "${H}/compare_wire_h.py" "${X}/wire" "${X}/uart" > "${X}/out" 2>&1; }
hu_cap() { build || return 2; HU_TOOLS="${T}/tools" python3 -I -B "${H}/check_hu_cap.py" "${X}/wire" "${ORA}" > "${X}/out" 2>&1; }
KILLED=0; N=0; BAD=0
echo "=== R0577 mutate_wire_h.sh: T-WIRE-H and T-HU-CAP against planted mutants (scratch: ${X}) ==="
if wire_h && hu_cap; then echo "  [PASS] M0 (no mutant): T-WIRE-H and T-HU-CAP pass"; else echo "  [FAIL] M0 (no mutant) fails: $(tail -3 "${X}/out" | tr '\n' ' ')"; BAD=1; fi
mut() {   # mut <name> <test fn> <rel file> <anchor> <replacement> <description>
    local name="$1" fn="$2" f="${T}/$3" desc="$6" rc
    N=$((N + 1))
    cp "${f}" "${X}/keep"
    if ! plant "${f}" "$4" "$5"; then echo "  [FAIL] ${name} PLANT-FAIL: the anchor is not exactly once in $3"; BAD=1; cp "${X}/keep" "${f}"; return; fi
    "${fn}"; rc=$?
    cp "${X}/keep" "${f}"
    if [ "${rc}" -eq 2 ]; then echo "  [FAIL] ${name} VACUOUS: the mutant does not compile ($(head -1 "${X}/cc.log"))"; BAD=1
    elif [ "${rc}" -ne 0 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${name} ${desc}: $(grep -m1 -E '\[FAIL\]' "${X}/out" | sed 's/^ *//' | cut -c1-150)$(grep -q 'T-WIRE-H: the captures differ' "${X}/out" && printf ' | %s' "$(grep -m1 -A2 'T-WIRE-H: the captures differ' "${X}/out" | sed 's/^ *//' | tr '\n' ' ' | cut -c1-260)")"
    else echo "  [FAIL] ${name} SURVIVED: ${desc}"; BAD=1; fi
}
mut WH1 wire_h src/hal/rpi4/kbd_input.c 'for (i = 0u; i < n; i++) {\n        am_input_bridge_byte(&g_bridge, g_usb_cells' 'for (i = 0u; i + 1u < n; i++) {\n        am_input_bridge_byte(&g_bridge, g_usb_cells' "the wire body hands the bridge one byte fewer per call"
mut WH2 wire_h src/hal/rpi4/kbd_input.c '    guest_boundary_key(&field, &at);\n' '    guest_boundary_key(&field, &at);\n#ifdef AM_CORES_USB_KBD\n    at = (uint16_t)(at + 1u);\n#endif\n' "the record sink keys a record one line later on the wire path only"
mut WH3 wire_h src/hal/rpi4/usb_ptr.c 'am_mouse_report_floor(&P.mouse, P.cb, &S);' '(void)0;' "core 3 publishes no mouse floor"
mut WH4 wire_h src/hal/rpi4/usb_ptr.c '    sw = am_pad_report_to_sw(&P.ps[k].map, rep, (uint16_t)n);' '    sw = (uint8_t)(am_pad_report_to_sw(&P.ps[k].map, rep, (uint16_t)n) ^ 1u);' "a pool pad's switch word inverted in bit 0"
mut WH5 wire_h src/hal/am_input_record.c 'put_s(&o, " key make ");' 'put_s(&o, " key mk ");' "the shared formatter changed on both paths alike"
mut WH6 wire_h src/hal/rpi4/board_hash.c '        g_span_bi++;\n' '' "board_hash.c does not count a [BI] line in its span (both paths alike)"
mut WH7 wire_h src/hal/rpi4/usb_ptr.c 'P.next_stat = now + P.stat_period;\n            usbh_ptr_send' 'P.next_stat = now + 2u * P.stat_period;\n            usbh_ptr_send' "core 3's mouse repeat every two seconds, not one (outside the typed golden: the comparison alone)"
mut HC1 hu_cap tools/board_compare.sh '    /^\\[BI\\] / { span = span $0; nbi++;' '    /^\\[BI\\] |^\\[USBH\\] / { span = span $0; nbi++;' "step 2 reads [USBH] lines into a span"
mut HC2 hu_cap tools/board_compare.sh '        /^\\[BF\\] / {\n' '        /^\\[BF\\] |^\\[USBH\\] / {\n' "the [BF] step reads [USBH] lines as [BF] lines"
mut HC3 hu_cap tools/board_compare.sh '    damage:*) DAMAGE="${WHY#damage:}";;' '    damage:*) echo "FAIL at field ${N}: ${WHY#damage:}"; exit 1;;' "a damaged span reported as a divergence"
mut HC4 hu_cap tools/board_compare.sh '    [ "${last}" != "0a" ] || return 1' '    return 1' "the cut-tail rule dropped"
echo "mutate_wire_h: ${KILLED} of ${N} mutants killed$([ "${BAD}" = 0 ] && echo ', M0 passes' || echo ' - FAILURES above')"
[ "${BAD}" = 0 ] && [ "${KILLED}" = "${N}" ]
