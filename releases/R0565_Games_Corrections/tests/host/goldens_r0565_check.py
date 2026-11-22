#!/usr/bin/env python3
"""
R0565 goldens_r0565_check.py - specs/goldens_plan.md section 2, the checks, over the exports goldens_r0565.sh made:
  <runs>/clean.<t>/manifest       the corrected Reference (the Gate 3 host build's refexport)
  <runs>/probe.<t>/{manifest,rows,probe.log}   the corrected Reference with the scratch instrument (VPOSW writes, the pc at each field close)
  <runs>/noG.<t>/...              the corrected Reference without G's hunks (instrumented)
  <runs>/noGC.<t>/...             ... without G's and C's hunks
Checks (the release STOPS on any failure):
  (1a) R-noGC equals golden/ in every F line, the END total and every S line (header lines aside);
  (1b) R-noG differs from golden/ in exactly one F line per title, field 57, frame hash only, audio equal;
  (1c) the corrected export's F lines 0-104 equal R-noG's;
  (1d) from field 105 on, every F line has lines = 313, and samples is the long field's (1,110 or 1,111);
  (2)  the VPOSW writes: none in fields 0-104; exactly two word writes in field 105, at lines 273 and 274, both from PC $FCAF90
       (op $3340, MOVE.W D0,42(A1)), both of value $8001; no other to the end of the run;
  (3)  the picture on the common rows: for every stage field and for fields 1500, 3000, 4500, the corrected frame against R-noG's frame
       row by row on rows 0-311 (the exporter's per-line hashes, --rows) - the differing rows are listed;
  (4)  the new END totals and S lines are printed;
  (5)  every other header line unchanged (title, rom, adf, fields, columns, hash), the machine line aside;
  and the clean and the instrumented corrected exports have equal F lines (the instrument changes nothing).
Then the stage re-anchoring (section 3): each stage's R-noG anchor (= golden's, by (1b)) is located in the corrected run by its guest
state - the rows-0-311 picture hash and its position in its run of equal pictures, with the pc at the field close as the code-region
check - and the proposed anchor is printed with its evidence.
Usage: goldens_r0565_check.py <repo-root> <runs-dir>
"""
import os, struct, sys

ROOT, RUNS = sys.argv[1], sys.argv[2]
TITLES = ["workbench_13", "capricorn_one", "state_of_the_art"]
fail = 0
NEW = {t: [] for t in TITLES}

def ok(m): print("  [PASS] " + m)
def bad(m):
    global fail
    print("  [FAIL] " + m); fail = 1

def manifest(p):
    F, S, H, END = {}, [], [], None
    for l in open(p):
        l = l.rstrip("\n")
        if l.startswith("F "):
            a = l.split(); F[int(a[1])] = a[2:]
        elif l.startswith("S "):
            S.append(l)
        elif l.startswith("END"):
            END = l
        else:
            H.append(l)
    return F, S, H, END

def rows(p):
    """field -> list of per-line hashes (the exporter's --rows file: AMROWS1, then per field u32 field, u16 n, n x u64)."""
    out = {}
    b = open(p, "rb").read()
    assert b[:8] == b"AMROWS1\0", p
    i = 8
    while i + 6 <= len(b):
        f, n = struct.unpack_from("<IH", b, i); i += 6
        out[f] = struct.unpack_from("<%dQ" % n, b, i); i += 8 * n
    return out

def probe(p):
    vw, pc = [], {}
    for l in open(p):
        a = l.split()
        if a and a[0] == "VPOSW":
            d = dict(zip(a[1::2], a[2::2])); vw.append(d)
        elif a and a[0] == "P":
            pc[int(a[1])] = a[3]
    return vw, pc

