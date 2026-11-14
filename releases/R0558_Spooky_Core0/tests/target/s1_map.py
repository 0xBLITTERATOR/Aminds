#!/usr/bin/env python3
"""R0558 (ADR-0085 Amendment A3 S1, RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"): THE READER OF THE S1 IMAGE (the all-P K image with the pace-wait counted, AMINDS_CORES_K_PROBE).
It reads, per 5 s window from the [CK] P line, and judges NOTHING (the closing rule is k_allp_rule_ksw.py's and rule_l_reader.py's):
  T_P = cyc/lines; W_P = (fq + ww + mw ticks + the sw ticks in excess of 32 a call) * cyc/(ticks*lines)   (k_allp_rule_ksw.py's sw_wait, A2.2);
  PW_P = pw_ticks * cyc/(ticks*lines)  (the governor's throttle loop: slack plus one audio drain a field; so O_P is a LOWER BOUND of core 0's non-wait work, A3.1(a));
  O_P = T_P - W_P - PW_P;   unpaced = the window's pace loop ran once a field (I == N), the only windows where instructions and IPC are free of the pacing spin;
  inst/line and IPC = ev[0]/lines and ev[0]/cyc;  L2D refill a line = ev[1]/lines (position 1 is L2D_CACHE_REFILL in this image, P and S lines only; core 1's [CK] ... 1 line is not relabelled);
  tmaxf (the 1-based ordinal of the field, counted from the harness start, NOT frame=: a /KBRST rewinds frame=), nb@E (intervals over E; E must equal B = 96,450 or the capture is void).
The banner must carry " cores-k-probe=on" (and cores-k-allp=on). VOID rule for the L2 event (A3.1(c)): in the unpaced windows a mean L2D refill under 1 a line is a declared NULL result, printed so.
Usage: s1_map.py <capture> | --selftest      exit 0 iff the capture is an S1 capture with readable windows (selftest: iff the synthetic cases read as declared)
"""
import re, sys
B = 96450
SW_FLOOR = 32
P = re.compile(r"^\[CK\] (\d+) P n=(\d+) lines=(\d+) cyc=(\d+) ticks=(\d+) tmed=\d+ tp95=\d+ tmax=(\d+) tmaxf=(\d+) nb=(\d+)@(\d+) ev=(\d+)/(\d+)/\d+/\d+/\d+/\d+ "
               r"fq=\d+/(\d+) ww=\d+/(\d+) mw=\d+/(\d+) sw=(\d+)/(\d+) pw=(\d+)/(\d+)/(\d+) lag=")
ST = re.compile(r"^\[R0449 KS\] t=(\d+)s .*throttled=(0x[0-9A-Fa-f]+)")
ONE = re.compile(r"^\[CK\] (\d+) 1 rp=(\d+) bt=\d+ bc=(\d+|-) .*? k1=(\w+)")
def read(lines):
    st, one, rows, void = {}, {}, [], []
    for l in lines:
        m = ST.match(l)
        if m: st[int(m.group(1))] = m.group(2)
        m = ONE.match(l)
        if m and m.group(3) != "-" and m.group(4) == "ok" and int(m.group(2)): one[int(m.group(1))] = int(m.group(3)) / int(m.group(2))
    for l in lines:
        m = P.match(l)
        if not m: continue
        g = [int(x) for x in m.groups()]
        t, n, ln, cyc, tk, tmax, tmaxf, nb, edge, inst, l2 = g[:11]
        fqt, wwt, mwt, swn, swt, pwn, pwt, pwi = g[11:19]
        if edge != B: void.append((t, "nb edge %d != B %d" % (edge, B))); continue
        W = (fqt + wwt + mwt + max(0, swt - SW_FLOOR * swn)) * cyc / (tk * ln) if tk and ln else None
        PW = pwt * cyc / (tk * ln) if tk and ln else None
        TP = cyc / ln if ln else None
        valid = st.get(t) == "0x00000000" and n >= 80
        rows.append(dict(t=t, valid=valid, n=n, TP=TP, W=W, PW=PW, OP=(TP - W - PW) if None not in (TP, W, PW) else None, unpaced=(pwn == n and pwi == n), inst=inst / ln, ipc=inst / cyc, l2=l2 / ln,
                         tmax=tmax, tmaxf=tmaxf, nb=nb, D1=one.get(t)))
    return rows, void
