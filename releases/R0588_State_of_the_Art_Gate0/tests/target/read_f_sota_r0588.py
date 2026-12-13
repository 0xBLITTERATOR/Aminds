#!/usr/bin/env python3
"""R0588 Gate 0 - THE READER OF THE F ROW: State of the Art on the shipped image (arm_boost=1), from power-on to past the demo's end (clause F of the milestone:
"paced, `ratio` never below 100, with a stated bound on fields dropped or late"). It READS; it does not set the bound: the bound is Francesco's number
(STATE_OF_THE_ART_MILESTONE_STATE.md, B1-B3), filled from this reading. It prints every option's verdict beside the numbers and judges only what is not his to choose:
the row's VALIDITY (an invalid capture is repeated, never read) and the two facts of the Roadmap's sentence that carry no number: `ratio` and the board's health.

  python3 -I -B read_f_sota_r0588.py [--ratio-from T] [--b3 N,M] <capture.log>
  python3 -I -B read_f_sota_r0588.py --selftest

What a window is: the "[R0449 KS] t=<s>s ..." status line, every 5 s of MACHINE time (guest.c:1276 prints it: `t` = cck / CCK_HZ). Counters read (all cumulative since power-on unless said):
  ratio          per window, machine cck over wall time x100, rounded to nearest (guest.c:1260-1262, printed :1276; the governor holds a paced machine at 100; 99.5 prints 100)
  aw: fields / lead_min_us / late     PER WINDOW (am_audio_rs_window.c:128; main.c:3070): the paced fields of the window, the smallest lead (deadline minus the field's
                 end, us; negative = the field ended after its deadline) and the number of fields with lead < 0 (the strict `late`, R0489)
  flip: cdrop    cumulative (smp_flip_cells.h:97): core 0's cut found no free buffer, the field was NOT published (a field never shown)
  flip: fdrop    cumulative (smp_flip_cells.h:140, :390, :410): published fields that core 2 skipped, a newer one taken (a field published and never shown)
  flip: frep     cumulative (smp_flip_cells.h:137, :384, :392): core 2's flip target found nothing new, the previous picture stayed (a repeat)
  flip: late/early  cumulative (smp_flip_worker_main.c:253-254): the flip's mailbox post issued later than l_late_us after its target / before it (NOT a machine field late)
  flip: fskip, fmis, fcl, fancbad, fstall, hfail  as printed (main.c:2815-2832)
  throttled / pmu cyc   the board's health and the clock witness (cyc about 9.0e9 a window at 1.8 GHz, 7.5e9 at 1.5 GHz)
VALIDITY (each its own name; the first that applies wins):
  INVALID NO-BANNER     no "=== Aminds IMAGE:" line
  INVALID WRONG-IMAGE   the banner is not name r0588-f, disk State of the Art (Spaceballs).adf, flip-core=on flip-cut=on smp-cores=on simd=neon, without board-hash
  INVALID FATAL         a FATAL line in the capture (the machine halted)
  INVALID NO-FLIP       a status line with " flip: refused" or " flip: torn" (not the shipped machine)
  INVALID DAMAGED       a status line cut or unreadable (the receive path's damage, R-UART-RX-DAMAGE), a gap in t, a reset (t falling), or NO window
  INVALID BOOST-REFUSED the median pmu cyc of the windows is under 8.25e9 (the board ran at 1.5 GHz; the row is repeated with the folder's config.txt, as R0587)
  INVALID SHORT         the last frame is under 13,020 (the dancer leaves at field 12,770, docs/research/r0547_sota_music_tempo/findings.md, plus one window of 250)
then READ: exit 0 iff `ratio` >= 100 in every window from --ratio-from (default 30) and throttled = 0 everywhere; exit 1 (a named reading failure) otherwise; the windows
before --ratio-from are printed, counted, and judged only if --ratio-from 0 is given (his question: how the first 30 s are read).
Exit: 0 valid and read clean, 1 valid and read failing, 3 invalid, 2 unreadable, 4 usage.
"""
import re, sys

BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[([^\]]*)\] ===")
HEAD = re.compile(r"^\[R0449 KS\] t=(\d+)s frame=(\d+) ")
RATIO = re.compile(r" ratio=(\d+) ")
THR = re.compile(r" throttled=0x([0-9A-Fa-f]+)")
TEMP = re.compile(r" temp_mC=\d+\s*$")
CYC = re.compile(r" pmu: inst=\d+ cyc=(\d+) ")
AW = re.compile(r" aw: fields=(\d+) fill_min=(\S+) rs_step=\S+ lead_min_us=(\S+) late=(\d+)")
FLIP1 = re.compile(r" flip: on n=\d+ .*? fl=(\d+) fp=(\d+) cdrop=(\d+) fdrop=(\d+) frep=(\d+) fskip=(\d+) fmis=(\d+) ")
FLIP2 = re.compile(r" fcl=(\d+) fcmax=(\d+) ")
FLIP3 = re.compile(r" fancbad=(\d+) fstall=(\d+) late=(\d+) early=(\d+) mix=(\d+) ")
HFAIL = re.compile(r" hfail=(\d+) ")
BOOST_MIN_CYC = 8250000000
END_FIELD = 12770          # the dancer leaves, the white page (R0547 findings.md)
MIN_LAST_FRAME = END_FIELD + 250
KEYS = ("fl", "fp", "cdrop", "fdrop", "frep", "fskip", "fmis", "fcl", "fancbad", "fstall", "flate", "early", "mix", "hfail")


def parse_window(l):
    """-> dict or None (None = the line is not a complete status line)."""
    h = HEAD.match(l)
    if not h: return None
    r, th, a, cy, f1, f2, f3, hf = RATIO.search(l), THR.search(l), AW.search(l), CYC.search(l), FLIP1.search(l), FLIP2.search(l), FLIP3.search(l), HFAIL.search(l)
    if not (r and th and a and cy and f1 and f2 and f3 and hf and TEMP.search(l)): return {"t": int(h.group(1)), "cut": True}
    w = {"t": int(h.group(1)), "frame": int(h.group(2)), "ratio": int(r.group(1)), "thr": int(th.group(1), 16), "cyc": int(cy.group(1)), "cut": False,
         "aw_fields": int(a.group(1)), "lead": None if a.group(3) == "none" else int(a.group(3)), "aw_late": int(a.group(4))}
    for k, v in zip(("fl", "fp", "cdrop", "fdrop", "frep", "fskip", "fmis"), f1.groups()): w[k] = int(v)
    w["fcl"] = int(f2.group(1))
    w["fancbad"], w["fstall"], w["flate"], w["early"], w["mix"] = (int(x) for x in f3.groups())
    w["hfail"] = int(hf.group(1))
    return w


def load(path):
    raw = open(path, "rb").read()
    nul = raw.count(b"\0")
    lines = raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    return lines, nul


