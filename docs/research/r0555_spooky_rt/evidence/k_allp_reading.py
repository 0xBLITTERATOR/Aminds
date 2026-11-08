#!/usr/bin/env python3
"""R0555 research (F10): the reading of the all-P K image (r0555-kallp), declared before its sitting.

R0552's reader needs at least 80 counted intervals of EACH class; the all-P image has no S interval, so it cannot be used as is.
This reader takes, per 5 s window, the [CK] P line alone (the same counters, R0542's grammar):
  T_P = cyc / lines                         core 0's cycles per line (PMCCNTR, 1.5 GHz)
  W_P = (fq + ww + mw wait ticks) * cyc / (ticks * lines)
  O_P = T_P - W_P
  D_1 = bc / rp from the [CK] "1" line (only when k1=ok)
A window is VALID iff its status line has throttled=0x00000000 and the P line counts n >= 80 intervals.
The bar: T_P <= B = 96,450 in every valid window (R-SPEED-SPOOKY's), and the margin Q2 a: T_P <= 0.95 B = 91,627.5.
Usage: k_allp_reading.py <capture>
"""
import re, sys
from fractions import Fraction
B = 96450
P = re.compile(r"^\[CK\] (\d+) P n=(\d+) lines=(\d+) cyc=(\d+) ticks=(\d+) .*? fq=(\d+)/(\d+) ww=(\d+)/(\d+) mw=(\d+)/(\d+)")
ONE = re.compile(r"^\[CK\] (\d+) 1 rp=(\d+) bt=(\d+) bc=(\d+|-) .*? k1=(\w+)")
ST = re.compile(r"^\[R0449 KS\] t=(\d+)s .*throttled=(0x[0-9A-Fa-f]+)")
def main(cap):
    raw = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    st, p, one = {}, {}, {}
    for l in raw:
        m = ST.match(l)
        if m: st[int(m.group(1))] = m.group(2)
        m = P.match(l)
        if m: p[int(m.group(1))] = m
        m = ONE.match(l)
        if m: one[int(m.group(1))] = m
    print("capture %s: %d status lines, %d P lines" % (cap.split("/")[-1], len(st), len(p)))
    print("   t   valid  T_P      W_P     O_P      D_1     T_P/B")
    nv = over = over95 = 0; worst = (0, None)
    for t in sorted(p):
        m = p[t]; n, lines, cyc, ticks = (int(m.group(i)) for i in (2, 3, 4, 5))
        wt = int(m.group(7)) + int(m.group(9)) + int(m.group(11))
        TP = Fraction(cyc, lines) if lines else None
        W = Fraction(wt * cyc, ticks * lines) if ticks and lines else None
        o = one.get(t); D1 = Fraction(int(o.group(4)), int(o.group(2))) if (o and o.group(4) != "-" and int(o.group(2)) and o.group(5) == "ok") else None
        valid = st.get(t) == "0x00000000" and n >= 80
        f = lambda x: "-" if x is None else "%8d" % round(x)
        print("%4d   %-5s %s %s %s %s   %s" % (t, "yes" if valid else "no", f(TP), f(W), f(TP - W if TP is not None and W is not None else None), f(D1), "-" if TP is None else "%5.1f%%" % (100 * float(TP) / B)))
        if valid and TP is not None:
            nv += 1; over += TP > B; over95 += TP > Fraction(95 * B, 100)
            if TP > worst[0]: worst = (TP, t)
    print("valid %d; T_P > B in %d; T_P > 0.95 B in %d; worst %d at t=%s (%.1f%% of B)" % (nv, over, over95, round(worst[0]), worst[1], 100 * float(worst[0]) / B))
if __name__ == "__main__":
    main(sys.argv[1])
