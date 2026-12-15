#!/usr/bin/env python3
"""R0590 Gate 3 - THE READER OF THE F ROW, now a JUDGE: State of the Art on the shipped configuration (arm_boost=1), paced, from power-on to past the demo's end
(clause F of Roadmap v2.4 section 9B: "paced, ratio never below 100, with a stated bound on fields dropped or late"). Copy-adapted from R0588's read_f_sota_r0588.py
(read, not edited) per docs/gate1/f_reader_spec.txt (FINAL) and ADR-0084 Amendment A-5 (RATIFIED 2026-12-15, "a: ratifico A-5 (Recommended)"), with Gate 2's notes applied
(docs/gate3/gate3_record.txt, section "Gate 3 decisions"). Model in force: Sonnet 5.5.

  python3 -I -B read_f_sota_r0590.py [--ratio-from T] <capture.log>
  python3 -I -B read_f_sota_r0590.py --selftest

ONE PARSER: the status line is parsed by R0589's K reader (read_k_unpaced_r0589.py, imported read-only through importlib; never edited), so that the F and K readers cannot
disagree about a window; this file adds only the flip counters the K reader does not keep (fl, fp, fskip, fmis, fcl, fancbad, flip late, early, mix, hfail). The input term
calls the K reader's own input_check (INPUT_COUNTERS) on the same windows.

VALIDITY, each its own name, the first that applies wins; an invalid capture is never read and the row is repeated (once; a second INVALID of the same name is a finding, G10):
  NO-BANNER      no "=== Aminds IMAGE:" line
  WRONG-IMAGE    the banner is not name r0590-f with EXACTLY the shipped configuration plus the disk State of the Art (Spaceballs).adf (the K reader's SHIPPED_CFG, closed world: another
                 release's name (r0588-f), another diskette, a hash image, an extra or missing token, "unpaced=on" are all refused)
  FATAL          a FATAL line (the machine halted)
  NO-FLIP        a status line with " flip: refused" or " flip: torn" (not the shipped pipeline)
  DAMAGED        a status line cut or unreadable (the receive path, R-UART-RX-DAMAGE) - including a window whose aw block is absent or unparsed -, a window lost, t falling (a
                 reset), the first window not t=5, no window at all, a cumulative counter (cdrop, fdrop, frep) lower than in the window before (a counter reset, Gate 2 F7)
  BOOST-REFUSED  the median pmu cyc under 8.25e9 (1.5 GHz reads about 7.5e9 a 5 s window, 1.8 GHz about 9.0e9; the midpoint; valid at ratio 100 only: this reader is for the PACED image)
  SHORT          the capture must hold a window with t >= 270 AND its last window's frame >= 13,020 (12,770 + 250); the first condition that fails is named. The frame condition is
                 implied by the time condition in any paced capture (field 13,020 is reached near t=261): kept as R0588's, reachable only synthetically (Gate 2 F6)
  INPUT          a machine-bound USB counter (K reader's INPUT_COUNTERS) differs between the first and the last untorn USB snapshot, or is absent from the status block; and "INPUT
                 cannot be read" (no untorn snapshot at all) is INVALID too (INPUT-UNREADABLE, Gate 3 decision D-F4). A non-zero counter in the FIRST window is printed as a note, not judged
  NO-FIELDS      the counted windows (t = 30..270) hold no aw field at all: no denominator (Gate 3 decision D-F5)
THEN THE TERMS (exit 1 when valid and one fails; each named with its figure):
  T1 ratio < 100 in any window (all windows from t=5; --ratio-from T moves the start, default 5; his bound "every window")
  T2 throttled != 0 in any window
  T3 lead_min_us < -5000 in any window from t=5 (B-LATE, rule L as on Spooky Town; a window whose aw block says lead "none" has no lead and is not judged, printed)
  T4 never shown = cdrop + fdrop over the windows t = 30..270: 1000 x n > 80 x fields fails
  T5 repeated = frep over the same windows: 1000 x n > 80 x fields fails
  Counted windows: label t in [30, 270]; fields = the sum of their aw fields; the deltas are the differences of the cumulative counters; windows past t=270 are printed, not
  counted. The comparison is on INTEGERS; the two-decimal figure is for the reading only and, on a FAIL, the integer comparison is printed beside it (80.004 prints 80.00 and fails).
Exit: 0 valid and every term holds; 1 valid and a term fails; 3 invalid (repeat the row); 2 unreadable; 4 usage.
"""
import importlib.util, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
# the K reader, read-only. AMINDS_K_READER_PATH exists for the mutant runner only (a mutant is a copy of THIS file in a scratch directory, which cannot find the K reader by a relative path)
K_PATH = os.environ.get("AMINDS_K_READER_PATH") or os.path.join(HERE, "..", "..", "..", "R0589_Unpaced_Capacity", "tests", "target", "read_k_unpaced_r0589.py")


