#!/usr/bin/env python3
"""R0558 (his words, 2026-11-14: "R0558: L1 c0, L2 5, A3 a"): THE READER OF RULE L, RESTATED, on a shipped-image (F) capture of Spooky Town.
Rule L (R-SPEED-SPOOKY; SIMD_PATHS_MILESTONE_STATE.md, restated by his L1 c0 / L2 5): from power-on to the demo's end, in EVERY 5 s window
  (1) lead_min_us >= -5000   (no field ends more than 5 ms after its deadline: the window's smallest lead of a paced field),
  (2) ratio=100, (3) throttled=0x00000000,
and his ear hears no slow-down and no crackles (read from his words, not here). The strict `late` (R0489: paced fields with lead_us < 0) is NOT a
condition any more; it is printed beside each window, because it stays recorded. A reading rule only: no governor change, no firmware; it reads
captures made before this release too (the aw: field of the [R0449 KS] status line, R0489).
A window is the status line of one t. `lead_min_us=none` (no paced field in the window: R0489's sentinel) satisfies (1) trivially and is printed as
"none". The capture's windows are read from the first status line to the last; windows before t = 30 are read like the others (the boot).
Usage: rule_l_reader.py <capture> | --selftest      exit 0 iff every window satisfies (1), (2) and (3) (selftest: iff the synthetic cases read as declared)
"""
import re, sys
T_US = 5000
HEAD = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
RATIO = re.compile(r" ratio=(\d+) ")
THR = re.compile(r" throttled=(0x[0-9A-Fa-f]+)")
AW = re.compile(r" aw: fields=(\d+) fill_min=(\S+) rs_step=\S+ lead_min_us=(\S+) late=(\d+)")
def read(lines):
    rows = []
    for l in lines:
        h, r, th, a = HEAD.match(l), RATIO.search(l), THR.search(l), AW.search(l)
        if not (h and r and th and a): continue
        t, ratio, thr, lead, late = h.group(1), r.group(1), th.group(1), a.group(3), a.group(4)
        lead_v = None if lead == "none" else int(lead)
        why = []
        if lead_v is not None and lead_v < -T_US: why.append("lead_min_us %d < -%d" % (lead_v, T_US))
        if int(ratio) != 100: why.append("ratio %s" % ratio)
        if int(thr, 16) != 0: why.append("throttled %s" % thr)
        rows.append((int(t), int(ratio), thr, lead_v, int(late), why))
    return rows
def main(cap):
    raw = open(cap, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    rows = read(raw)
    print("capture %s: %d windows (t = %s..%s)" % (cap.split("/")[-1], len(rows), rows[0][0] if rows else "-", rows[-1][0] if rows else "-"))
    print("   t  ratio  lead_min_us   late(strict)  rule L")
    bad = []
    for t, ratio, thr, lead, late, why in rows:
        print("%4d  %5d  %11s  %12d  %s" % (t, ratio, "none" if lead is None else lead, late, "ok" if not why else "FAIL: " + "; ".join(why)))
        if why: bad.append((t, why))
    nl = sum(1 for r in rows if r[4] > 0)
    lead_bad = sum(1 for r in rows if r[3] is not None and r[3] < -T_US)
    print("summary: %d windows; %d fail rule L (%d on lead_min_us < -%d, %d on ratio, %d on throttled); strict late > 0 in %d windows, %d late fields in all"
          % (len(rows), len(bad), lead_bad, T_US, sum(1 for r in rows if r[1] != 100), sum(1 for r in rows if int(r[2], 16) != 0), nl, sum(r[4] for r in rows)))
    print("RULE L (restated) %s" % ("HOLDS" if rows and not bad else "DOES NOT HOLD" if bad else "NOT READ (no windows)"))
    return 0 if rows and not bad else 1
def selftest():
    def ln(t, ratio=100, thr="0x00000000", lead="-1234", late=5):
        return "[R0449 KS] t=%ds frame=1 pc=$0 ratio=%d x=1 throttled=%s temp_mC=1 aw: fields=250 fill_min=2000 rs_step=1..2 lead_min_us=%s late=%d kbd=1" % (t, ratio, thr, lead, late)
    ok_rows = read([ln(5), ln(10, late=0, lead="none")])
    r1 = read([ln(5, lead="-5000")]); r2 = read([ln(5, lead="-5001")]); r3 = read([ln(5, ratio=99)]); r4 = read([ln(5, thr="0x00000008")])
    r5 = read(["junk", ln(5), "[R0449 KS] t=10s no aw field"])
    ok = (all(not r[5] for r in ok_rows) and not r1[0][5] and len(r2[0][5]) == 1 and len(r3[0][5]) == 1 and len(r4[0][5]) == 1 and len(r5) == 1
          and ok_rows[0][4] == 5)   # the strict late is carried, not judged
    print("selftest: a lead of exactly -5000 passes and -5001 fails; ratio 99 fails; throttled fails; 'none' passes; the strict late (5) is carried and not judged; non-status lines are skipped: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1
if __name__ == "__main__":
    sys.exit(selftest() if len(sys.argv) > 1 and sys.argv[1] == "--selftest" else main(sys.argv[1]))
