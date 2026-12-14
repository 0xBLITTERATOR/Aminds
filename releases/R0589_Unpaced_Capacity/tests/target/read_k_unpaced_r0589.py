#!/usr/bin/env python3
"""R0589 Gate 3 - THE K READER: one capture of the UNPACED image (ADR-0095, RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; his Q1 "a: no, solo
registrato (Recommended)", Q2 "a: solo l'attesa (Recommended)", Q3 "a: tre corse, una per titolo (Recommended)"; releases/R0589_Unpaced_Capacity/specs/unpaced_capacity.md
revision 2, AU-5..AU-8). Model in force: Opus 5.5. It READS and RECORDS clause K of State of the Art: the capacity above real time of THIS binary, with the clock beside
every figure, no bar (ADR-0083 D1.8). It judges only the capture's VALIDITY (an invalid capture is repeated, never read).

  python3 -I -B read_k_unpaced_r0589.py --title {sota,capricorn,wb13} [--commit SHA] [--twin PACED.log] <capture.log>
  python3 -I -B read_k_unpaced_r0589.py --calibrate <paced no-input capture>     the idle pattern of the USB counters (F1), stated before any U capture is read
  python3 -I -B read_k_unpaced_r0589.py --selftest

WHAT A WINDOW IS: the "[R0449 KS] t=<s>s ..." status line, printed when the machine's colour clock crosses next_status, which steps by KS_STATUS_CCK = 5 * CCK_HZ_PAL
(guest.c, pinned by check_r0589_structure.py U8): 5 MACHINE seconds, whatever the wall time. `ratio` = round(100 * (d_cck / CCK_HZ_PAL) / (d_t / f)), machine seconds per
wall second x100 over the window (guest.c, pinned U9): in this image it IS the capacity (130 = 1.30 times real time). `pmu cyc` is core 0's PMCCNTR delta over the SAME
interval (the snapshot is taken at the instant of `now`). The window lasts 500/ratio wall seconds, so CLOCK = cyc * ratio / 500 per second (ADR-0095 D4), with the error
|e|/5 + 0.5/ratio, |e| <= one step (the window's own max_step_cck / CCK_HZ_PAL): printed beside it, under 0.8 %.
`lead_min_us` (aw:) is the smallest per-field lead of the window, lead = deadline - now = machine seconds since the governor's prime minus wall seconds since it
(main.c gov_deadline and the lead sample, pinned U9): POSITIVE AND GROWING while the machine outruns real time. The RUN MEAN is exact from it:
T_machine / (T_machine - lead), no integer rounding.

VALIDITY, each its own name, the first that applies wins (exit 3, "repeat the capture"):
  NO-BANNER      no "=== Aminds IMAGE:" line
  WRONG-IMAGE    the name is not EXACTLY r<4 digits>-u-<title> (so never a "-shipped" name), or the banner's configuration is not EXACTLY the shipped configuration plus " unpaced=on" in its
                 slot with the title's diskette (the FULL token set, closed world: a missing token, an extra one - board-hash, core0-probe, cores-k ... - or another diskette is refused)
  FATAL          a FATAL line; a cores stall is named "FATAL wait=<name>"; "FATAL wait=fq" is R-FQ-BOARD's trigger (the first full-queue stall at the shipped depth 256) and says so
  NO-FLIP        a status line says flip: refused or flip: torn (the flip core is not running: not the shipped pipeline; R0588's F reader's class, kept)
  DAMAGED        a status line cut or unreadable, a window missing, t falling, or the first window not t=5
  THROTTLED      ANY throttled word != 0 anywhere in the capture (bits 0-3 current, 16-19 sticky since boot, main.c's firmware word): R-FLIP-POWER's trigger, named
  BOOST-REFUSED  the median CLOCK under 1.65e9 (the midpoint of 1.5 and 1.8 GHz, R0588's F reader's 8.25e9 / 5 s, normalised by the ratio)
  INPUT          a machine-bound USB counter (INPUT_COUNTERS below) increased from the first window to the last: someone touched a device (D3's precondition, D5)
  SHORT          no window at the title's stop (State of the Art t >= 270, Capricorn One t >= 205, Workbench 1.3 t >= 200), printed "no line after t=..": the WEDGE case too
Then READ (exit 0): every window, the headline from t=30, the fixed sentences. With --twin, any t whose machine tokens differ from the paced capture's makes the exit 1.
Exit: 0 valid (recorded), 1 valid but the twin differs, 3 invalid, 2 unreadable, 4 usage.
"""
import hashlib, os, re, sys