def main(cap):
    raw = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    banner = any(l.startswith("=== Aminds IMAGE") and "cores-k-probe=on" in l and "cores-k-allp=on" in l for l in raw)
    rows, void = read(raw)
    print("capture %s: banner cores-k-probe=on cores-k-allp=on %s; %d P lines" % (cap.split("/")[-1], "yes" if banner else "NO (not an S1 capture)", len(rows)))
    print("   t valid unp   T_P      W_P     PW_P     O_P   (O_P/B)  inst/line  IPC  L2Drefill/line  tmax    tmaxf   nb    D_1")
    f = lambda x: "-" if x is None else "%8.0f" % x
    for r in rows:
        print("%4d %-5s %-3s %s %s %s %s  %5.1f%%  %9.0f %5.2f  %12.1f  %6d %8d %4d  %s" % (r["t"], "yes" if r["valid"] else "no", "yes" if r["unpaced"] else "no", f(r["TP"]), f(r["W"]), f(r["PW"]), f(r["OP"]),
              100 * r["OP"] / B if r["OP"] is not None else 0, r["inst"], r["ipc"], r["l2"], r["tmax"], r["tmaxf"], r["nb"], f(r["D1"])))
    for t, why in void: print("  [VOID] t=%d: %s" % (t, why))
    un = [r for r in rows if r["valid"] and r["unpaced"]]
    if un:
        l2 = sum(r["l2"] for r in un) / len(un)
        print("unpaced valid windows: %d; mean L2D refill a line %.2f -> %s" % (len(un), l2, "NULL RESULT (under 1 a line): S1(c) is declared void, not interpreted" if l2 < 1 else "readable (core 0's L1D refill, about 153 a line, bounds it from above)"))
    ok = banner and rows and not void
    print("S1 reading: %s (no rule is judged here)" % ("made" if ok else "NOT MADE"))
    return 0 if ok else 1
def selftest():
    def pl(t, pw="219/2900/219", ev1=26 * 312 * 219, cyc=96000 * 312 * 219, edge=B, tk=None):
        tk = tk or cyc // 28
        return "[CK] %d P n=219 lines=%d cyc=%d ticks=%d tmed=95232 tp95=96256 tmax=99000 tmaxf=1234 nb=3@%d ev=%d/%d/3/4/5/6 fq=0/0 ww=0/0 mw=0/0 sw=219/2904 pw=%s lag=0/0 wk=1 ee=0 0123456789abcdef" % (t, 312 * 219, cyc, tk, edge, 150000 * 312 * 219, ev1, pw)
    st = ["[R0449 KS] t=5s frame=1 throttled=0x00000000 x"]
    r1, v1 = read(st + [pl(5)])
    r2, v2 = read(st + [pl(5, pw="219/2900/300")])
    r3, v3 = read(st + [pl(5, edge=96451)])
    r4, v4 = read(st + [pl(5, pw="219/%d/219" % (96000 * 312 * 219 // 28 // 4))])
    ok = (len(r1) == 1 and r1[0]["unpaced"] and abs(r1[0]["TP"] - 96000) < 1 and r1[0]["W"] == 0 and r1[0]["tmaxf"] == 1234 and abs(r1[0]["l2"] - 26) < 1e-9 and r1[0]["OP"] > 95900
          and not r2[0]["unpaced"] and v3 and not r3 and abs(r4[0]["PW"] - 24000) < 5 and abs(r4[0]["OP"] - 72000) < 5)
    print("selftest: a clean window reads T_P 96,000, W_P 0 (the sw floor), O_P = T_P - PW_P; I != N is paced; an edge other than B voids the window; PW_P = a quarter of the line reads O_P 72,000: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1
if __name__ == "__main__":
    sys.exit(selftest() if len(sys.argv) > 1 and sys.argv[1] == "--selftest" else main(sys.argv[1]))
