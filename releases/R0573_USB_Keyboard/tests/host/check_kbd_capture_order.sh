#!/usr/bin/env bash
#
# check_kbd_capture_order.sh - R0573 Gate 3 (KB-13.3, KB-13.5; mutants M23, M23b of mutate_usbkbd.sh): the status line's captures are read ONCE, in the stated order, BEFORE the first
# uart0_puts of ks_on_status (uart0_puts calls the wait hook, which drains the wire inside the line): in main.c's ks_on_status the three capture statements (usb0_kb_capture(); wire_rd_cap = ...;
# kb_cap = ...;) come in that order and before the first uart0_puts of the function; in usb_boot.c's usb0_kb_capture the stat snapshot, then rd, then wr (the ldar).
# Gate 3b (spec section 21 N-8; mutants M85-M88): in kbd_input.c the flag g_wire_live is set by the LAST statement of kbd_input_init (after the bridge, the menu: nothing of the init reads the wire,
# so a set at the top is the same on the host and a wrong order on the board) and kbd_input_poll's wire body tests it before the bridge is fed. Source rows (main.c is not compiled by a host test).
# --selftest plants the mutants in memory and requires the check to fail.
# Usage: bash check_kbd_capture_order.sh [--selftest] [<repo-root>]        exit 0 iff the rows hold
set -u
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
exec python3 -I -B - "${ROOT}" "${SELF}" <<'PY'
import re, sys
root, self_ = sys.argv[1], sys.argv[2] == "1"
def rd(p): return open(root + "/" + p, encoding="utf-8", errors="replace").read()
def check(main, boot, ki):
    bad = []
    a = main.index("static void ks_on_status(void *ctx, uint64_t seconds)")
    body = main[a:a + 20000]
    i1 = body.find("usb0_kb_capture();"); i2 = body.find("wire_rd_cap = kbd_input_wire_rd();"); i3 = body.find("kb_cap = *kbd_input_bridge();"); ip = body.find("uart0_puts(")
    if min(i1, i2, i3, ip) < 0: bad.append("a capture statement or the first uart0_puts of ks_on_status is not found")
    else:
        if not (i1 < i2 < i3): bad.append("the captures are not in the order stat snapshot, wire_rd, bridge")
        if not (i3 < ip): bad.append("a capture comes after the first uart0_puts of ks_on_status (the wait hook may drain the wire inside the line)")
    b = boot.index("void usb0_kb_capture(void)")
    cap = boot[b:b + 600]
    j1 = cap.find("usb0_read_stat("); j2 = cap.find("usb0_kb_rd = g_usb_cells.kbr.rd;"); j3 = cap.find("usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);")
    if min(j1, j2, j3) < 0 or not (j1 < j2 < j3): bad.append("usb0_kb_capture: not stat snapshot, then rd, then wr (the ldar)")
    a = ki.find("void kbd_input_init(am_kbd_model_t *model)\n{")
    e = ki.find("\n}\n", a) if a >= 0 else -1
    body = ki[a:e] if e > 0 else ""
    tail = body.rstrip().split("\n")[-3:]
    if a < 0 or e < 0 or len(tail) < 3 or "g_wire_live = 1u;" not in body or body.count("g_wire_live") != 1:
        bad.append("kbd_input_init: g_wire_live is not set exactly once")
    elif tail[1].strip() != "g_wire_live = 1u;" or tail[2].strip() != "#endif":
        bad.append("kbd_input_init: the set of g_wire_live is not its last statement (N-8)")
    p0 = ki.find("void kbd_input_poll(void)")
    pb = ki[p0:p0 + 1400] if p0 >= 0 else ""
    k1 = pb.find("if (!g_wire_live)"); k2 = pb.find("am_input_bridge_byte(")
    if k1 < 0 or k2 < 0 or not (k1 < k2):
        bad.append("kbd_input_poll: the wire body does not test g_wire_live before it feeds the bridge (N-8)")
    return bad
main, boot, ki = rd("src/hal/rpi4/main.c"), rd("src/hal/rpi4/usb_boot.c"), rd("src/hal/rpi4/kbd_input.c")
bad = check(main, boot, ki)
for m in bad: print("[FAIL] " + m)
if not bad: print("[PASS] KB-13.3: the captures are read once, in order, before the first uart0_puts of ks_on_status; usb0_kb_capture reads rd, then wr; N-8: g_wire_live is the last statement of kbd_input_init and tested before the drain feeds the bridge")
if self_:
    cap = "    usb0_kb_capture();\n    wire_rd_cap = kbd_input_wire_rd();\n    kb_cap = *kbd_input_bridge();\n"
    m1 = main.replace(cap, "", 1).replace("    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n#ifdef AM_CORES_FLIP", "    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n" + cap + "#ifdef AM_CORES_FLIP", 1)
    r1 = "    usb0_kb_rd = g_usb_cells.kbr.rd;\n    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n"
    r2 = "    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n    usb0_kb_rd = g_usb_cells.kbr.rd;\n"
    set_ = "    g_wire_live = 1u;\n#endif\n}\n"
    top = "void kbd_input_init(am_kbd_model_t *model)\n{\n"
    k_early = ki.replace(set_, "#endif\n}\n", 1).replace(top, top + "    g_wire_live = 1u;\n", 1)
    k_notest = ki.replace("    if (!g_wire_live) {", "    if (0) {", 1)
    k_noset = ki.replace(set_, "#endif\n}\n", 1)
    ok = bool(check(m1, boot, ki)) and bool(check(main, boot.replace(r1, r2, 1), ki)) and m1 != main and boot.replace(r1, r2, 1) != boot and not bad
    ok = ok and bool(check(main, boot, k_early)) and bool(check(main, boot, k_notest)) and bool(check(main, boot, k_noset)) and k_early != ki and k_notest != ki and k_noset != ki
    print("[%s] selftest: the capture after the first puts, wr before rd, the flag set at the top of kbd_input_init, not tested in the poll, or never set, each fail the check" % ("PASS" if ok else "FAIL"))
    sys.exit(0 if ok else 1)
sys.exit(1 if bad else 0)
PY