CCK_HZ_PAL = 3546895                      # am_timing.h AM_TIMING_CCK_HZ_PAL (pinned through guest.c's KS_STATUS_CCK by check_r0589_structure.py U9)
WINDOW_S = 5                              # KS_STATUS_CCK / CCK_HZ_PAL
CLOCK_MIN_HZ = 1.65e9                     # ADR-0095 D4 / AU-5 (F9): the midpoint of 1.5 and 1.8 GHz, R0588's F reader's floor 8.25e9 / 5 s
F_READER_BOOST_MIN_CYC = 8250000000       # read_f_sota_r0588.py:45 - EMBEDDED ONLY as the contrast case of the selftest (F17); NEVER a rule here
HEADLINE_FROM = 30                        # the headline windows: t >= 30 (AU-6; the first 30 s printed, not hidden)
TITLES = {   # title -> (diskette as in the banner, the stop in machine seconds: ADR-0095 D5, ADR-0083 D1.3)
    "sota": ("State of the Art (Spaceballs).adf", 270),
    "capricorn": ("Capricorn One (Cydonia).adf", 205),
    "wb13": ("Wb13_1.adf", 200),
}
# the shipped configuration's banner at the code commit (R0588's F capture, the shipped image of 2026-12-13 built as r0588-f, read in its banner), " unpaced=on" in its slot
# after flip-cut=on (where " core0-probe=on" would be) and before " disk-menu=on" (AU-4); the reader demands EXACTLY this, closed world (F2)
SHIPPED_CFG = ("layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on "
               "usb-pad=on usb-pad2=on simd=neon ext-drives=on disk={disk}")
UNPACED_CFG = SHIPPED_CFG.replace(" flip-cut=on disk-menu=on", " flip-cut=on unpaced=on disk-menu=on")
NAME_U = re.compile(r"^r\d{4}-u-(sota|capricorn|wb13)$")
NAME_F = re.compile(r"^r\d{4}-f$")

# F1 (Gate 3): THE COUNTERS THAT DEFINE INPUT, read from the status block THIS image prints (usb_boot.c usb0_kb_field / usb0_pt_field and main.c's aw tail). Each counts an event
# that reaches the machine or a device change made by a person; on R0588's no-input F capture every one is CONSTANT from t=5 to t=275 (--calibrate prints it; the selftest
# re-reads it from the committed fixture). kb.edge = key edges, kb.rep = keyboard reports, kb.fr = keyboard frames published (usb_kbd.c); pt.rep / pt.fr = mouse reports and their
# frames; pd.chg = a pad's switch word published on change (usb_ptr.c); the mnt pairs = mounts/unmounts; px.p2on/p2off/p2sw = player-2 switching (R0578); aw kbd_host = host
# keys, dm_opens = the F12 menu opened.
INPUT_COUNTERS = ["kb.rep", "kb.edge", "kb.fr", "kb.mnt", "pt.rep", "pt.fr", "pt.mnt", "pd.chg", "pd.mnt", "px.mnt", "px.p2on", "px.p2off", "px.p2sw", "aw.kbd_host",
                  "aw.dm_opens"]
# ... and the IDLE PATTERN: the counters that GROW with WALL time with no person touching anything, each a machine no-op (ADR-0095 D3): the mouse's floor frame states the
# button word only (am_mouse_report.c: "btn 0" with the buttons up changes nothing, am_pointing_model.c), the status frame is ATTACHED (ignored by am_kbd_model.c, clears
# refused_make in am_input_port.c), a pad report whose switch word did not change publishes nothing (pd.rep grows, pd.chg does not); the wire's byte and frame counts and
# core 3's event and poll counts follow. In an unpaced run they grow per machine window more slowly (fewer wall seconds per window) and are NOT input.
IDLE_COUNTERS = ["usb.ev", "usb.polls", "usb.x", "kb.kbwr", "kb.wr", "kb.rd", "pt.floor", "pt.stat", "pd.rep", "aw.kbd_packets", "aw.wire_rd"]

BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[([^\]]*)\] ===")
HEAD = re.compile(r"^\[R0449 KS\] t=(\d+)s frame=(\d+) pc=\$([0-9A-Fa-f]+) dmacon=\$([0-9A-Fa-f]+) bplcon0=\$([0-9A-Fa-f]+) color00=\$([0-9A-Fa-f]+) ratio=(\d+) max_step_cck=(\d+) ")
DSK = re.compile(r" (dsk_overflows=\S+ dsk_underruns=\S+ dsk=\S+ chng=\S+ gen=\S+) ")
THR = re.compile(r" throttled=0x([0-9A-Fa-f]+)")
TEMP = re.compile(r" temp_mC=(\d+)\s*$")
CYC = re.compile(r" pmu: inst=\d+ cyc=(\d+) ")
AW = re.compile(r" aw: fields=(\d+) fill_min=(\S+) rs_step=\S+ lead_min_us=(\S+) late=(\d+)")
FLIP1 = re.compile(r" flip: on n=\d+ .*? fl=(\d+) fp=(\d+) cdrop=(\d+) fdrop=(\d+) frep=(\d+) fskip=(\d+) fmis=(\d+) ")
FLIP3 = re.compile(r" fancbad=(\d+) fstall=(\d+) late=(\d+) early=(\d+) mix=(\d+) ")
HFAIL = re.compile(r" hfail=(\d+) ")
FATAL_STALL = re.compile(r"FATAL cores-stall wait=(\S+)")


def _block(l, name, nxt):
    i = l.find(" " + name + ": ")
    if i < 0:
        return None
    j = l.find(" " + nxt + ":", i + 1) if nxt else -1
    return l[i + len(name) + 3:(j if j > 0 else len(l))]


