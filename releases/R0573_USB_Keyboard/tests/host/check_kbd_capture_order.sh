#!/usr/bin/env bash
#
# check_kbd_capture_order.sh - R0573 Gate 3 (KB-13.3, KB-13.5; mutants M23, M23b of mutate_usbkbd.sh): the status line's captures are read ONCE, in the stated order, BEFORE the first
# uart0_puts of ks_on_status (uart0_puts calls the wait hook, which drains the wire inside the line): in main.c's ks_on_status the three capture statements (usb0_kb_capture(); wire_rd_cap = ...;
# kb_cap = ...;) come in that order and before the first uart0_puts of the function; in usb_boot.c's usb0_kb_capture the stat snapshot, then rd, then wr (the ldar). Source rows (main.c is not
# compiled by a host test). --selftest plants both mutants in memory and requires the check to fail.
# Usage: bash check_kbd_capture_order.sh [--selftest] [<repo-root>]        exit 0 iff the rows hold
set -u
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ROOT="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
exec python3 -I -B - "${ROOT}" "${SELF}" <<'PY'
import re, sys
root, self_ = sys.argv[1], sys.argv[2] == "1"
def rd(p): return open(root + "/" + p, encoding="utf-8", errors="replace").read()
def check(main, boot):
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
    return bad
main, boot = rd("src/hal/rpi4/main.c"), rd("src/hal/rpi4/usb_boot.c")
bad = check(main, boot)
for m in bad: print("[FAIL] " + m)
if not bad: print("[PASS] KB-13.3: the captures are read once, in order, before the first uart0_puts of ks_on_status; usb0_kb_capture reads rd, then wr")
if self_:
    cap = "    usb0_kb_capture();\n    wire_rd_cap = kbd_input_wire_rd();\n    kb_cap = *kbd_input_bridge();\n"
    m1 = main.replace(cap, "", 1).replace("    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n#ifdef AM_CORES_FLIP", "    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n" + cap + "#ifdef AM_CORES_FLIP", 1)
    r1 = "    usb0_kb_rd = g_usb_cells.kbr.rd;\n    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n"
    r2 = "    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n    usb0_kb_rd = g_usb_cells.kbr.rd;\n"
    ok = bool(check(m1, boot)) and bool(check(main, boot.replace(r1, r2, 1))) and m1 != main and boot.replace(r1, r2, 1) != boot and not bad
    print("[%s] selftest: the capture after the first puts, and wr before rd, each fail the check" % ("PASS" if ok else "FAIL"))
    sys.exit(0 if ok else 1)
sys.exit(1 if bad else 0)
PY
