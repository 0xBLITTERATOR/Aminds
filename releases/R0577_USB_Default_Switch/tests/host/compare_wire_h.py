#!/usr/bin/env python3
# compare_wire_h.py - R0577 Gate 3, T-WIRE-H (specs/usb_default_switch.md revision 2b, DS-8.5, DS-5.6, DS-5.15; RATIFIED by Francesco 2026-12-01): runs the two builds of
# test_wire_h.c (the WIRE body of kbd_input_poll fed by the core-3 glue; the UART body fed by the Pico's units), each with the hash image's record sink and board_hash.c, and
# compares their UART captures BYTE FOR BYTE: every [BI] line (the shared formatter am_inrec_format) and every [BH] line (bi_count, bi_digest, the fold, the check).
# Each build also checks its own typed golden and its counts (test_wire_h.c). The captures are written to a scratch directory outside every work tree and removed.
# Usage: python3 -I -B compare_wire_h.py <r0577_test_wire_h> <r0577_test_wire_h_uart>      exit 0 PASS, 1 FAIL, 2 usage or a build that could not run
import os, subprocess, sys, tempfile, shutil


def run(exe, out):
    r = subprocess.run([exe, out], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main():
    if len(sys.argv) != 3:
        print("usage: compare_wire_h.py <wire build> <uart build>")
        return 2
    wire, uart = sys.argv[1], sys.argv[2]
    d = tempfile.mkdtemp(prefix="r0577_wire_h.")
    try:
        here = os.path.realpath(d)
        root = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../.."))
        if here.startswith(root + os.sep):
            print("[FAIL] the scratch directory is inside the work tree")
            return 2
        cw, cu = os.path.join(d, "wire.cap"), os.path.join(d, "uart.cap")
        rw, ow = run(wire, cw)
        ru, ou = run(uart, cu)
        sys.stdout.write(ow)
        sys.stdout.write(ou)
        fails = 0
        if rw != 0 or ru != 0:
            print("[FAIL] T-WIRE-H: a build's own checks failed (wire exit %d, uart exit %d)" % (rw, ru))
            fails += 1
        if not (os.path.exists(cw) and os.path.exists(cu)):
            print("[FAIL] T-WIRE-H: a capture is missing")
            return 1
        a, b = open(cw, "rb").read(), open(cu, "rb").read()
        la, lb = a.split(b"\n"), b.split(b"\n")
        nbi = sum(1 for x in la if x.startswith(b"[BI] "))
        nbh = sum(1 for x in la if x.startswith(b"[BH] "))
        nsc = sum(1 for x in la if x.startswith(b"# scenario "))
        if a == b and len(a) > 0:
            print("  [PASS] T-WIRE-H: the two captures are byte-identical: %d bytes, %d scenarios, %d [BI] lines, %d [BH] lines (the UART body and the wire body give the same record)"
                  % (len(a), nsc, nbi, nbh))
        else:
            fails += 1
            scen = "?"
            for i in range(max(len(la), len(lb))):
                x = la[i] if i < len(la) else b"<end>"
                y = lb[i] if i < len(lb) else b"<end>"
                if x.startswith(b"# scenario "):
                    scen = x[11:].decode("ascii", "replace")
                if x != y:
                    print("  [FAIL] T-WIRE-H: the captures differ (%d vs %d bytes); first at line %d, scenario %s:\n      wire: %r\n      uart: %r"
                          % (len(a), len(b), i + 1, scen, x, y))
                    break
        print("[%s] T-WIRE-H" % ("FAIL" if fails else "PASS"))
        return 1 if fails else 0
    finally:
        shutil.rmtree(d, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