def _load_k():
    spec = importlib.util.spec_from_file_location("k_reader_r0589", K_PATH)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


try:
    K = _load_k()
except Exception as e:                                      # an import fault: the fallback of the spec section 3 is NOT silently taken
    print("IMPORT FAULT: the K reader cannot be loaded from %s: %s" % (K_PATH, e))
    sys.exit(2)

SOTA = "State of the Art (Spaceballs).adf"
NAME = "r0590-f"
BOOST_MIN_CYC = 8250000000    # 8.25e9: the midpoint of about 7.5e9 (1.5 GHz) and about 9.0e9 (1.8 GHz) per 5 s window, R0587/R0588
END_FIELD = 12770             # the dancer leaves, the white page (docs/research/r0547_sota_music_tempo/findings.md)
MIN_LAST_FRAME = END_FIELD + 250
STOP_T = 270                  # the last counted window and the capture's required reach (ADR-0095 D5, ratified; put to him inside Q1 and ratified by his "a")
COUNT_FROM = 30               # his "da t=30"
LIMIT = 80                    # his number: at most 80 per 1000
LEAD_MIN = -5000              # rule L's -5,000 us (B-LATE)
FIRST_T = 5
KEYS = ("fl", "fp", "cdrop", "fdrop", "frep", "fskip", "fmis", "fcl", "fancbad", "fstall", "flate", "early", "mix", "hfail")
MONOTONIC = ("cdrop", "fdrop", "frep")      # the cumulative counters the judged terms are differences of (Gate 2 F7)
EXTRA1 = re.compile(r" flip: on n=\d+ .*? fl=(\d+) fp=(\d+) cdrop=\d+ fdrop=\d+ frep=\d+ fskip=(\d+) fmis=(\d+) ")
FLIP2 = re.compile(r" fcl=(\d+) fcmax=(\d+) ")
CAUSE = ("CAUSE (ADR-0084 A-5, B-CAUSE; research-dropped-frames, graded there): 'never shown' (cdrop + fdrop) and 'repeated' (frep) are PRESENTATION figures, not machine ones - the machine was "
         "not late. A the beat of the machine's 49.920 Hz against the HDMI's 50.000 Hz (a floor of 1.59 repeats per 1000); B the hold window of five buffers (cdrop and frep); C publication "
         "jitter from State of the Art's long machine steps (fdrop; inferred, not measured per field). A real Amiga 500 on a PAL television shows every field once; every drop and repeat "
         "is a departure of the presentation. Open row R-PRES-DROPS.")


def parse_window(l):
    """-> dict, cut=True when the line is not a complete status line (the K reader's parse plus the flip counters it does not keep)"""
    w = K.parse_window(l)
    if w.get("cut"):
        return w
    e1, e2, f3, hf = EXTRA1.search(l), FLIP2.search(l), K.FLIP3.search(l), K.HFAIL.search(l)
    if not (e1 and e2 and f3 and hf):
        return {"t": w["t"], "cut": True}
    w["fl"], w["fp"], w["fskip"], w["fmis"] = (int(x) for x in e1.groups())
    w["fcl"] = int(e2.group(1))
    w["fancbad"], w["fstall"], w["flate"], w["early"], w["mix"] = (int(x) for x in f3.groups())
    w["hfail"] = int(hf.group(1))
    return w


def load(path):
    return K.load(path)


def counted(w):
    return COUNT_FROM <= w["t"] <= STOP_T


