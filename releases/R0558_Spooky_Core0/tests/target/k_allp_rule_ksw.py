#!/usr/bin/env python3
"""R0558 (ADR-0085 Amendment A2, RATIFIED by Francesco 2026-11-14, "R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"; R0555-KSW):
the reader of R0555-KSW's corrected rule (a). It is R0555's k_allp_rule.py (releases/R0555_Spooky_Real_Time/tests/target/, the instrument of
record of a frozen release, UNEDITED) with ONE change, sw_wait(): the drain-switch's ticks join W only in excess of SW_FLOOR = 32 ticks a
call (A2.2). A capture made by an image that brackets every call (R0555's) has its no-op calls floored away (8.8-16.7 ticks each); a real
drain (about 3,200 ticks a line of lag) counts; an image built under A2.1 prints sw= for class changes only and the floor changes nothing
in a window without a drain. R0555's text follows.

R0555 Gate 3 (ADR-0085 D8.1-D8.3, RATIFIED by Francesco 2026-11-09): the reading of R-SPEED-SPOOKY's closing rule (a) on the all-P K image
(AMINDS_CORES_K_ALLP; banner tokens cores-k=on cores-k-allp=on). The research reader of F10 (docs/research/r0555_spooky_rt/evidence/
k_allp_reading.py), with D8.1 applied: drain-switch's ticks join W (the [CK] token sw=N/T, R0555; absent in a pre-R0555 capture = 0).
Per 5 s window, from the [CK] P line:
  T_P = cyc / lines;  W_P = (fq + ww + mw + sw wait ticks) * cyc / (ticks * lines);  D_1 = bc / rp from the [CK] "1" line (k1=ok only);
  tmax = the window's largest per-interval (per-field) T, printed as read.
A window is VALID iff its status line has throttled=0x00000000 and the P line counts n >= 80 intervals.
Rule (a), D8.3: in every valid window T_P <= B, W_P = 0 and D_1 <= B (B = 96,450). Rules (b) ratio=100 after t = 30 and (c) his ear are
read from the shipped image's capture and his words, not here.
Usage: k_allp_rule.py <capture> | --selftest      exit 0 iff rule (a) holds (selftest: iff the synthetic cases read as declared)
"""
import re, sys
from fractions import Fraction
B = 96450
SW_FLOOR = 32   # ticks per call (CNTPCT, 54 MHz): the bracket's own cost on a call that changes nothing, 8.8-16.7 on the 76 windows of R0555's all-P capture (gate0_findings.md section 6); a real P -> S drain waits for Denise's lag, at least one line's replay, thousands of ticks
def sw_wait(n, t):
    """the drain-switch's wait ticks in a window: only the excess over SW_FLOOR per call (a P -> P call is not a wait)"""
    return max(0, t - SW_FLOOR * n)
P = re.compile(r"^\[CK\] (\d+) P n=(\d+) lines=(\d+) cyc=(\d+) ticks=(\d+) .*? fq=(\d+)/(\d+) ww=(\d+)/(\d+) mw=(\d+)/(\d+) (?:sw=(\d+)/(\d+) )?lag=")
TMAX = re.compile(r" tmax=(\d+) ")
ONE = re.compile(r"^\[CK\] (\d+) 1 rp=(\d+) bt=(\d+) bc=(\d+|-) .*? k1=(\w+)")
ST = re.compile(r"^\[R0449 KS\] t=(\d+)s .*throttled=(0x[0-9A-Fa-f]+)")
def read(lines):
    st, p, one = {}, {}, {}
    for l in lines:
        m = ST.match(l)
        if m: st[int(m.group(1))] = m.group(2)
        m = P.match(l)
        if m: p[int(m.group(1))] = (m, l)
        m = ONE.match(l)
        if m: one[int(m.group(1))] = m
    rows, nv, bad = [], 0, []
    for t in sorted(p):
        m, l = p[t]; n, lines, cyc, ticks = (int(m.group(i)) for i in (2, 3, 4, 5))
        wt = int(m.group(7)) + int(m.group(9)) + int(m.group(11)) + (sw_wait(int(m.group(12)), int(m.group(13))) if m.group(13) else 0)
        TP = Fraction(cyc, lines) if lines else None
        W = Fraction(wt * cyc, ticks * lines) if ticks and lines else None
        o = one.get(t); D1 = Fraction(int(o.group(4)), int(o.group(2))) if (o and o.group(4) != "-" and int(o.group(2)) and o.group(5) == "ok") else None
        tm = TMAX.search(l); tmax = int(tm.group(1)) if tm else None
        valid = st.get(t) == "0x00000000" and n >= 80
        if valid:
            nv += 1
            if TP is None or TP > B: bad.append((t, "T_P > B"))
            if W is None or W != 0: bad.append((t, "W_P != 0"))
            if D1 is None or D1 > B: bad.append((t, "D_1 > B or unread"))
        rows.append((t, valid, TP, W, D1, tmax))
    return rows, nv, bad