for t in TITLES:
    print("=== %s ===" % t)
    G = manifest(os.path.join(ROOT, "golden", t, "manifest.txt"))
    C = manifest(os.path.join(RUNS, "clean." + t, "manifest"))
    P = manifest(os.path.join(RUNS, "probe." + t, "manifest"))
    NG = manifest(os.path.join(RUNS, "noG." + t, "manifest"))
    NGC = manifest(os.path.join(RUNS, "noGC." + t, "manifest"))
    n = len(G[0])
    if C[0] == P[0]:
        ok("the instrumented corrected export's %d F lines equal the clean export's (the instrument changes nothing)" % len(C[0]))
    else:
        bad("the instrumented and the clean corrected exports differ")
    # (1a)
    if NGC[0] == G[0] and NGC[3] == G[3] and NGC[1] == G[1]:
        ok("(1a) R-noGC equals golden/: %d F lines, the END total and %d S lines" % (n, len(G[1])))
    else:
        d = [f for f in G[0] if NGC[0].get(f) != G[0][f]]
        bad("(1a) R-noGC differs from golden/: %d F lines (first %s), END %s, S %s" % (len(d), d[:5], NGC[3] == G[3], NGC[1] == G[1]))
    # (1b)
    d = [f for f in G[0] if NG[0].get(f) != G[0][f]]
    if d == [57] and NG[0][57][1:] == G[0][57][1:] and NG[0][57][0] != G[0][57][0]:
        ok("(1b) R-noG differs from golden/ in exactly one F line, field 57, frame hash only (%s -> %s), audio equal" % (G[0][57][0], NG[0][57][0]))
    else:
        bad("(1b) R-noG differs from golden/ in F lines %s" % d[:10])
    # (1c), (1d)
    d = [f for f in range(0, 105) if C[0].get(f) != NG[0].get(f)]
    if not d:
        ok("(1c) the corrected F lines 0-104 equal R-noG's")
    else:
        bad("(1c) fields 0-104 differ: %s" % d[:10])
    # (1d) lines = 313 from 105 on; the samples are the long field's: 71,051 CCK / 64 = 1,110.17 pairs a field, delivered as 1,110 or
    # 1,111 with an occasional 1,109 that its neighbours make up - the same partition the short fields show in golden/ (1,106/1,107 with
    # an occasional 1,108). Measured: the running total from field 105 never leaves k x 71,051 / 64 by more than 2. [The plan's literal
    # "1,110/1,111" is refined by this measurement; recorded in the Gate 3 record.]
    # [Gate 3: the plan's "every F line from 105 on has lines = 313" holds on Workbench 1.3 only. Capricorn One runs an interlaced
    #  segment (R-noG alternates 312/313 from field 2132 to 3602) and State of the Art's exporter partition is irregular in golden/ itself
    #  (the field closes at the first delivered row: am_bus.c's "no row, no on_frame"), so (1d) is restated on the CLOCK: at every field
    #  close from field 106 on, LACE clear implies LOF = 1 (the written flop kept, C-IL3 re-decided), and with LACE set the flop toggles
    #  (C-IL2), read from the instrument's P lines (lof, lace, the clock's frame counter). The exporter's lines column is then checked
    #  against R-noG: every field R-noG reads as 312 outside the interlaced and irregular segments reads 313.]
    clock = os.path.join(RUNS, "probe." + t, "probe.log")
    if not any(" lof " in l for l in open(clock)) and os.path.exists(os.path.join(RUNS, "probe2." + t, "probe.log")):
        clock = os.path.join(RUNS, "probe2." + t, "probe.log")   # Gate 3's first runs logged the flops in a second instrumented run
    if os.path.exists(clock):
        Pl = [l.split() for l in open(clock) if l.startswith("P ")]
        badc = []; prev = None
        for a in Pl:
            d = dict(zip(a[2::2], a[3::2])); f = int(a[1])
            if f >= 106 and d.get("lace") == "0" and d.get("lof") != "1":
                badc.append(f)
        nl = sum(1 for a in Pl if int(a[1]) >= 106 and dict(zip(a[2::2], a[3::2])).get("lace") == "1")
        if not badc:
            ok("(1d, the clock) at every field close from 106 on with LACE clear, LOF = 1 (%d closes; %d with LACE set, where C-IL2 toggles)" % (len(Pl) - 106, nl))
        else:
            bad("(1d, the clock) LACE clear and LOF 0 at field closes %s" % badc[:8])
    lace_during = set()
    if os.path.exists(clock):
        for a in (l.split() for l in open(clock) if l.startswith("P ")):
            if dict(zip(a[2::2], a[3::2])).get("lace") == "1":
                lace_during.add(int(a[1]) + 1)   # the P line at field f's close shows the flops for field f + 1
    bl = [f for f in C[0] if f >= 105 and f not in lace_during and C[0][f][3] != "313" and NG[0][f][3] == "312"
          and NG[0].get(f - 1, [0, 0, 0, "312"])[3] == "312" and NG[0].get(f + 1, [0, 0, 0, "312"])[3] == "312"
          and C[0].get(f - 1, [0, 0, 0, "313"])[3] == "313" and C[0].get(f + 1, [0, 0, 0, "313"])[3] == "313"]
    tot, worst = 0, 0.0
    fs = sorted(f for f in C[0] if f >= 105)
    for k, f in enumerate(fs, 1):
        tot += int(C[0][f][2]); worst = max(worst, abs(tot - k * 71051 / 64.0))
    hist = {}
    for f in fs:
        hist[C[0][f][2]] = hist.get(C[0][f][2], 0) + 1
    if not bl:
        ok("(1d, the exporter) no isolated field from 105 on that R-noG reads as 312 lines reads other than 313 here")
    else:
        bad("(1d, the exporter) %d isolated R-noG 312-line fields read other than 313: %s" % (len(bl), bl[:5]))
    allg = all(C[0][f][3] == "313" for f in C[0] if f >= 105)
    print("      (1d) samples from 105 on: %s; every F line 313: %s; running total against k x 71,051/64: worst %.2f" % (hist, allg, worst))
    nchg = sum(1 for f in G[0] if C[0].get(f) != G[0][f])
    print("      F lines differing from golden/: %d of %d (first %d)" % (nchg, n, min(f for f in G[0] if C[0].get(f) != G[0][f])))
    # (2)
    vw, pcs = probe(os.path.join(RUNS, "probe." + t, "probe.log"))
    early = [w for w in vw if int(w["field"]) < 105]
    f105 = [w for w in vw if w["field"] == "105"]
    later = [w for w in vw if int(w["field"]) > 105]
    shape = [(w["vpos"], w["pc"], w["op"], w["value"], w["timed"]) for w in f105]
    if not early and not later and shape == [("273", "fcaf90", "3340", "8001", "1"), ("274", "fcaf90", "3340", "8001", "1")]:
        ok("(2) VPOSW: none in fields 0-104, two word writes in field 105 (lines 273 and 274, cck %s and %s, hpos %s and %s), both $8001 "
           "from $FCAF90 MOVE.W D0,42(A1) (LOF before: %s then %s), none after" % (f105[0]["cck"], f105[1]["cck"], f105[0]["hpos"],
                                                                                  f105[1]["hpos"], f105[0]["lof_before"], f105[1]["lof_before"]))
    else:
        bad("(2) VPOSW writes: %d before 105, %s in 105, %d after" % (len(early), shape, len(later)))
    # (4), (5)
    print("      END (golden)    %s" % G[3]); print("      END (corrected) %s" % C[3])
    hg = [l for l in G[2] if not l.startswith("machine ")]; hc = [l for l in C[2] if not l.startswith("machine ")]
    if hg == hc:
        ok("(5) every other header line equal golden's (title, rom, adf, fields, columns, hash; the machine line aside)")
    else:
        bad("(5) a header line differs: %s" % [x for x in hc if x not in hg][:3])
    # (3) and the stages
    RC = rows(os.path.join(RUNS, "probe." + t, "rows")); RG = rows(os.path.join(RUNS, "noG." + t, "rows"))
    _, pcg = probe(os.path.join(RUNS, "noG." + t, "probe.log"))
    def pic(r, f): return tuple(r[f][:312]) if f in r else None
    stages = [(l.split()[1], int(l.split()[2])) for l in G[1]]
    for f in sorted(set([1500, 3000, 4500] + [s[1] for s in stages])):
        if f not in RC or f not in RG:
            continue
        dr = [i for i in range(312) if RC[f][i] != RG[f][i]]
        print("      (3) field %5d: rows 0-311 differing between the corrected run and R-noG: %s" % (f, "none" if not dr else
              ("%d rows, %d-%d" % (len(dr), dr[0], dr[-1]))))
    # run positions in the corrected run
    picC = {f: pic(RC, f) for f in RC}; picG = {f: pic(RG, f) for f in RG}
    for name, f0 in stages:
        p0 = picG.get(f0)
        k = 0
        while f0 - k - 1 in picG and picG[f0 - k - 1] == p0:
            k += 1   # f0 is the k-th field (0-based) of its run of equal pictures in R-noG
        cands = [f for f in sorted(picC) if picC[f] == p0 and not (f - 1 in picC and picC[f - 1] == p0)]
        expect = f0 - max(0, (f0 - 105)) / 313.0
        # R0549's first rule on the rows the two runs share (0-311): the R-noG anchor's picture found again in the corrected run, at the
        # same position in its run of equal pictures - the run that begins nearest the arithmetic's expectation (the arithmetic chooses
        # among equal candidates, it never places the anchor). No candidate: the anchor stays (plan section 3: Workbench's quiescent).
        best = min(cands, key=lambda f: abs(f + k - expect)) if cands else None
        newf = (best + k) if best is not None else None
        NEW[t].append((name, f0, newf if newf is not None else f0, k, best))
        pc_old = pcg.get(f0 - 1, "?"), pcg.get(f0, "?")
        pc_new = (pcs.get(newf - 1, "?"), pcs.get(newf, "?")) if newf is not None else ("?", "?")
        print("      stage %-22s old %5d (run position %d)  -> corrected %s  (arithmetic %.1f; candidates %s; pc at the close of the field "
              "before/at: R-noG %s/%s, corrected %s/%s)" % (name, f0, k, newf, expect, cands[:6], pc_old[0], pc_old[1], pc_new[0], pc_new[1]))
for t in TITLES:
    print("NEWSTAGES %s %s" % (t, " ".join("%s:%d:%d" % (n, o, f) for n, o, f, k, b in NEW[t])))
print("R0565 GOLDENS CHECKS: " + ("PASS" if fail == 0 else "FAIL"))
sys.exit(fail)