def validity(lines):
    """-> (name, why, windows); name None = valid. Windows are returned for the invalid cases only when they exist (the reading never prints them)."""
    ban = None
    for l in lines:
        m = K.BANNER.search(l)
        if m:
            ban = m
            break
    if not ban:
        return "NO-BANNER", "no '=== Aminds IMAGE:' line in the capture", []
    name, cfg = ban.group(1), ban.group(2)
    want = K.SHIPPED_CFG.format(disk=SOTA)
    if name != NAME or cfg != want:
        gt, wt = cfg.split(" "), want.split(" ")
        miss, extra = [x for x in wt if x not in gt], [x for x in gt if x not in wt]
        return "WRONG-IMAGE", "banner name %s (want %s); %s" % (name, NAME, ("configuration: missing %s, extra %s" % (miss or "none", extra or "none")) if cfg != want else "configuration ok"), []
    fat = [l for l in lines if "FATAL" in l]
    if fat:
        return "FATAL", fat[0].strip()[:160], []
    stat = [l for l in lines if l.startswith("[R0449 KS] t=")]
    if any(" flip: refused" in l or " flip: torn" in l for l in stat):
        return "NO-FLIP", "a status line says flip: refused or flip: torn (the flip core is not running)", []
    ws = [parse_window(l) for l in stat]
    cut = [w["t"] for w in ws if w["cut"]]
    good = [w for w in ws if not w["cut"]]
    if cut:
        return "DAMAGED", "status line cut or unreadable at t=%s (an aw block that is absent or unparsed is a cut line)" % ",".join(str(x) for x in cut[:5]), good
    if not good:
        return "DAMAGED", "no window at all (the capture holds no complete status line)", []
    prev = None
    for w in good:
        if prev is not None and w["t"] < prev["t"]:
            return "DAMAGED", "t falls from %d to %d (a reset in the run)" % (prev["t"], w["t"]), good
        if prev is not None and w["t"] != prev["t"] + 5:
            return "DAMAGED", "a window is missing between t=%d and t=%d" % (prev["t"], w["t"]), good
        if prev is not None:
            for k in MONOTONIC:
                if w[k] < prev[k]:
                    return "DAMAGED", "the cumulative %s falls from %d to %d at t=%d (a counter reset in the run)" % (k, prev[k], w[k], w["t"]), good
        prev = w
    if good[0]["t"] != FIRST_T:
        return "DAMAGED", "the first window is t=%d, not %d" % (good[0]["t"], FIRST_T), good
    cs = sorted(w["cyc"] for w in good)
    med = cs[len(cs) // 2] if len(cs) % 2 else (cs[len(cs) // 2 - 1] + cs[len(cs) // 2]) // 2
    if med < BOOST_MIN_CYC:
        return "BOOST-REFUSED", "median pmu cyc %d < %d (1.5 GHz reads about 7.5e9 a 5 s window, 1.8 GHz about 9.0e9)" % (med, BOOST_MIN_CYC), good
    last = good[-1]
    if last["t"] < STOP_T:
        return "SHORT", "the last window is t=%d < %d: the capture ends before the span t=30..270 is complete" % (last["t"], STOP_T), good
    if last["frame"] < MIN_LAST_FRAME:
        return "SHORT", "the last frame %d (t=%d) < %d: the capture ends before the demo's end page (field %d) and a window past it" % (last["frame"], last["t"], MIN_LAST_FRAME, END_FIELD), good
    inc, _ = K.input_check(good)
    full = [w for w in good if not w["usb_torn"]]
    if not full:
        return "INPUT", "INPUT-UNREADABLE: no untorn USB snapshot in the capture, so input cannot be told from idle (the row is repeated)", good
    if inc:
        return "INPUT", "a machine-bound USB counter increased or is absent: %s" % "; ".join(inc[:4]), good
    if sum(w["aw_fields"] for w in good if counted(w)) == 0:
        return "NO-FIELDS", "the counted windows (t=%d..%d) hold no aw field: no denominator" % (COUNT_FROM, STOP_T), good
    return None, "ok", good


def deltas(good):
    out, prev = [], {k: 0 for k in KEYS}
    for w in good:
        c = {k: w[k] for k in KEYS}
        out.append({k: c[k] - prev[k] for k in KEYS})
        prev = c
    return out


def over(n, fields):
    """the bound, on integers: True when n per 1000 fields is ABOVE 80"""
    return 1000 * n > LIMIT * fields


def terms(good, ratio_from=FIRST_T):
    """-> (list of (id, holds, text)), figures. Pure function of the windows, used by the reading and by the selftest."""
    D = deltas(good)
    cw = [(w, d) for w, d in zip(good, D) if counted(w)]
    fields = sum(w["aw_fields"] for w, _ in cw)
    nshown = sum(d["cdrop"] + d["fdrop"] for _, d in cw)
    nrep = sum(d["frep"] for _, d in cw)
    below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] < 100]
    thr = [w["t"] for w in good if w["thr"] != 0]
    late = [(w["t"], w["lead"]) for w in good if w["t"] >= FIRST_T and w["lead"] is not None and w["lead"] < LEAD_MIN]
    p = lambda n: (1000.0 * n / fields) if fields else 0.0
    cmpf = lambda n: "1000 x %d = %d versus %d x %d = %d" % (n, 1000 * n, LIMIT, fields, LIMIT * fields)
    res = [
        ("T1", not below, "ratio below 100 at t=%s" % ",".join(map(str, below[:8])) if below else "ratio >= 100 in every window from t=%d" % ratio_from),
        ("T2", not thr, "throttled at t=%s" % ",".join(map(str, thr[:8])) if thr else "throttled 0 in every window"),
        ("T3", not late, ("lead_min_us below %d at t=%s (worst %d)" % (LEAD_MIN, ",".join(str(t) for t, _ in late[:8]), min(v for _, v in late))) if late else "lead_min_us >= %d in every window with a lead" % LEAD_MIN),
        ("T4", not over(nshown, fields), "never shown %d of %d fields (%.2f per 1000) %s %d [%s]" % (nshown, fields, p(nshown), ">" if over(nshown, fields) else "<=", LIMIT, cmpf(nshown))),
        ("T5", not over(nrep, fields), "repeated %d of %d fields (%.2f per 1000) %s %d [%s]" % (nrep, fields, p(nrep), ">" if over(nrep, fields) else "<=", LIMIT, cmpf(nrep))),
    ]
    return res, {"fields": fields, "shown": nshown, "rep": nrep, "windows": len(cw), "D": D, "cw": cw}