def _val(v):
    try:
        return tuple(int(x) for x in v.split("/")) if "/" in v else (int(v),)
    except ValueError:
        return v


def usb_tokens(l):
    """-> dict 'kb.rep' -> value, or None when the snapshot is torn ('kb: -'); the aw tail tokens are always read"""
    d = {}
    if " kb: -" in l:
        torn = True
    else:
        torn = False
        for name, nxt in (("usb", "kb"), ("kb", "pt"), ("pt", "pd"), ("pd", "px"), ("px", "aw")):
            b = _block(l, name, nxt)
            if b is None:
                continue
            for k, v in re.findall(r"(\S+?)=(\S+)", b):
                d[name + "." + k] = v if name == "usb" and k in ("st", "x") else _val(v)
    m = re.search(r" aw: (.*)$", l)
    if m:
        for k, v in re.findall(r"(\S+?)=(\S+)", m.group(1)):
            d["aw." + k] = _val(v)
    return d, torn


def parse_window(l):
    """-> dict (cut=True when the line is not a complete status line)"""
    h = HEAD.match(l)
    if not h:
        m = re.match(r"^\[R0449 KS\] t=(\d+)s", l)
        return {"t": int(m.group(1)) if m else -1, "cut": True}
    th, a, cy, f1, f3, hf, tm, dk = THR.search(l), AW.search(l), CYC.search(l), FLIP1.search(l), FLIP3.search(l), HFAIL.search(l), TEMP.search(l), DSK.search(l)
    usb_ok = (" kb: -" in l) or all(" %s: " % b in l for b in ("usb", "kb", "pt", "pd", "px"))
    if not (th and a and cy and f1 and f3 and hf and tm and dk and usb_ok):
        return {"t": int(h.group(1)), "cut": True}
    w = {"t": int(h.group(1)), "frame": int(h.group(2)), "pc": h.group(3), "dmacon": h.group(4), "bplcon0": h.group(5), "color00": h.group(6),
         "ratio": int(h.group(7)), "max_step_cck": int(h.group(8)), "dsk": dk.group(1), "cut": False,
         "thr": int(th.group(1), 16), "temp": int(tm.group(1)), "cyc": int(cy.group(1)),
         "aw_fields": int(a.group(1)), "lead": None if a.group(3) == "none" else int(a.group(3)), "aw_late": int(a.group(4)),
         "cdrop": int(f1.group(3)), "fdrop": int(f1.group(4)), "frep": int(f1.group(5)), "fstall": int(f3.group(2))}
    w["usb"], w["usb_torn"] = usb_tokens(l)
    return w


def load(path):
    raw = open(path, "rb").read()
    return raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"), raw.count(b"\0")


def clock(w):
    """CLOCK in Hz = cyc * ratio / 500 (the window lasts 500/ratio wall seconds), and its relative error bound |e|/5 + 0.5/ratio"""
    if w["ratio"] <= 0:
        return 0.0, 1.0
    e = w["max_step_cck"] / float(CCK_HZ_PAL)
    return w["cyc"] * w["ratio"] / 500.0, e / WINDOW_S + 0.5 / w["ratio"]


