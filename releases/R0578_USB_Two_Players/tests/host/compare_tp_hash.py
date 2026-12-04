#!/usr/bin/env python3
"""compare_tp_hash.py - R0578 Gate 3 (specs/usb_two_players.txt revision 4, TP-5.10, section 10 T-HASH (a), T-WIREBITS' macro-off line; ADR-0069 Amendment A2, RATIFIED 2026-12-03).

Runs test_tp_hash built against the DEFAULT libraries (R0577's model, bridge and port) and against this release's TP variants (AM_CORES_USB_PAD2) and requires:
  - the model hash after each of the 1,000 streams over G2-16's domain EQUAL, line for line (a run with no second player hashes exactly as R0577's);
  - the streams exercised what they claim: SEQ gaps and refusals occurred (the refusal counts may differ: a TP SW 0x40 pushed into a closed port is refused too, never fewer);
  - the gap line: the default bridge emits "BTN00 SW00" then the frame (unchanged), the TP bridge "BTN00 SW00 SW40" then the frame (TP-6.1).
Gate 3 record: the first run of this script expected the gap line without the frame that follows the gap and compared the refusal counts; both were test-authoring defects (fixed here).
Usage: compare_tp_hash.py <default-binary> <tp-binary> [streams]
"""
import subprocess
import sys


def run(binary, n):
    out = subprocess.run([binary, str(n)], capture_output=True, text=True, check=True).stdout.splitlines()
    return out


def main():
    if len(sys.argv) < 3:
        print("usage: compare_tp_hash.py <default-binary> <tp-binary> [streams]")
        return 2
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 1000
    a, b = run(sys.argv[1], n), run(sys.argv[2], n)
    bad = 0
    ga = [l for l in a if l.startswith("gap: ")]
    gb = [l for l in b if l.startswith("gap: ")]
    if ga != ["gap: BTN00 SW00 EV00 "]:
        print("[FAIL] the default bridge's gap clear changed: %r" % ga)
        bad += 1
    else:
        print("[PASS] the default bridge's gap clear is BTN 0, SW 0 (unchanged), then the frame after the gap (EV00, the DX)")
    if gb != ["gap: BTN00 SW00 SW40 EV00 "]:
        print("[FAIL] the TP bridge's gap clear is %r, want BTN 0, SW 0, SW 0x40 (TP-6.1)" % gb)
        bad += 1
    else:
        print("[PASS] the TP bridge's gap clear is BTN 0, SW 0, SW 0x40 in that order")
    sa = [l for l in a if l.startswith("stream ")]
    sb = [l for l in b if l.startswith("stream ")]
    if len(sa) != n or len(sb) != n:
        print("[FAIL] streams: default %d, TP %d, want %d" % (len(sa), len(sb), n))
        bad += 1
    # the hash and the field count must be equal; the refusal counts may differ: a TP bridge's SW 0x40 pushed into a CLOSED port is one more refusal (the port's counter, not the model)
    key = lambda l: l.split(" gaps ")[0]
    diff = [(x, y) for x, y in zip(sa, sb) if key(x) != key(y)]
    more = sum(1 for x, y in zip(sa, sb) if int(y.split(" refused ")[1]) < int(x.split(" refused ")[1]))
    if more:
        print("[FAIL] %d streams: the TP port refused FEWER events than the default one" % more)
        bad += 1
    for x, y in diff[:5]:
        print("[FAIL] default: %s\n       TP:      %s" % (x, y))
    if diff:
        print("[FAIL] %d of %d streams hash differently" % (len(diff), n))
        bad += 1
    else:
        print("[PASS] %d streams over the domain: the TP model's hash equals the default model's in every one" % len(sa))
    gaps = sum(int(l.split(" gaps ")[1].split()[0]) for l in sa)
    refused = sum(int(l.split(" refused ")[1].split()[0]) for l in sa)
    if gaps == 0 or refused == 0:
        print("[FAIL] the streams did not exercise the gap clear (%d) or the recovery (%d)" % (gaps, refused))
        bad += 1
    else:
        print("[PASS] the streams exercised %d SEQ gaps and %d refusals (the places the consumers emit SW 0x40)" % (gaps, refused))
    print("T-HASH (a): %s" % ("PASS" if bad == 0 else "FAIL"))
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
