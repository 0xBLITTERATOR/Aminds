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
Usage: rule_l_reader.py [--expect-boost] <capture> | --selftest      exit 0 iff every window satisfies (1), (2) and (3) (selftest: iff the synthetic cases read as declared)
[Amended BY NAME by R0587 (ADR-0049 Amendment A1, RATIFIED by Francesco 2026-12-13, "a: ratifico (Recommended)"; specs/spec.md section 4, T-AB4), 2026-12-13: the flag --expect-boost adds the
refused-boost check, and changes nothing else (without it the reader is byte-for-byte what it was). With it the reading also FAILS (a) when the median of the windows' `pmu: ... cyc=` is under
8.25e9 (a boost the firmware refused: the measured ranges are 7.47-7.51e9 unboosted and 8.96-9.01e9 boosted, the midpoint of the medians 7.50e9 and 9.00e9 is 8.25e9), (b) when any window
has throttled != 0 (a throttled board that still boosts reads between the two medians and is caught here first), (c) on a TRUNCATED capture: no window at all, a status line missing its pmu cyc,
its throttled or its closing temp_mC field, or a last line that is a cut status line. Each reads its own line: "BOOST REFUSED", "BOOST THROTTLED", "BOOST TRUNCATED". R0586's Gate 4 invokes the flag.]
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
CYC = re.compile(r" pmu: inst=\d+ cyc=(\d+) ")
TMP = re.compile(r" temp_mC=\d+$")
BOOST_MIN_CYC = 8250000000   # [R0587] the midpoint of the medians 7.50e9 (1.5 GHz) and 9.00e9 (1.8 GHz) of a 5 s window
def boost_read(raw):   # [R0587] -> (verdict lines, ok)
    heads = [l for l in raw if HEAD.match(l)]
    cyc, bad_thr, cut = [], [], []
    for l in heads:
        m, th, tm = CYC.search(l), THR.search(l), TMP.search(l.rstrip())
        if not (m and th and tm):
            cut.append(HEAD.match(l).group(1)); continue
        cyc.append(int(m.group(1)))
        if int(th.group(1), 16) != 0: bad_thr.append(HEAD.match(l).group(1))
    last = [l for l in raw if l.strip()]
    if last and HEAD.match(last[-1]) and not TMP.search(last[-1].rstrip()) and HEAD.match(last[-1]).group(1) not in cut: cut.append(HEAD.match(last[-1]).group(1))
    out, ok = [], True
    if not heads or cut:
        ok = False; out.append("BOOST TRUNCATED: %s" % ("no status line at all" if not heads else "status lines cut or incomplete at t=%s" % ",".join(cut[:5])))
    if bad_thr:
        ok = False; out.append("BOOST THROTTLED: throttled != 0 at t=%s" % ",".join(bad_thr[:5]))
    if cyc:
        s = sorted(cyc); med = s[len(s) // 2] if len(s) % 2 else (s[len(s) // 2 - 1] + s[len(s) // 2]) // 2
        if med < BOOST_MIN_CYC:
            ok = False; out.append("BOOST REFUSED: median pmu cyc %d < %d (1.5 GHz reads about 7.5e9 a 5 s window, 1.8 GHz about 9.0e9)" % (med, BOOST_MIN_CYC))
        else:
            out.append("boost active: median pmu cyc %d >= %d (min %d, max %d, %d windows)" % (med, BOOST_MIN_CYC, s[0], s[-1], len(s)))
    return out, ok
def main(cap, expect_boost=False):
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
    if expect_boost:   # [R0587] --expect-boost
        lines, bok = boost_read(raw)
        for l in lines: print(l)
        print("EXPECT-BOOST %s" % ("HOLDS" if bok else "DOES NOT HOLD"))
        return 0 if rows and not bad and bok else 1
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
    if len(sys.argv) > 1 and sys.argv[1] == "--selftest": sys.exit(selftest())
    _a = [x for x in sys.argv[1:] if x != "--expect-boost"]   # [R0587]
    sys.exit(main(_a[0], expect_boost="--expect-boost" in sys.argv[1:]))
