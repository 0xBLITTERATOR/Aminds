#!/usr/bin/env python3
"""R0534 T11 - an independent FNV-1a 64 (spec 2.3), written without reference to substrate_probe.c.

Run with `python3 -I fnv_check.py vectors|windows`.
  vectors   prints the three published test vectors, computed here (the C test compares its own byte loop with them).
  windows   prints the fifteen window digests over the canned memory of the unit test (the word at address a is 0xA5000000 | a,
            for a below 0x200; little-endian bytes), one 16-digit uppercase hex number per line, for windows 000 020 040 060 080
            0A0 (32 bytes each), 0C0 (24 bytes), 100 120 ... 1E0 (32 bytes each).
"""
import sys

BASIS = 0xCBF29CE484222325
PRIME = 0x100000001B3
MASK = (1 << 64) - 1


def fnv1a64(data):
    h = BASIS
    for b in data:
        h ^= b
        h = (h * PRIME) & MASK
    return h


def canned(addr):
    return (0xA5000000 | addr).to_bytes(4, "little")


def windows():
    wins = [(s, 32) for s in range(0x000, 0x0C0, 0x20)] + [(0x0C0, 24)] + [(s, 32) for s in range(0x100, 0x200, 0x20)]
    assert len(wins) == 15
    out = []
    for start, ln in wins:
        data = b"".join(canned(a) for a in range(start, start + ln, 4))
        assert len(data) == ln
        out.append(fnv1a64(data))
    return out


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in ("vectors", "windows"):
        sys.exit("usage: fnv_check.py vectors|windows")
    if sys.argv[1] == "vectors":
        for s in (b"", b"a", b"foobar"):
            print("%016X" % fnv1a64(s))
    else:
        for h in windows():
            print("%016X" % h)


if __name__ == "__main__":
    main()