def validity(lines, nul):
    """-> (name, why, windows) ; name None = valid."""
    ban = None
    for l in lines:
        m = BANNER.search(l)
        if m: ban = m; break
    if not ban: return "NO-BANNER", "no '=== Aminds IMAGE:' line in the capture", []
    name, opts = ban.group(1), ban.group(2)
    need = ["flip-core=on", "flip-cut=on", "smp-cores=on", "simd=neon", "disk=State of the Art (Spaceballs).adf"]
    miss = [x for x in need if x not in opts] + (["board-hash"] if "board-hash=on" in opts else [])
    if name != "r0588-f" or miss: return "WRONG-IMAGE", "banner name %s, options %s" % (name, ("missing/forbidden " + ",".join(miss)) if miss else "ok"), []
    fat = [l for l in lines if "FATAL" in l]
    if fat: return "FATAL", fat[0][:120], []
    stat = [l for l in lines if l.startswith("[R0449 KS] t=")]
    if any(" flip: refused" in l or " flip: torn" in l for l in stat): return "NO-FLIP", "a status line says flip: refused or torn", []
    ws = [parse_window(l) for l in stat]
    cut = [w["t"] for w in ws if w and w["cut"]]
    bad = [l[:40] for l, w in zip(stat, ws) if w is None]
    good = [w for w in ws if w and not w["cut"]]
    if cut or bad: return "DAMAGED", "status line cut or unreadable at t=%s" % (",".join(str(x) for x in cut[:5]) or bad[0]), good
    if not good: return "DAMAGED", "no window at all (the capture holds no complete status line)", []
    prev = None
    for w in good:
        if prev is not None and w["t"] < prev: return "DAMAGED", "t falls from %d to %d (a reset in the run)" % (prev, w["t"]), good
        if prev is not None and w["t"] != prev + 5: return "DAMAGED", "a window is missing between t=%d and t=%d" % (prev, w["t"]), good
        prev = w["t"]
    if good[0]["t"] != 5: return "DAMAGED", "the first window is t=%d, not 5" % good[0]["t"], good
    cs = sorted(w["cyc"] for w in good); med = cs[len(cs) // 2] if len(cs) % 2 else (cs[len(cs) // 2 - 1] + cs[len(cs) // 2]) // 2
    if med < BOOST_MIN_CYC: return "BOOST-REFUSED", "median pmu cyc %d < %d (1.5 GHz reads about 7.5e9 a 5 s window, 1.8 GHz about 9.0e9)" % (med, BOOST_MIN_CYC), good
    if good[-1]["frame"] < MIN_LAST_FRAME: return "SHORT", "last frame %d (t=%d) < %d: the capture ends before the demo's end page (field %d) and a window past it" % (good[-1]["frame"], good[-1]["t"], MIN_LAST_FRAME, END_FIELD), good
    return None, "ok", good


def deltas(good):
    out, prev = [], {k: 0 for k in KEYS}
    key = lambda w: {"fl": w["fl"], "fp": w["fp"], "cdrop": w["cdrop"], "fdrop": w["fdrop"], "frep": w["frep"], "fskip": w["fskip"], "fmis": w["fmis"], "fcl": w["fcl"],
                     "fancbad": w["fancbad"], "fstall": w["fstall"], "flate": w["flate"], "early": w["early"], "mix": w["mix"], "hfail": w["hfail"]}
    for w in good:
        c = key(w); d = {k: c[k] - prev[k] for k in KEYS}; prev = c; out.append(d)
    return out


def b3_arg(a):
    try:
        n, m = a.split(","); return float(n), float(m)
    except Exception:
        return None


def read(good, ratio_from=30, b3=None, out=print):
    D = deltas(good)
    out("   t   frame ratio lead_min_us aw_late aw_fields  d_cdrop d_fdrop d_frep d_fskip d_late(flip) throttled")
    for w, d in zip(good, D):
        out("%4d %7d %5d %11s %7d %9d  %7d %7d %6d %7d %13d  0x%08x" % (w["t"], w["frame"], w["ratio"], "none" if w["lead"] is None else w["lead"], w["aw_late"], w["aw_fields"],
            d["cdrop"], d["fdrop"], d["frep"], d["fskip"], d["flate"], w["thr"]))
    late_w = [(w, d) for w, d in zip(good, D) if w["t"] >= 30]
    allw = list(zip(good, D))
    fields = sum(w["aw_fields"] for w, _ in late_w)
    aw_late = sum(w["aw_late"] for w, _ in late_w)
    leads = [w["lead"] for w, _ in late_w if w["lead"] is not None]
    worst = min(leads) if leads else None
    sums = {k: sum(d[k] for _, d in late_w) for k in KEYS}
    below = [w["t"] for w in good if w["t"] >= ratio_from and w["ratio"] < 100]
    below30 = [w["t"] for w in good if w["t"] < 30 and w["ratio"] < 100]
    thr = [w["t"] for w in good if w["thr"] != 0]
    w_late = [w["t"] for w, _ in late_w if w["aw_late"] > 0]
    w_5ms = [w["t"] for w, _ in late_w if w["lead"] is not None and w["lead"] < -5000]
    per1000 = lambda n: (1000.0 * n / fields) if fields else 0.0
    out("summary: %d windows (t=%d..%d, last frame %d); from t=30: %d fields in %d windows" % (len(good), good[0]["t"], good[-1]["t"], good[-1]["frame"], fields, len(late_w)))
    out("ratio: %d window(s) below 100 from t=%d%s; in the first 30 s (t<30): %d window(s) below 100%s (a printed 100 may be 99.5..100.49)" % (len(below), ratio_from,
        (" (t=%s)" % ",".join(map(str, below[:8]))) if below else "", len(below30), (" (t=%s)" % ",".join(map(str, below30))) if below30 else ""))
    out("health: throttled != 0 in %d window(s)%s; min/median/max pmu cyc %d/%d/%d" % (len(thr), (" (t=%s)" % ",".join(map(str, thr[:8]))) if thr else "",
        min(w["cyc"] for w in good), sorted(w["cyc"] for w in good)[len(good) // 2], max(w["cyc"] for w in good)))
    out("LATE (aw, per paced field, from t=30): %d late field(s) of %d (%.2f per 1000); %d window(s) with a late field; worst lead_min_us %s; %d window(s) with lead_min_us < -5000"
        % (aw_late, fields, per1000(aw_late), len(w_late), worst, len(w_5ms)))
    out("DROPPED / REPEATED (flip block, increase from t=30): cdrop %d (%.2f per 1000 fields), fdrop %d (%.2f), frep %d (%.2f); fskip %d, fmis %d, fcl %d, flip late %d, fancbad %d, fstall %d, hfail %d"
        % (sums["cdrop"], per1000(sums["cdrop"]), sums["fdrop"], per1000(sums["fdrop"]), sums["frep"], per1000(sums["frep"]), sums["fskip"], sums["fmis"], sums["fcl"], sums["flate"], sums["fancbad"], sums["fstall"], sums["hfail"]))
    b1 = (not w_5ms) and (not below) and (not thr)
    b2 = aw_late == 0 and sums["cdrop"] == 0 and sums["fdrop"] == 0 and sums["frep"] == 0 and not below and not thr
    out("B1 (rule L as on Spooky Town: every window lead_min_us >= -5000, ratio 100, throttled 0): %s" % ("HOLDS" if b1 else "DOES NOT HOLD (%d window(s) under -5000, %d below 100, %d throttled)" % (len(w_5ms), len(below), len(thr))))
    out("B2 (strict from t=30: no late field, no cdrop/fdrop/frep): %s" % ("HOLDS" if b2 else "DOES NOT HOLD (late %d, cdrop %d, fdrop %d, frep %d)" % (aw_late, sums["cdrop"], sums["fdrop"], sums["frep"])))
    if b3:
        n, m = b3
        over_m = [w["t"] for w, _ in late_w if w["lead"] is not None and w["lead"] < -m * 1000]
        ok = per1000(aw_late) <= n and not over_m
        out("B3 (at most %g late per 1000 and none late by more than %g ms): %s (%.2f per 1000; %d window(s) later than %g ms)" % (n, m, "HOLDS" if ok else "DOES NOT HOLD", per1000(aw_late), len(over_m), m))
    else:
        out("B3 (N late per 1000, none later than M ms): N and M are his; not set, the numbers above are the distribution he sets them from")
    out("the bound is NOT judged here: B1-B3 are printed so that he can pick one with the numbers in hand")
    fail = (["ratio below 100 at t=%s" % ",".join(map(str, below[:8]))] if below else []) + (["throttled at t=%s" % ",".join(map(str, thr[:8]))] if thr else [])
    return fail


def main(a):
    ratio_from, b3, args, i = 30, None, [], 0
    while i < len(a):
        if a[i] == "--ratio-from" and i + 1 < len(a): ratio_from = int(a[i + 1]); i += 2
        elif a[i] == "--b3" and i + 1 < len(a): b3 = b3_arg(a[i + 1]); i += 2
        else: args.append(a[i]); i += 1
    if len(args) != 1: print(__doc__); return 4
    try:
        lines, nul = load(args[0])
    except OSError as e:
        print("unreadable: %s" % e); return 2
    name, why, good = validity(lines, nul)
    print("capture %s: %d NUL byte(s) removed before reading" % (args[0].rsplit("/", 1)[-1], nul))
    if name:
        print("INVALID %s: %s" % (name, why)); print("F READING: INVALID (not read; the row is repeated)"); return 3
    fail = read(good, ratio_from, b3)
    if fail:
        print("F READING: VALID, FAILS: %s" % "; ".join(fail)); return 1
    print("F READING: VALID, ratio >= 100 from t=%d and throttled 0 (the bound: see B1-B3 above)" % ratio_from); return 0


# ---------------------------------------------------------------- selftest (synthetic lines; the real-capture cases are in inject_sitting_r0588.sh)
def synth(t, frame=None, ratio=100, thr=0, lead="3000", late=0, cyc=9000000000, fl=None, cdrop=0, fdrop=0, frep=0, tail=True):
    frame = frame if frame is not None else t * 50
    return ("[R0449 KS] t=%ds frame=%d pc=$0 ratio=%d x=1 pmu: inst=1 cyc=%d brmis=1 flip: on n=5 cut=1 mode=O2 phi=-6112 m=1000 fl=%d fp=%d cdrop=%d fdrop=%d frep=%d fskip=0 fmis=0 "
            "fage=1/1 fph=1/1/1 fcl=0 fcmax=0 fskew=0/0/0/0 frt=1/1/1/1 hrt=1/1 hfail=0 fL=1 fanc=0 fsync=0 fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=1 fstkhw=1 "
            "aw: fields=250 fill_min=1 rs_step=1..2 lead_min_us=%s late=%d kbd_present=true throttled=0x%08x%s"
            % (t, frame, ratio, cyc, t * 50 if fl is None else fl, t * 50, cdrop, fdrop, frep, lead, late, thr, " temp_mC=40000" if tail else " temp_mC="))
BAN = "=== Aminds IMAGE: r0588-f [layout=default kickstart=yes smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on simd=neon disk=State of the Art (Spaceballs).adf] ==="


def selftest():
    ok = True
    def chk(n, got, want):
        nonlocal ok
        g = got == want; ok &= g; print("  [%s] %s: %s" % ("PASS" if g else "FAIL", n, got))
    full = [BAN] + [synth(t) for t in range(5, 275, 5)]
    v = lambda L: validity(L, 0)[0]
    chk("a clean full capture is valid", v(full), None)
    chk("no banner", v(full[1:]), "NO-BANNER")
    chk("another image's banner", v([BAN.replace("r0588-f", "r0586-f")] + full[1:]), "WRONG-IMAGE")
    chk("another diskette", v([BAN.replace("State of the Art (Spaceballs)", "Wb13_1")] + full[1:]), "WRONG-IMAGE")
    chk("a hash image", v([BAN.replace("flip-core=on", "board-hash=on flip-core=on")] + full[1:]), "WRONG-IMAGE")
    chk("a FATAL line", v(full + ["FATAL site=status"]), "FATAL")
    chk("a cut last status line", v(full[:-1] + [synth(270, tail=False)]), "DAMAGED")
    chk("a lost window", v([l for l in full if "t=100s" not in l]), "DAMAGED")
    chk("1.5 GHz", v([BAN] + [synth(t, cyc=7500000000) for t in range(5, 275, 5)]), "BOOST-REFUSED")
    chk("ends before the end page", v([BAN] + [synth(t) for t in range(5, 200, 5)]), "SHORT")
    chk("no window", v([BAN]), "DAMAGED")
    r = lambda L, **k: read(parse_all(L), out=lambda *_: None, **k)
    chk("ratio 99 at t=40 is named", r([synth(t, ratio=99 if t == 40 else 100) for t in range(5, 275, 5)]), ["ratio below 100 at t=40"])
    chk("ratio 99 at t=20 is not judged by default", r([synth(t, ratio=99 if t == 20 else 100) for t in range(5, 275, 5)]), [])
    chk("ratio 99 at t=20 is judged with --ratio-from 0", r([synth(t, ratio=99 if t == 20 else 100) for t in range(5, 275, 5)], ratio_from=0), ["ratio below 100 at t=20"])
    chk("throttled is named", r([synth(t, thr=8 if t == 50 else 0) for t in range(5, 275, 5)]), ["throttled at t=50"])
    print("read_f_sota_r0588 selftest: %s" % ("PASS" if ok else "FAIL")); return 0 if ok else 1


def parse_all(L): return [parse_window(l) for l in L]


if __name__ == "__main__":
    if sys.argv[1:2] == ["--selftest"]: sys.exit(selftest())
    sys.exit(main(sys.argv[1:]))