def main(cap):
    raw = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    allp = any("cores-k-allp=on" in l for l in raw if l.startswith("=== Aminds IMAGE"))
    rows, nv, bad = read(raw)
    f = lambda x: "-" if x is None else "%8d" % round(x)
    print("capture %s: banner cores-k-allp=on %s; %d P lines, %d valid windows" % (cap.split("/")[-1], "yes" if allp else "NO", len(rows), nv))
    print("   t   valid  T_P      W_P      D_1      tmax     T_P/B")
    for t, v, TP, W, D1, tm in rows:
        print("%4d   %-5s %s %s %s %s   %s" % (t, "yes" if v else "no", f(TP), f(W), f(D1), f(tm), "-" if TP is None else "%5.1f%%" % (100 * float(TP) / B)))
    for t, why in bad: print("  [FAIL] t=%d: %s" % (t, why))
    ok = allp and nv > 0 and not bad
    print("RULE (a) %s: %d valid windows, %d failures%s" % ("HOLDS" if ok else "DOES NOT HOLD", nv, len(bad), "" if allp else " (not an all-P image)"))
    return 0 if ok else 1
def selftest():
    good = ["[R0449 KS] t=200s frame=1 throttled=0x00000000 x", "[CK] 200 P n=90 lines=28080 cyc=2695680000 ticks=96274285 tmed=1 tp95=1 tmax=97000 ev=1/2/3/4/5/6 fq=0/0 ww=0/0 mw=0/0 sw=0/0 lag=1/2 wk=3 ee=0 0123456789abcdef",
            "[CK] 200 1 rp=28080 bt=1 bc=2500000000 ev=1/2/3/4/5/6 worst=1/1 k1=ok pm=0x7FFF0F3F snap=ok 0123456789abcdef"]
    r1 = read(good)
    waits = [l.replace("sw=0/0", "sw=1/3200") for l in good]
    nop = [l.replace("sw=0/0", "sw=90/1100") for l in good]   # 90 calls of 12 ticks: the no-op bracket
    r5 = read(nop)
    r2 = read(waits)
    old = [l.replace(" sw=0/0", "") for l in good]
    r3 = read(old)
    thr = [good[0].replace("0x00000000", "0x00000008")] + good[1:]
    r4 = read(thr)
    ok = r1[1] == 1 and not r1[2] and r2[2] == [(200, "W_P != 0")] and r3[1] == 1 and not r3[2] and r4[1] == 0 and not r5[2]
    print("selftest: a clean window holds; a drain of 3,200 ticks makes W_P != 0 (D8.1) while 90 no-op calls of 12 ticks do not (KSW); a pre-R0555 line without sw= parses; a throttled window is not valid: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1
if __name__ == "__main__":
    sys.exit(selftest() if len(sys.argv) > 1 and sys.argv[1] == "--selftest" else main(sys.argv[1]))
