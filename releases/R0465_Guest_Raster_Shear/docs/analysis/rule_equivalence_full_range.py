# R0465 / ADR-0026 A1 — the equivalence Gate 2 attempt 1's C-6 asked to be SHOWN
# rather than asserted, plus the C-1 hazard checked on the adopted sentence.
#
# Written by the orchestrating session from the three candidate spellings' own
# prose, not copied from am_chipset.c:
#
#   today()     ADR-0026 D3 as it stands (transcribed from the ratified text)
#   blocks()    R0465 Gate 0's first proposal: enumerate 8-CCK blocks, the last
#               being the first whose start is at or after the stop
#   rounding()  A1.2's ADOPTED sentence, read literally
#   patch()     the scratch experiment that produced the measurement
#
# `blocks` enumerates rather than using the arithmetic shortcut, so agreement
# between it and `rounding` is evidence and not a restatement.
#
# Unlike ddf_rule_check.c, which sweeps the masked grid, this sweeps the FULL
# RAW register range 0..255 x 0..255 in both modes - the reviewer's point: a
# grid sweep cannot see a spelling that mishandles bits the mask discards.
#
# Output: docs/analysis/rule_equivalence_full_range.txt

DDF_MIN, DDF_MAX = 0x18, 0xD8


def clamp(hires, strt, stop):
    mask = 0xFC if hires else 0xF8
    s, e = strt & mask, stop & mask
    if s < DDF_MIN:
        s = DDF_MIN
    if e > DDF_MAX:
        e = DDF_MAX
    return s, e


def today(hires, strt, stop):
    unit = 4 if hires else 8
    s, e = clamp(hires, strt, stop)
    if e < s:
        return 0
    last = e
    if hires and e + unit <= DDF_MAX:
        last = e + unit
    return ((last + unit) - s) // unit


def blocks(hires, strt, stop):
    s, e = clamp(hires, strt, stop)
    if e < s:
        return 0
    n, b = 0, s
    while True:
        n += (1 if (hires and b == DDF_MAX) else (2 if hires else 1))
        if b >= e:
            break
        if b + 8 > DDF_MAX:
            break
        b += 8
    return n


def rounding(hires, strt, stop):
    unit = 4 if hires else 8
    s, e = clamp(hires, strt, stop)
    if e < s:
        return 0                       # CC-15 returns first: untouched
    span = e - s
    r = -(-span // 8) * 8
    if s + r <= DDF_MAX:
        e = s + r
    last = e
    if hires and e + unit <= DDF_MAX:
        last = e + unit
    return ((last + unit) - s) // unit


def patch(hires, strt, stop):
    unit = 4 if hires else 8
    s, e = clamp(hires, strt, stop)
    if e < s:
        return 0
    span = e - s
    r = (span + 7) & ~7
    if hires and r != span and s + r <= DDF_MAX:
        e = s + r
    last = e
    if hires and e + unit <= DDF_MAX:
        last = e + unit
    return ((last + unit) - s) // unit


print("=== C-6: equivalence over the FULL RAW register range, "
      "0..255 x 0..255, both modes")
bad = 0
for hires in (0, 1):
    for strt in range(256):
        for stop in range(256):
            b = blocks(hires, strt, stop)
            r = rounding(hires, strt, stop)
            p = patch(hires, strt, stop)
            if not (b == r == p):
                bad += 1
                if bad <= 5:
                    print("  DIVERGE %s $%02X/$%02X blocks=%d rounding=%d patch=%d"
                          % ("hires" if hires else "lores", strt, stop, b, r, p))
print("  divergences between the three proposed spellings: %d" % bad)

print()
print("=== where the amended rule differs from TODAY, full raw range")
n = nl = nn1 = ns = 0
for hires in (0, 1):
    for strt in range(256):
        for stop in range(256):
            t, r = today(hires, strt, stop), rounding(hires, strt, stop)
            if t != r:
                n += 1
                if not hires:
                    nl += 1
                if r - t != 1:
                    nn1 += 1
                s, e = clamp(hires, strt, stop)
                if (e - s) % 8 != 4:
                    ns += 1
print("  differing (raw) windows: %d | lores among them: %d | not +1: %d "
      "| span not 4 mod 8: %d" % (n, nl, nn1, ns))

print()
print("=== CC-15 inverted case, the C-1 hazard, checked on the adopted sentence")
for (h, a, b) in ((1, 0x3C, 0x38), (1, 0x40, 0x38), (0, 0xD0, 0x38)):
    print("  %s $%02X/$%02X -> today=%d amended=%d  (must both be 0)"
          % ("hires" if h else "lores", a, b, today(h, a, b), rounding(h, a, b)))