def median(xs):
    s = sorted(xs)
    n = len(s)
    return s[n // 2] if n % 2 else (s[n // 2 - 1] + s[n // 2]) / 2.0


def input_check(good):
    """-> (list of 'counter first->last' that increased, note on the first window); the first and last windows whose snapshot is not torn"""
    full = [w for w in good if not w["usb_torn"]]
    if not full:
        return [], "no untorn USB snapshot in the capture: INPUT cannot be read"
    a, b = full[0]["usb"], full[-1]["usb"]
    inc = []
    for k in INPUT_COUNTERS:
        if k not in a or k not in b:
            inc.append("%s absent from the status block" % k)
            continue
        if a[k] != b[k]:
            inc.append("%s %s -> %s (t=%d -> t=%d)" % (k, "/".join(map(str, a[k])), "/".join(map(str, b[k])), full[0]["t"], full[-1]["t"]))
    first = ["%s=%s" % (k, "/".join(map(str, a[k]))) for k in ("kb.rep", "kb.edge", "pt.rep", "pd.chg", "aw.kbd_host", "aw.dm_opens") if k in a and any(x != 0 for x in a[k])]
    note = ("NOTE the first window already shows %s (the calibrated idle has 0): an event before t=%d cannot be told from a device's own mount-time report; not judged" % (", ".join(first), full[0]["t"])) if first else ""
    return inc, note


def validity(lines, title):
    """-> (name, why, windows); name None = valid"""
    disk, stop = TITLES[title]
    ban = None
    for l in lines:
        m = BANNER.search(l)
        if m:
            ban = m
            break
    if not ban:
        return "NO-BANNER", "no '=== Aminds IMAGE:' line in the capture", []
    name, cfg = ban.group(1), ban.group(2)
    want = UNPACED_CFG.format(disk=disk)
    if not NAME_U.match(name) or NAME_U.match(name).group(1) != title:
        return "WRONG-IMAGE", "banner name %s: not r<4 digits>-u-%s (the name rule of ADR-0095 D1)" % (name, title), []
    if cfg != want:
        gt, wt = cfg.split(" "), want.split(" ")
        miss = [x for x in wt if x not in gt]
        extra = [x for x in gt if x not in wt]
        return "WRONG-IMAGE", "the banner is not the shipped configuration plus unpaced=on with %s: missing %s, extra %s" % (disk, miss or "none", extra or "none"), []
    fat = [l for l in lines if "FATAL" in l]
    if fat:
        m = FATAL_STALL.search(fat[0])
        if m:
            extra = "; R-FQ-BOARD FIRES: the first full-queue stall at the shipped depth 256 (state file row R-FQ-BOARD)" if m.group(1) == "fq" else ""
            return "FATAL", "FATAL wait=%s (%s)%s" % (m.group(1), fat[0].strip()[:160], extra), []
        return "FATAL", fat[0].strip()[:160], []
    stat = [l for l in lines if l.startswith("[R0449 KS] t=")]
    if any(" flip: refused" in l or " flip: torn" in l for l in stat):
        return "NO-FLIP", "a status line says flip: refused or flip: torn (the flip core is not running)", []
    ws = [parse_window(l) for l in stat]
    cut = [w["t"] for w in ws if w["cut"]]
    good = [w for w in ws if not w["cut"]]
    if cut:
        return "DAMAGED", "status line cut or unreadable at t=%s" % ",".join(str(x) for x in cut[:5]), good
    if not good:
        return "DAMAGED", "no window at all (the capture holds no complete status line)", []
    prev = None
    for w in good:
        if prev is not None and w["t"] < prev:
            return "DAMAGED", "t falls from %d to %d (a reset in the run)" % (prev, w["t"]), good
        if prev is not None and w["t"] != prev + WINDOW_S:
            return "DAMAGED", "a window is missing between t=%d and t=%d" % (prev, w["t"]), good
        prev = w["t"]
    if good[0]["t"] != WINDOW_S:
        return "DAMAGED", "the first window is t=%d, not %d" % (good[0]["t"], WINDOW_S), good
    thr = [w for w in good if w["thr"] != 0]
    if thr:
        w = thr[0]
        kind = "current (bits 0-3)" if w["thr"] & 0xF else "sticky since boot (bits 16-19)"
        return "THROTTLED", "throttled=0x%08x at t=%d, %s, in %d window(s): R-FLIP-POWER's trigger (this image draws more SoC power than the paced one: core 1 never idles); repeat" % (
            w["thr"], w["t"], kind, len(thr)), good
    ck = median([clock(w)[0] for w in good])
    if ck < CLOCK_MIN_HZ:
        return "BOOST-REFUSED", "median CLOCK %.3f GHz < %.2f GHz (cyc * ratio / 500; the board ran without the boost, as R0587/R0588 repeat it)" % (ck / 1e9, CLOCK_MIN_HZ / 1e9), good
    inc, _ = input_check(good)
    if inc:
        return "INPUT", "a machine-bound USB counter increased: %s" % "; ".join(inc[:4]), good
    if good[-1]["t"] < stop:
        return "SHORT", "no line after t=%d (frame %d): the stop is t >= %d; a capture whose lines stop with no FATAL is this class (the WEDGE case)" % (good[-1]["t"], good[-1]["frame"], stop), good
    return None, "ok", good


def reanchors(good):
    """the windows where the lead FELL while ratio > 100 by more than the derived tolerance: a card stop of >= 19,967 us re-primed the governor (gov_prime); not damage"""
    out = []
    for p, w in zip(good, good[1:]):
        if p["lead"] is None or w["lead"] is None or w["ratio"] <= 100:
            continue
        exp_s = WINDOW_S - 500.0 / w["ratio"]
        if (w["lead"] - p["lead"]) / 1e6 < exp_s - tolerance(w) and w["lead"] < p["lead"]:
            out.append(w["t"])
    return out


def tolerance(w):
    """AU-7, derived (F10): +-0.5 point of ratio rounding -> 0.5*500/ratio^2 s; the window's jitter <= one step (max_step_cck / CCK_HZ_PAL); at most one field of misalignment
    of the aw window against the status window, 20 ms * |1 - 100/ratio|"""
    r = float(w["ratio"])
    return 0.5 * 500.0 / (r * r) + w["max_step_cck"] / float(CCK_HZ_PAL) + 0.020 * abs(1.0 - 100.0 / r)


def run_mean(good, anchors):
    """the exact mean capacity from the lead: T_machine / (T_machine - lead). The last window's lead_min is the lead at its FIRST field when its ratio >= 100 (the lead rises
    through it) and at its LAST field otherwise; T_machine is then t-5 or t, known to one field (20 ms in 265 s, 0.01 %). Since a re-anchor the mean is over the windows after it
    and T_machine is known only to the window: printed 'approximate'."""
    w = good[-1]
    if w["lead"] is None:
        return None, "no lead in the last window"
    T = float(w["t"] - WINDOW_S) if w["ratio"] >= 100 else float(w["t"])
    lead = w["lead"] / 1e6
    if anchors:
        a = anchors[-1]
        T = T - (a - WINDOW_S)
        return T / (T - lead), "since the re-anchor at t=%d: approximate (the anchor's machine time is known to its window)" % a
    return T / (T - lead), "exact from the lead (T_machine %.0f s, lead %.6f s; T_machine known to one field, 0.01 %%)" % (T, lead)


def worst_phase(hw):
    """the lowest run of consecutive headline windows: around the first minimum, extended while the ratio is within 1 point of the minimum (two printed integers
    one apart cannot be told apart, each being +-0.5)"""
    m = min(w["ratio"] for w in hw)
    i = next(k for k, w in enumerate(hw) if w["ratio"] == m)
    a = b = i
    while a > 0 and hw[a - 1]["ratio"] <= m + 1:
        a -= 1
    while b + 1 < len(hw) and hw[b + 1]["ratio"] <= m + 1:
        b += 1
    return hw[a]["t"], hw[b]["t"], b - a + 1, m


def read(good, title, commit, lines, out=print):
    disk, stop = TITLES[title]
    prev = {"cdrop": 0, "fdrop": 0, "frep": 0}
    out("    t   frame ratio            cyc  CLOCK_GHz  +-%%   d_cdrop d_fdrop d_frep  lead_min_us throttled  temp_mC")
    for w in good:
        ck, eb = clock(w)
        d = {k: w[k] - prev[k] for k in prev}
        prev = {k: w[k] for k in prev}
        w["d"] = d
        out("%5d %7d %5d %14d %10.4f %5.2f %9d %7d %6d %12s 0x%08x %8d" % (w["t"], w["frame"], w["ratio"], w["cyc"], ck / 1e9, 100 * eb, d["cdrop"], d["fdrop"], d["frep"],
            "none" if w["lead"] is None else w["lead"], w["thr"], w["temp"]))
    hw = [w for w in good if w["t"] >= HEADLINE_FROM]
    if not hw:
        hw = good
    anchors = reanchors(good)
    notes = []
    for p, w in zip(good, good[1:]):
        if p["lead"] is None or w["lead"] is None or w["t"] in anchors:
            continue
        exp_s = WINDOW_S - 500.0 / w["ratio"]
        got_s = (w["lead"] - p["lead"]) / 1e6
        if abs(got_s - exp_s) > tolerance(w):
            notes.append("t=%d: lead moved %+.4f s, 5 - 500/ratio says %+.4f s, tolerance %.4f s (AU-7: a note, not judged)" % (w["t"], got_s, exp_s, tolerance(w)))
    med = median([w["ratio"] for w in hw])
    mn = min(w["ratio"] for w in hw)
    a, b, n, m = worst_phase(hw)
    rm, rmwhy = run_mean(good, anchors)
    cks = [clock(w) for w in good]
    ckm = median([c[0] for c in cks])
    ebm = max(c[1] for c in cks)
    fields = sum(w["aw_fields"] for w in hw)
    drops = sum(w["d"]["cdrop"] + w["d"]["fdrop"] for w in hw)
    reps = sum(w["d"]["frep"] for w in hw)
    stall = sum(1 for l in lines if "WARNING flip-stall" in l)
    _, inote = input_check(good)
    out("summary: %d windows (t=%d..%d, last frame %d); the headline over t >= %d: %d windows, %d fields" % (len(good), good[0]["t"], good[-1]["t"], good[-1]["frame"], HEADLINE_FROM, len(hw), fields))
    out("CAPACITY (%s): median ratio %d (%.2f x real time), minimum %d (%.2f x), worst phase t=%d..%d (%d window(s), ratio %d..%d)" % (title, int(med) if med == int(med) else med, med / 100.0, mn, mn / 100.0, a, b, n, m, m + 1))
    out("RUN MEAN: %s x real time, %s" % ("%.4f" % rm if rm is not None else "none", rmwhy))
    out("CLOCK: median %.4f GHz (cyc * ratio / 500), error bound under %.2f %% per window (|e|/5 + 0.5/ratio from each window's max_step_cck); build commit %s" % (ckm / 1e9, 100 * ebm, commit or "NOT GIVEN (--commit)"))
    out("presentation: cdrop+fdrop %d (%.1f per 1000 fields), frep %d (%.1f per 1000), from t=%d: capacity facts at a machine faster than the display, not defects (ADR-0095 D2)" % (
        drops, 1000.0 * drops / fields if fields else 0, reps, 1000.0 * reps / fields if fields else 0, HEADLINE_FROM))
    out("thermal: max temp_mC %d, throttled 0 in every window; this image draws more SoC power than the paced one (core 1 never idles): a throttle is R-FLIP-POWER's trigger (F11)" % max(w["temp"] for w in good))
    out("WARNING flip-stall lines: %d (counted, not an invalidation: AU-6)" % stall)
    for t in anchors:
        out("re-anchored at t=%d (a card stop re-primed the governor: the lead fell while ratio > 100; not damage)" % t)
    for x in notes:
        out("note " + x)
    if inote:
        out(inote)
    out("the fixed sentences (AU-6):")
    out("  at %.2f GHz (+-0.8 %%)" % (ckm / 1e9))
    out("  capacity of this binary (%s, %s); the shipped binary's may differ by up to the layout lottery (R0460: 6.3 %% on one title), not necessarily the same on every title; "
        "differences between titles are this binary's" % (commit or "commit not given", "r0590-u-" + title))
    out("  sustained-overrun throughput of the shipped pipeline; this image cannot attribute it to core 0 or core 1")
    out("  no bar (ADR-0083 D1.8)")
    out("  ratio is an integer percent: +-0.5 point at every ratio; near 1.0 the margin above real time is coarse; the run mean is exact")
    return {"median": med, "min": mn, "worst": (a, b, n, m), "run_mean": rm, "clock": ckm, "anchors": anchors, "notes": notes, "stall": stall, "drops": drops, "fields": fields}


def load_twin(path, title):
    """the paced F capture of the same commit and title: its banner is the shipped configuration (no unpaced=on), name r<4 digits>-f"""
    lines, _ = load(path)
    m = next((BANNER.search(l) for l in lines if BANNER.search(l)), None)
    disk = TITLES[title][0]
    if not m or not NAME_F.match(m.group(1)) or m.group(2) != SHIPPED_CFG.format(disk=disk):
        return None, "the twin is not a paced F capture of %s (banner %s)" % (disk, m.group(0) if m else "absent")
    ws = [parse_window(l) for l in lines if l.startswith("[R0449 KS] t=")]
    return {w["t"]: w for w in ws if not w["cut"]}, "ok"


TWIN_KEYS = ("frame", "pc", "dmacon", "bplcon0", "color00", "max_step_cck", "dsk")


def twin(good, tw, out=print):
    """AU-8: at every t in both captures the machine tokens must be equal"""
    diff, n = [], 0
    for w in good:
        p = tw.get(w["t"])
        if p is None:
            continue
        n += 1
        bad = [k for k in TWIN_KEYS if w[k] != p[k]]
        if bad:
            diff.append("t=%d: %s" % (w["t"], ", ".join("%s %s / paced %s" % (k, w[k], p[k]) for k in bad)))
    out("TWIN (AU-8): %d common windows compared on %s; %s" % (n, ", ".join(TWIN_KEYS), ("%d DIFFER: " % len(diff) + "; ".join(diff[:5])) if diff else "all equal"))
    return diff, n


def calibrate(path, out=print):
    """F1: the idle pattern on a paced no-input capture: every USB counter classified CONSTANT or GROWS; returns the list of INPUT_COUNTERS that are not constant (must be empty)"""
    lines, _ = load(path)
    ws = [parse_window(l) for l in lines if l.startswith("[R0449 KS] t=")]
    ws = [w for w in ws if not w["cut"] and not w["usb_torn"]]
    if not ws:
        out("calibrate: no untorn status line")
        return ["no window"]
    keys = [k for k in ws[0]["usb"] if k.split(".")[0] in ("usb", "kb", "pt", "pd", "px") or k in ("aw.kbd_host", "aw.dm_opens", "aw.kbd_packets", "aw.wire_rd")]
    bad = []
    for k in keys:
        vals = [w["usb"].get(k) for w in ws]
        const = len(set(map(str, vals))) == 1
        role = "INPUT" if k in INPUT_COUNTERS else ("idle" if k in IDLE_COUNTERS else "-")
        out("  %-16s %-6s %-9s first=%s last=%s" % (k, role, "CONSTANT" if const else "GROWS", vals[0], vals[-1]))
        if role == "INPUT" and not const:
            bad.append(k)
    missing = [k for k in INPUT_COUNTERS + IDLE_COUNTERS if k not in keys]
    out("calibrate: %d windows t=%d..%d; INPUT counters constant: %s; idle counters growing: %s; absent: %s" % (
        len(ws), ws[0]["t"], ws[-1]["t"], "ALL" if not bad else "NOT %s" % bad,
        ", ".join(k for k in IDLE_COUNTERS if k in keys and len(set(str(w["usb"].get(k)) for w in ws)) > 1), missing or "none"))
    return bad + missing


def main(a):
    title, commit, twinp, args, i = None, None, None, [], 0
    while i < len(a):
        if a[i] == "--title" and i + 1 < len(a): title = a[i + 1]; i += 2
        elif a[i] == "--commit" and i + 1 < len(a): commit = a[i + 1]; i += 2
        elif a[i] == "--twin" and i + 1 < len(a): twinp = a[i + 1]; i += 2
        else: args.append(a[i]); i += 1
    if len(args) != 1 or title not in TITLES:
        print(__doc__)
        return 4
    try:
        lines, nul = load(args[0])
    except OSError as e:
        print("unreadable: %s" % e)
        return 2
    print("capture %s: %d NUL byte(s) removed before reading (the file itself is not modified)" % (args[0].rsplit("/", 1)[-1], nul))
    name, why, good = validity(lines, title)
    if name:
        print("INVALID %s: %s" % (name, why))
        print("K READING: INVALID (not read; the capture is repeated)")
        return 3
    read(good, title, commit, lines)
    rc = 0
    if twinp:
        tw, twhy = load_twin(twinp, title)
        if tw is None:
            print("TWIN: not read: %s" % twhy)
            rc = 1
        else:
            diff, n = twin(good, tw)
            rc = 1 if (diff or n == 0) else 0
    print("K READING: VALID, RECORDED (no bar)%s" % ("" if rc == 0 else "; THE TWIN DIFFERS OR WAS NOT READ"))
    return rc


# ---------------------------------------------------------------- selftest (synthetic lines; the real-capture cases are in inject_k_r0589.py)
def synth(t, ratio=130, cyc=None, lead=None, thr=0, ms=32188, kb="rep=0 short=0 edge=0 fr=1 drop=0 hold=0 idle=1/0/0 prot=1/0/0 led=1/1/0/0/0 mnt=1/0 skip=0 kbwr=1 wr=1 rd=1",
          pt="rep=0 short=0 lost=0 fr=0 floor=1 stat=1 defer=0 drop=0 hold=0 prot=1/0/0 mnt=1/0 skip=0 park=0/0/0", pd="rep=1 chg=0 lost=0 drop=0 hold=0 mnt=1/0 unsup=0 named=1 other=2 map=1",
          px="walk=2 drv=0 notjoy=2 struct=0 other=0 full=0 mnt=1/0 rid=0 or=0 defer=0 flush=0 coll=0 dtmax=381 prj=0 mfull=0 p2on=0 p2off=0 p2sw=0", tail=True, cdrop=0, dm=0):
    cyc = cyc if cyc is not None else int(round(1.8e9 * 500 / ratio))
    lead = lead if lead is not None else int(round((t - 5) * (1 - 100.0 / ratio) * 1e6))
    return ("[R0449 KS] t=%ds frame=%d pc=$0003F624 dmacon=$07F0 bplcon0=$2200 color00=$0102 ratio=%d max_step_cck=%d dsk_overflows=0 dsk_underruns=0 dsk=m1c1s0d0a1l$9F40 chng=0 gen=0 "
            "xd: twosel=0 pbon_sel3=0 pmu: inst=1 cyc=%d brmis=1 flip: on n=5 cut=1 mode=O2 phi=-6112 m=1000 fl=0 fp=1 cdrop=%d fdrop=0 frep=0 fskip=0 fmis=0 fage=0/0 fph=0/0/0 "
            "fcl=0 fcmax=0 fskew=0/0/0/0 frt=0/0/0/0 hrt=0/0 hfail=0 fL=1 fanc=0 fsync=0 fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=1 fstkhw=1 usb: st=run dev=3 hub=1 ev=1 cmd=14 "
            "err=0 lost=0 late=0 polls=1 ttq=0 stk=832 x=0:4,1:0,2:1,3:0 kb: %s pt: %s pd: %s px: %s aw: fields=250 fill_min=1 rs_step=1..2 lead_min_us=%d late=0 kbd_present=true "
            "kbd_bad_sync=0 kbd_bad_frame=0 kbd_seq_gaps=0 kbd_host=0 kbd_host_reserved=0 dm_opens=%d dm_withheld=0 throttled=0x%08x%s"
            % (t, t * 50, ratio, ms, cyc, cdrop, kb, pt, pd, px, lead, dm, thr, " temp_mC=40000" if tail else " temp_mC="))


BAN = "=== Aminds IMAGE: r0590-u-sota [%s] ===" % UNPACED_CFG.format(disk="State of the Art (Spaceballs).adf")


def selftest():
    ok = True

    def chk(n, got, want):
        nonlocal ok
        g = got == want
        ok &= g
        print("  [%s] %s: %s" % ("PASS" if g else "FAIL", n, got))
    full = [BAN] + [synth(t) for t in range(5, 280, 5)]
    v = lambda L, title="sota": validity(L, title)[0]
    chk("a clean unpaced capture at ratio 130 is valid", v(full), None)
    chk("no banner", v(full[1:]), "NO-BANNER")
    chk("the paced F banner (no unpaced=on)", v([BAN.replace(" unpaced=on", "").replace("r0590-u-sota", "r0590-f")] + full[1:]), "WRONG-IMAGE")
    chk("unpaced=on but an F name", v([BAN.replace("r0590-u-sota", "r0590-f")] + full[1:]), "WRONG-IMAGE")
    chk("a shipped-looking name", v([BAN.replace("r0590-u-sota", "r0590-u-sota-shipped")] + full[1:]), "WRONG-IMAGE")
    chk("one shipped token missing (usb-pad2=on)", v([BAN.replace(" usb-pad2=on", "")] + full[1:]), "WRONG-IMAGE")
    chk("an extra instrument token (core0-probe=on)", v([BAN.replace(" unpaced=on", " core0-probe=on unpaced=on")] + full[1:]), "WRONG-IMAGE")
    chk("another title's diskette", v([BAN.replace("State of the Art (Spaceballs)", "Wb13_1")] + full[1:]), "WRONG-IMAGE")
    chk("the wrong --title", v(full, "wb13"), "WRONG-IMAGE")
    chk("a FATAL line", v(full + ["FATAL cores-stall wait=merge awaited=1 replayed=0 pub=1 bus=1 paula=1 pending=1 elapsed=5400001 site=step"]), "FATAL")
    chk("FATAL wait=fq names R-FQ-BOARD", "R-FQ-BOARD FIRES" in validity(full + ["FATAL cores-stall wait=fq awaited=1"], "sota")[1], True)
    chk("a cut status line", v(full[:-1] + [synth(275, tail=False)]), "DAMAGED")
    chk("a lost window", v([l for l in full if "t=100s" not in l]), "DAMAGED")
    chk("current throttle at one window", v([BAN] + [synth(t, thr=4 if t == 100 else 0) for t in range(5, 280, 5)]), "THROTTLED")
    chk("sticky throttle from t=150", v([BAN] + [synth(t, thr=0x40000 if t >= 150 else 0) for t in range(5, 280, 5)]), "THROTTLED")
    chk("1.5 GHz at ratio 130 (cyc 5.77e9)", v([BAN] + [synth(t, cyc=int(1.5e9 * 500 / 130)) for t in range(5, 280, 5)]), "BOOST-REFUSED")
    chk("a key edge at t=100", v([BAN] + [synth(t, kb=("rep=1 short=0 edge=%d fr=1 drop=0 hold=0 idle=1/0/0 prot=1/0/0 led=1/1/0/0/0 mnt=1/0 skip=0 kbwr=1 wr=1 rd=1" % (2 if t >= 100 else 0))) for t in range(5, 280, 5)]), "INPUT")
    chk("the menu opened", v([BAN] + [synth(t, dm=1 if t >= 200 else 0) for t in range(5, 280, 5)]), "INPUT")
    chk("ends before the stop (the WEDGE case)", v([BAN] + [synth(t) for t in range(5, 150, 5)]), "SHORT")
    chk("capricorn stops at 205", v([BAN.replace("r0590-u-sota", "r0590-u-capricorn").replace("State of the Art (Spaceballs)", "Capricorn One (Cydonia)")] + [synth(t) for t in range(5, 210, 5)], "capricorn"), None)
    # the clock rules: the right one and the three wrong ones of ADR-0095 D4 / review section 5 (F9, F17), each on a case it gets wrong
    good = [synth(t) for t in range(5, 280, 5)]
    w = parse_window(good[20])
    chk("CLOCK of ratio 130, cyc 6.92e9 is 1.80 GHz", round(clock(w)[0] / 1e9, 2), 1.8)
    chk("the paced rule cyc/5 would read 1.38 GHz (a false BOOST-REFUSED)", round(w["cyc"] / 5 / 1e9, 2), 1.38)
    chk("R0588's absolute rule (cyc >= 8.25e9, EMBEDDED as the contrast) would refuse it", w["cyc"] >= F_READER_BOOST_MIN_CYC, False)
    w15 = parse_window(synth(100, cyc=int(1.5e9 * 500 / 130)))
    chk("the inverse rule cyc*500/ratio would pass a 1.5 GHz board (22.19 GHz)", round(w15["cyc"] * 500 / w15["ratio"] / 1e9, 2), 22.19)
    chk("the right rule reads that board 1.50 GHz", round(clock(w15)[0] / 1e9, 2), 1.5)
    chk("the clock's error bound under 0.8 % at ratio 130", clock(w)[1] < 0.008, True)
    r = read([parse_window(l) for l in good], "sota", "c0ffee", full, out=lambda *_: None)
    chk("the run mean at a constant 130 is 1.3000", round(r["run_mean"], 4), 1.3)
    chk("median and minimum 130", (r["median"], r["min"]), (130, 130))
    ra = [synth(t, lead=(int(round((t - 5) * (1 - 100 / 130.0) * 1e6)) if t < 150 else int(round((t - 150) * (1 - 100 / 130.0) * 1e6)))) for t in range(5, 280, 5)]
    r2 = read([parse_window(l) for l in ra], "sota", None, [BAN] + ra, out=lambda *_: None)
    chk("a lead reset at t=150 reads 're-anchored at t=150'", r2["anchors"], [150])
    # F1: the idle pattern re-read from the committed paced no-input capture (fixtures/r0588_f_sota_capture.txt, sha256 pinned)
    fx = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "r0588_f_sota_capture.txt")
    chk("the F1 fixture's sha256", hashlib.sha256(open(fx, "rb").read()).hexdigest() if os.path.exists(fx) else None, "e88b7bfc68f90020b402ce046033f78f3391305a0eb8453f4277877333dd057a")
    cal = []
    chk("F1 on the fixture: every INPUT counter constant, every idle counter present (calibrate returns nothing)", calibrate(fx, out=cal.append) if os.path.exists(fx) else None, [])
    chk("F1 on the fixture: all eleven idle counters grow", ("idle counters growing: " + ", ".join(IDLE_COUNTERS) + ";") in (cal[-1] if cal else ""), True)
    chk("F1 on the fixture: it is not itself a valid U capture (WRONG-IMAGE: an F banner)", validity(load(fx)[0], "sota")[0] if os.path.exists(fx) else None, "WRONG-IMAGE")
    print("read_k_unpaced_r0589 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    if sys.argv[1:2] == ["--selftest"]:
        sys.exit(selftest())
    if sys.argv[1:2] == ["--calibrate"] and len(sys.argv) == 3:
        sys.exit(1 if calibrate(sys.argv[2]) else 0)
    sys.exit(main(sys.argv[1:]))