def read(good, ratio_from=FIRST_T, out=print):
    res, fg = terms(good, ratio_from)
    D = fg["D"]
    out("   t   frame ratio lead_min_us aw_late aw_fields cnt d_cdrop d_fdrop d_frep d_fskip d_late(flip) throttled")
    for w, d in zip(good, D):
        out("%4d %7d %5d %11s %7d %9d  %s %7d %7d %6d %7d %13d  0x%08x" % (w["t"], w["frame"], w["ratio"], "none" if w["lead"] is None else w["lead"], w["aw_late"], w["aw_fields"],
            "*" if counted(w) else " ", d["cdrop"], d["fdrop"], d["frep"], d["fskip"], d["flate"], w["thr"]))
    cw, fields = fg["cw"], fg["fields"]
    sums = {k: sum(d[k] for _, d in cw) for k in KEYS}
    leads = [w["lead"] for w in good if w["lead"] is not None]
    nolead = [w["t"] for w in good if w["lead"] is None]
    nofield = [w["t"] for w in good if w["aw_fields"] == 0]
    past = [(w, d) for w, d in cw if w["frame"] > END_FIELD]
    out("summary: %d windows (t=%d..%d, last frame %d); counted t=%d..%d (marked *): %d windows, %d aw fields" % (len(good), good[0]["t"], good[-1]["t"], good[-1]["frame"], COUNT_FROM, STOP_T, fg["windows"], fields))
    out("span: the counted windows end at t=%d, the session's choice put to him inside Q1 ('persi contati da 30 s a 270 s') and ratified by his 'a'; %d counted window(s) (t=%s) end after field %d "
        "(the end page) and hold %d of the %d counted fields" % (STOP_T, len(past), ",".join(str(w["t"]) for w, _ in past), END_FIELD, sum(w["aw_fields"] for w, _ in past), fields))
    out("ratio: the printed integer percent (rounded to nearest, so a printed 100 may be 99.5..100.49); %d window(s) below 100 from t=%d" % (len([1 for w in good if w["t"] >= ratio_from and w["ratio"] < 100]), ratio_from))
    out("health: throttled != 0 in %d window(s); min/median/max pmu cyc %d/%d/%d" % (len([1 for w in good if w["thr"]]), min(w["cyc"] for w in good), sorted(w["cyc"] for w in good)[len(good) // 2], max(w["cyc"] for w in good)))
    out("LATE (aw): worst lead_min_us %s over %d window(s) with a lead; windows with no lead (not judged): %s; windows with aw fields = 0 (lead not judged): %s; strict aw late fields %d "
        "(counted windows; a late field with lead >= %d does not fail T3)" % (min(leads) if leads else "none", len(leads), ",".join(map(str, nolead)) or "none", ",".join(map(str, nofield)) or "none", sum(w["aw_late"] for w, _ in cw), LEAD_MIN))
    out("DROPPED / REPEATED (flip block, increases over the counted windows): cdrop %d, fdrop %d, frep %d; fskip %d, fmis %d, fcl %d, flip late %d, fancbad %d, fstall %d, hfail %d"
        % (sums["cdrop"], sums["fdrop"], sums["frep"], sums["fskip"], sums["fmis"], sums["fcl"], sums["flate"], sums["fancbad"], sums["fstall"], sums["hfail"]))
    _, note = K.input_check(good)
    if note:
        out(note)
    for tid, holds, text in res:
        out("%s %s: %s" % (tid, "HOLDS" if holds else "FAILS", text))
    out("the bound (ADR-0084 A-5; his number 80, one run's measure, R5): T1-T5 %s" % ("all hold" if all(h for _, h, _ in res) else "NOT all hold"))
    out(CAUSE)
    return [("%s %s" % (tid, text)) for tid, holds, text in res if not holds]


def main(a):
    ratio_from, args, i = FIRST_T, [], 0
    while i < len(a):
        if a[i] == "--ratio-from" and i + 1 < len(a):
            try:
                ratio_from = int(a[i + 1])
            except ValueError:
                print(__doc__)
                return 4
            i += 2
        else:
            args.append(a[i])
            i += 1
    if len(args) != 1:
        print(__doc__)
        return 4
    try:
        lines, nul = load(args[0])
    except OSError as e:
        print("unreadable: %s" % e)
        return 2
    name, why, good = validity(lines)
    print("capture %s: %d NUL byte(s) removed before reading (the file itself is not modified)" % (args[0].rsplit("/", 1)[-1], nul))
    if name:
        print("INVALID %s: %s" % (name, why))
        print("F READING: INVALID (not read; the row is repeated)")
        return 3
    fail = read(good, ratio_from)
    if fail:
        print("F READING: VALID, FAILS: %s" % "; ".join(fail))
        return 1
    print("F READING: VALID, bound holds (T1-T5)")
    return 0


# ---------------------------------------------------------------- selftest (synthetic lines; the real-capture cases are in inject_sitting_r0590.sh)
def synth(t, frame=None, ratio=100, thr=0, lead=3000, late=0, cyc=9000000000, fields=250, cdrop=0, fdrop=0, frep=0, tail=True, **kw):
    """one status line: R0589's template (usb blocks included) with the F reader's counters set"""
    l = K.synth(t, ratio=ratio, cyc=cyc, lead=0 if lead is None else lead, thr=thr, tail=tail, cdrop=cdrop, **kw)
    frame = int(round(t * 49.92)) if frame is None else frame
    for old, new in ((" frame=%d " % (t * 50), " frame=%d " % frame), (" fdrop=0 frep=0 ", " fdrop=%d frep=%d " % (fdrop, frep)), (" aw: fields=250 ", " aw: fields=%d " % fields),
                     (" lead_min_us=0 late=0 " if lead is None else " lead_min_us=%d late=0 " % lead, " lead_min_us=%s late=%d " % ("none" if lead is None else lead, late))):
        assert old in l, old
        l = l.replace(old, new, 1)
    return l


BAN = "=== Aminds IMAGE: %s [%s] ===" % (NAME, K.SHIPPED_CFG.format(disk=SOTA))


def series(drops=None, ts=None, **per):
    """lines for t = 5..275 (or ts); drops = {t: (cdrop, fdrop, frep)} as per-window INCREASES, accumulated into the cumulative counters; per = {name: {t: value}} per-window overrides"""
    drops, c, out = drops or {}, [0, 0, 0], []
    for t in (ts if ts is not None else range(5, 280, 5)):
        d = drops.get(t, (0, 0, 0))
        c = [c[0] + d[0], c[1] + d[1], c[2] + d[2]]
        kw = {k: v[t] for k, v in per.items() if t in v}
        out.append(synth(t, cdrop=c[0], fdrop=c[1], frep=c[2], **kw))
    return out


def selftest():
    ok = True

    def chk(n, got, want):
        nonlocal ok
        g = got == want
        ok &= g
        print("  [%s] %s: %s" % ("PASS" if g else "FAIL", n, got))
    full = [BAN] + series()
    v = lambda L: validity(L)[0]
    chk("a clean full capture is valid", v(full), None)
    chk("no banner", v(full[1:]), "NO-BANNER")
    chk("R0588's banner (another release)", v([BAN.replace("r0590-f", "r0588-f")] + full[1:]), "WRONG-IMAGE")
    chk("another diskette", v([BAN.replace("State of the Art (Spaceballs)", "Wb13_1")] + full[1:]), "WRONG-IMAGE")
    chk("a hash image", v([BAN.replace("flip-core=on", "board-hash=on flip-core=on")] + full[1:]), "WRONG-IMAGE")
    chk("an unpaced banner (unpaced=on)", v([BAN.replace(" flip-cut=on ", " flip-cut=on unpaced=on ")] + full[1:]), "WRONG-IMAGE")
    chk("a missing token (usb-pad2=on)", v([BAN.replace(" usb-pad2=on", "")] + full[1:]), "WRONG-IMAGE")
    chk("a FATAL line", v(full + ["FATAL site=status"]), "FATAL")
    chk("flip: refused", v([BAN] + [l.replace(" flip: on n=5 ", " flip: refused ") if "t=100s" in l else l for l in full[1:]]), "NO-FLIP")
    chk("flip: torn", v([BAN] + [l.replace(" flip: on n=5 ", " flip: torn ") if "t=100s" in l else l for l in full[1:]]), "NO-FLIP")
    chk("a cut last status line", v(full[:-1] + [synth(275, tail=False)]), "DAMAGED")
    chk("an aw block absent from one line is a cut line", v([BAN] + [re.sub(r" aw: fields=.*? throttled=", " throttled=", l) if "t=100s" in l else l for l in full[1:]]), "DAMAGED")
    chk("a lost window", v([l for l in full if "t=100s" not in l]), "DAMAGED")
    chk("a flip counter block cut (fcl absent from one line) is a cut line", v([BAN] + [l.replace(" fcl=0 fcmax=0 ", " ") if "t=100s" in l else l for l in full[1:]]), "DAMAGED")
    chk("t falling (a reset)", v(full[:21] + [synth(5)] + full[21:]), "DAMAGED")
    chk("the first window is not t=5", v([BAN] + series(ts=range(10, 280, 5))), "DAMAGED")
    chk("a cumulative cdrop that falls", v([BAN] + [synth(t, cdrop=(3 if 100 <= t < 105 else 0)) for t in range(5, 280, 5)]), "DAMAGED")
    chk("a cumulative frep that falls", v([BAN] + [synth(t, frep=(7 if t == 50 else 0)) for t in range(5, 280, 5)]), "DAMAGED")
    chk("1.5 GHz", v([BAN] + series(cyc={t: 7500000000 for t in range(5, 280, 5)})), "BOOST-REFUSED")
    chk("cut at t=265 (a real-shaped capture): SHORT by the time", v([BAN] + series(ts=range(5, 270, 5))), "SHORT")
    chk("cut at t=255: SHORT", v([BAN] + series(ts=range(5, 260, 5))), "SHORT")
    chk("AT-3b synthetic: a window at t=270 but the last frame 13,019 < 13,020: SHORT by the frame",
        validity([BAN] + series(ts=range(5, 275, 5), frame={t: (13019 if t == 270 else int(round(t * 49.92))) for t in range(5, 275, 5)}))[1][:30], "the last frame 13019 (t=270) <")
    chk("AT-3b: the same with 13,020 is valid", v([BAN] + series(ts=range(5, 275, 5), frame={t: (13020 if t == 270 else int(round(t * 49.92))) for t in range(5, 275, 5)})), None)
    chk("AT-3c: a window at t=270 with the real frame (13,478) is valid", v([BAN] + series(ts=range(5, 275, 5))), None)
    chk("no window", v([BAN]), "DAMAGED")
    # F4 / G3 the input term, on the same windows
    kb_inc = lambda t0: ("rep=1 short=0 edge=%d fr=1 drop=0 hold=0 idle=1/0/0 prot=1/0/0 led=1/1/0/0/0 mnt=1/0 skip=0 kbwr=1 wr=1 rd=1" % 2)
    base_kb = "rep=0 short=0 edge=0 fr=1 drop=0 hold=0 idle=1/0/0 prot=1/0/0 led=1/1/0/0/0 mnt=1/0 skip=0 kbwr=1 wr=1 rd=1"
    chk("AT-3d a key edge from t=100: INPUT", v([BAN] + series(kb={t: kb_inc(t) for t in range(100, 280, 5)})), "INPUT")
    chk("AT-3d the menu opened (dm_opens): INPUT", v([BAN] + series(dm={t: 1 for t in range(200, 280, 5)})), "INPUT")
    chk("AT-3d idle: the calibrated pattern is not input", v(full), None)
    torn = [BAN] + [l.replace(" kb: " + base_kb + " ", " kb: - ") for l in full[1:]]
    chk("AT-3d every snapshot torn: INPUT cannot be read, INVALID", (v(torn), validity(torn)[1][:20]), ("INPUT", "INPUT-UNREADABLE: no"))
    chk("AT-3d a counter absent from the status block (kb.rep): INVALID INPUT", v([BAN] + [l.replace(" rep=0 short=0 edge=0", " short=0 edge=0") for l in full[1:]]), "INPUT")
    first = validity([BAN] + series(kb={t: base_kb.replace("rep=0", "rep=3") for t in range(5, 280, 5)}))
    o = []
    if first[0] is None:
        read(first[2], out=o.append)
    chk("AT-3d a counter non-zero at t=5 and constant: NOT judged, the note is printed", (first[0], any("NOTE the first window" in x for x in o)), (None, True))
    # fields = 0 (G4)
    chk("AT-1c fields = 0 in every counted window: NO-FIELDS", v([BAN] + series(fields={t: 0 for t in range(5, 280, 5)})), "NO-FIELDS")
    chk("G4 a window with aw fields = 0 is read (lead none), not invalid", v([BAN] + series(fields={100: 0}, lead={100: None})), None)
    rd = lambda L, **k: read(validity([BAN] + L)[2], out=lambda *_: None, **k)
    chk("G4 that window's lead is not judged (T3 holds)", terms(validity([BAN] + series(fields={100: 0}, lead={100: None}))[2])[0][2][1], True)
    # the terms, each alone (AT-1b)
    chk("AT-1b T1 ratio 99 at t=5 (the first window is not excused)", rd(series(ratio={5: 99})), ["T1 ratio below 100 at t=5"])
    chk("AT-1b T1 ratio 99 at t=20", rd(series(ratio={20: 99})), ["T1 ratio below 100 at t=20"])
    chk("AT-1b T1 ratio 99 at t=40", rd(series(ratio={40: 99})), ["T1 ratio below 100 at t=40"])
    chk("AT-1b T1 ratio 100 everywhere holds", rd(series()), [])
    chk("T1 --ratio-from 30 excuses t=20 (the option, not the default)", rd(series(ratio={20: 99}), ratio_from=30), [])
    chk("AT-1b T2 throttled (current bits) at t=50", rd(series(thr={50: 8})), ["T2 throttled at t=50"])
    chk("AT-1b T2 throttled (sticky bits 16-19) at t=50", rd(series(thr={50: 0x40000})), ["T2 throttled at t=50"])
    chk("AT-1b T2 throttled at t=5 (the first window)", rd(series(thr={5: 8})), ["T2 throttled at t=5"])
    chk("AT-1b T3 lead -5001 at t=10 FAILS", any(x.startswith("T3 lead_min_us below -5000 at t=10 (worst") for x in rd(series(lead={10: -5001}))), True)
    chk("AT-1b T3 lead -5000 at t=10 HOLDS", rd(series(lead={10: -5000})), [])
    chk("AT-1b T3 lead -5001 at t=5 (the first window) FAILS", any(x.startswith("T3 lead_min_us below -5000 at t=5 (worst") for x in rd(series(lead={5: -5001}))), True)
    chk("T3 a late field with lead >= -5000 does not fail", rd(series(lead={10: -4999}, late={10: 3})), [])
    # the bound T4, T5: 49 counted windows x 250 = 12,250 fields: 80.0 per 1000 = 980 exactly
    at = lambda n, t=100, kind=0: rd(series(drops={t: tuple(n if i == kind else 0 for i in range(3))}))
    chk("AT-2a never shown 980 of 12,250 (exactly 80.0): HOLDS", at(980), [])
    chk("AT-2b never shown 981 of 12,250 (80.08): FAILS, named with its number", any(x.startswith("T4 never shown 981 of 12250 fields (80.08 per 1000) > 80") for x in at(981)), True)
    chk("AT-2a repeated 980 (80.0): HOLDS", at(980, kind=2), [])
    chk("AT-2b repeated 981 (80.08): FAILS", any(x.startswith("T5 repeated 981 of 12250 fields (80.08 per 1000) > 80") for x in at(981, kind=2)), True)
    chk("AT-2 the sum cdrop + fdrop is what counts (500 + 481)", rd(series(drops={100: (500, 481, 0)}))[0][:2], "T4")
    chk("AT-2 the sum cdrop + fdrop at 500 + 480 holds", rd(series(drops={100: (500, 480, 0)})), [])
    chk("AT-2 literal 12,500 fields: 1000 holds, 1001 fails", (rd(series(drops={100: (1000, 0, 0)}, fields={100: 500})), len(rd(series(drops={100: (1001, 0, 0)}, fields={100: 500})))), ([], 1))
    chk("AT-2 80.01 per 1000 fails and prints 80.01 (an integer test: a rounded float would pass it)",
        any(x.startswith("T4 never shown 8001 of 100000 fields (80.01 per 1000) > 80") for x in rd(series(drops={100: (8001, 0, 0)}, fields={100: 88000}))), True)
    chk("each term alone: a T4 failure leaves T5 holding", [x[:2] for x in rd(series(drops={100: (981, 0, 0)}))], ["T4"])
    chk("both T4 and T5 named together", [x[:2] for x in rd(series(drops={100: (981, 0, 981)}))], ["T4", "T5"])
    # the span (AT-2c, G1)
    chk("AT-2c t=30 is counted: 981 at t=30 fails", [x[:2] for x in rd(series(drops={30: (981, 0, 0)}))], ["T4"])
    chk("AT-2c t=25 is not counted (981 at t=25, fields of t=25 = 1): holds", rd(series(drops={25: (981, 0, 0)}, fields={25: 1})), [])
    chk("G1 t=270 itself is counted: 981 at t=270 fails", [x[:2] for x in rd(series(drops={270: (981, 0, 0)}))], ["T4"])
    chk("AT-2c t=275 is printed, not counted: a huge cdrop at t=275 holds", rd(series(drops={275: (100000, 0, 0)})), [])
    chk("AT-2c t=275's fields are not in the denominator (fields 12,250)", terms(validity([BAN] + series(fields={275: 99999}))[2])[1]["fields"], 12250)
    chk("F1 the reading prints how many counted fields lie past the end page", any("hold 750 of the 12250" in x for x in (lambda o: (read(validity(full)[2], out=o.append), o)[1])([])), True)
    # the cause is printed once, the final line is printed by main
    o = []
    read(validity(full)[2], out=o.append)
    chk("the cause sentence is printed once", sum(1 for x in o if x.startswith("CAUSE")), 1)
    chk("on a FAIL the integer comparison is printed beside the figure (F9)", any("[1000 x 981 = 981000 versus 80 x 12250 = 980000]" in x for x in (lambda o2: (read(validity([BAN] + series(drops={100: (981, 0, 0)}))[2], out=o2.append), o2)[1])([])), True)
    # the input term imports the K reader's own function (one parser)
    chk("one parser: this reader's window is the K reader's window plus the flip counters", parse_window(full[1])["usb"] == K.parse_window(full[1])["usb"], True)
    print("read_f_sota_r0590 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    if sys.argv[1:2] == ["--selftest"]:
        sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
