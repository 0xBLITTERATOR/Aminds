#!/usr/bin/env python3
"""read_s1_r0583.py - R0583's FIRST reader of the sitting S1 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; his Q5 "a: un avvio,
guadagno non misurato (Recommended)"; specs/neon_paths.md revision 4, NP-14; docs/gate1/sitting_plan.txt revision 3, DECLARED BEFORE ANY CAPTURE). Model in force:
Opus 5.5. Written at Gate 3, before any capture of an R0583 image exists. read_s1_r0582.py's shape; R0581's first reader's helpers are IMPORTED BY INCLUSION,
unedited (the status fields, the boot-line parse, the ring, the statement's parse), and R0582's first reader for the [R0582] line's grammar and its geometry. The
second reader, read_s1b_r0583.py, is written separately on R0581's SECOND reader's helpers and shares no function with this one; the two must agree to the digit
on every injected case (inject_s1_r0583.py).

ONE CAPTURE: kernel8-r0583-f (R0582's shipped configuration plus the two NEON kernels): Spooky Town from the boot, menu closed, to t >= 390 s; then two minutes
untouched (the drain); his six keys (statement.txt): sprites_wrong, sound_wrong, picture_sound_usual, stutter_or_flashing_seen, streaks_or_tearing_seen,
firmware_same. THIS SITTING DOES NOT READ THE GAIN (NP-9.0; his Q5 a): rule L is a NO-REGRESSION check.

HOW IT READS: EVERY ROW is evaluated on every capture and printed ("ROW <rank> <name>: applies|no - <evidence>"). The VERDICT is the highest-ranked row that
applies; every OTHER row that applies is printed under it ("ALSO APPLIES: rank <r> <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>": the row's digits too, so
a STOP under an INVALID still names its core or its ec - Gate 3 TA-6), so no row masks another. REPORTED rows never
decide. The ladder (the sitting plan's (1)-(6), with R0582's own health rows kept where they were):
  rank 1   the capture: one identity line (two: TWO-ID); not cut inside a status line (TRUNCATED); Spooky Town loaded (NOT-SPOOKY); a status line at t >= 390
           (SHORT-CAPTURE); drained (LOG-NOT-DRAINED) ... INVALID (with --second: STOP SECOND-INVALID <cause>). A capture the board ENDED BY HALTING (a FATAL
           line: g2 on core 0, g7, the cores-stall) is short like any other: INVALID SHORT-CAPTURE at the head, the halt's STOP and its cause (NEON-NOT-EXECUTED
           core=N, FATAL ec=..., CORES-STALL) printed under ALSO APPLIES - R0582's ranking, kept by his "a: lascia cosi'" on R0582's F-7 (risposte_freeze.md).
           [Gate 3 TA-6: the first text excused a halted capture from SHORT-CAPTURE and LOG-NOT-DRAINED ("D-R1"), which reversed that ruling; withdrawn.]
  rank 2   the image: banner tag r0583-f (else WRONG-IMAGE tag=...); the banner's token " simd=neon" EXACTLY ONCE (else WRONG-IMAGE simd=absent|twice: an image
           without the kernels, or R0582's r0582-f, is not this sitting's); R0582's boot lines as R0582's reader reads them ([R0581] presented area once, its
           grammar; [R0582] picture clean once after "[R0546] flip core: started", rule L1, len the geometry's); fcl= / fcmax= on every flip status line
           (KEYS-ABSENT) ............................................................................. INVALID (with --second: STOP SECOND-INVALID <cause>)
  rank 3   STOP, the hard faults, in this order of cause: NEON-NOT-EXECUTED (the core 0 line "[SMP] FATAL core 0 ... ec=fp-simd-trap", or a latched
           "WARNING smp: core N fault esr=0xHHHHHHHH" whose EC, esr bits 31..26, is 0x07; digits core=N); CORES-STALL ("FATAL cores-stall wait=...": a core-1 trap halts
           core 0 here BEFORE any status line can print core 1's latched fault - the board prints no ec for core 1 on this path, F-1 of the Gate 3 notes); FATAL
           (any other FATAL; digits ec=<name> when the line carries one: a data abort is never read as NEON); SPAN; WARNING (any other); INIT-FAILED /
           STAGE-STOPPED / DENISE-RING; THROTTLED from t = 35; FLIP-REFUSED / -TORN / -OFF; FSTALL / ECHO / MIX on the last status line; RATIO < 100 after
           t = 30 (a card load excused) ......................................................................................... STOP
  rank 3g  THE GRANT (R0582's rank 4): the TALL form with n != 5 ....................................................... STOP TALL-BUT-N4
  rank 3n  THE CLEAN NEVER RAN (R0582's rank 6b): fl grew by 2 or more between two flip lines and the later fcmax is 0 ........ STOP-NOCLEAN
  rank 4   HIS WORDS, before rule L (the plan's (4)): sprites_wrong yes (SPRITES), sound_wrong yes (SOUND), streaks_or_tearing_seen yes (STREAKS-TEAR),
           picture_sound_usual no (NOT-USUAL) .................................................................................. STOP-STATEMENT
  rank 5   RULE L (the leg from the boot to the first menu opening with t <= 365): every window lead_min_us >= -5,000, ratio 100, throttled 0 from t = 35; the
           FIRST violated window: FAIL RULE-L, with the WORST window of the leg in the digits, beside R0582's S1 at the same window (its committed capture,
           r0582_s1_f2.log, sha256 pinned) and check_cck_structure.sh's verdict (--cck); no violation and the leg short: INVALID RULE-L-SHORT; R0582's capture
           absent or altered: BASE-ABSENT (never a PASS)
  rank 6   the statement absent, a key missing or outside its words: NO-STATEMENT; prose in place of a key: NEEDS-KEY
  else     PASS
  REPORTED (never judged): R1 TALL-PADDED / NOT TALLER (R0582's R1); R2 THE CONTEXT AGAINST R0582 (the plan's thing 5: the negative windows, the worst, the
           median, and window by window the change of lead_min_us against R0582's S1 - the largest fall and the largest rise; a rise is NOT a gain of the kernel);
           R3 STUTTER (stutter_or_flashing_seen yes); R4 FW-CHANGED (firmware_same no); R5 the clean's numbers (fcmax_max, fcl, fl).
Output: the ROW table, then exactly one "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>", the ALSO APPLIES lines and the REPORTED lines.
Usage: python3 -I -B read_s1_r0583.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1_r0583.py --selftest
"""
import hashlib
import importlib.util
import os
import re
import statistics
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R0581_A = os.path.join(HERE, "..", "..", "..", "R0581_Full_Height", "tests", "target", "read_s1_r0581.py")
R0582_A = os.path.join(HERE, "..", "..", "..", "R0582_Clean_Core2", "tests", "target", "read_s1_r0582.py")


def _load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


A = _load(R0581_A, "read_s1_r0581_for_r0583")
C = _load(R0582_A, "read_s1_r0582_for_r0583")

TAG = "r0583-f"
TOKEN = " simd=neon"
RULE = "L1"
CAPTURE_END = 390
LEG_END = 365
LEG_NEED = (10, 120, 350)
LEAD_MIN = -5000
THR_FROM = 35
RATIO_FROM = 30
N_BUF = 5
TALL_H = 572
NOCLEAN_FL = 2
EC_FPSIMD = 0x07
BASE_LOG = os.path.join(HERE, "r0582_s1_f2.log")   # a byte-identical copy of logs/r0582_s1_f2.log (R0582's S1, the ONE repeat, read PASS 2026-12-07)
BASE_SHA = "44162d1d64c98a52064fc016aa6442004fde90c2f7ebf33fb3b7f4e5dc4a4c5f"
KEYS = ("sprites_wrong", "sound_wrong", "picture_sound_usual", "stutter_or_flashing_seen", "streaks_or_tearing_seen", "firmware_same")
STARTED_PREFIX = "[R0546] flip core: started"
ORDER = ("1", "2", "3", "3g", "3n", "4", "5", "6")
# smp_rpi4.c's smp_put_hex prints "0x" and upper-case digits (H8 for esr); smp_core0_fatal and the W1 latched warning (Gate 3 test-authoring bug TA-1: the
# first draft of both readers read esr= WITHOUT the 0x, which the board never prints; found reading smp_rpi4.c before the injector was written)
FATAL_C0 = re.compile(r"^\[SMP\] FATAL core 0 el=\d+ vec=\d+ esr=0x([0-9A-F]{8}) .* ec=(\S+) halted$")
WARN_SMP = re.compile(r" WARNING smp: core (\d) fault esr=0x([0-9A-F]{8}) ")


def load_r0582(path):
    """-> ({t: (lead, late)} of R0582's capture's first leg, None) or (None, why)"""
    try:
        raw = open(path, "rb").read()
    except OSError:
        return None, "absent"
    if hashlib.sha256(raw).hexdigest() != BASE_SHA:
        return None, "sha256 differs"
    win = {}
    for l in raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"):
        if l.startswith(A.MENU_OPEN):
            break
        m = A.STATUS.match(l)
        if m:
            win[int(m.group(1))] = A.aw_lead_late(l)
    return win, None


def context(leg, tof, bwin):
    """R2: the negative windows, the worst, the median of the leg's lead_min_us, and the change against R0582 window by window"""
    vals = [(tof(l), A.aw_lead_late(l)[0]) for _, l in leg]
    vals = [(t, v) for t, v in vals if isinstance(v, int)]
    if not vals:
        return "REPORTED: R2 VS-R0582 no window with a lead_min_us"
    neg = sum(1 for _, v in vals if v < 0)
    wt, wv = min(vals, key=lambda x: (x[1], x[0]))
    med = statistics.median([v for _, v in vals])
    s = "REPORTED: R2 VS-R0582 windows=%d negative=%d worst=%d@t=%d median=%s" % (len(vals), neg, wv, wt, ("%d" % med) if med == int(med) else ("%.1f" % med))
    if bwin is None:
        return s + " (R0582's capture absent or altered: no comparison)"
    bvals = [(t, v[0]) for t, v in sorted(bwin.items()) if t <= LEG_END and isinstance(v[0], int)]
    bneg = sum(1 for _, v in bvals if v < 0)
    bwt, bwv = min(bvals, key=lambda x: (x[1], x[0]))
    bmed = statistics.median([v for _, v in bvals])
    d = [(t, v - bwin[t][0]) for t, v in vals if t in bwin and isinstance(bwin[t][0], int)]
    s += " | R0582 windows=%d negative=%d worst=%d@t=%d median=%s" % (len(bvals), bneg, bwv, bwt, ("%d" % bmed) if bmed == int(bmed) else ("%.1f" % bmed))
    if d:
        fall = min(d, key=lambda x: (x[1], x[0]))
        rise = max(d, key=lambda x: (x[1], -x[0]))
        s += " | change: largest fall %d@t=%d, largest rise %+d@t=%d, %d windows compared (a rise is not a gain of the kernel)" % (fall[1], fall[0], rise[1], rise[0], len(d))
    return s


def evaluate(capture, statement=None, second=False, cck="NOT-GIVEN", base=BASE_LOG):
    """-> (table lines, {rank: (verdict, cause, digits)}, reported lines)"""
    tab, hit, rep = [], {}, []

    def row(rank, name, applies, evidence, verdict=None, cause=None, **digits):
        tab.append("ROW %s %s: %s - %s" % (rank, name, "applies" if applies else "no", evidence))
        if applies and rank not in hit:
            hit[rank] = (verdict, cause, digits)

    try:
        raw = open(capture, "rb").read()
    except OSError as e:
        row("1", "capture", True, "unreadable", "INVALID", "CAPTURE-UNREADABLE", why=str(e).replace(" ", "_"))
        return tab, hit, rep
    text = raw.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    L = text.split("\n")
    cut = None if text.endswith("\n") else L[-1]
    L = L[:-1]
    S = [(i, l) for i, l in enumerate(L) if A.STATUS.match(l)]
    tof = lambda l: int(A.STATUS.match(l).group(1))   # noqa: E731
    inv = ("STOP", "SECOND-INVALID ") if second else ("INVALID", "")

    # rank 1: the capture
    ids = [l for l in L if l.startswith("=== Aminds IMAGE: ")]
    c1 = []
    if len(ids) != 1:
        c1.append(("NO-ID", {}) if not ids else ("TWO-ID", {"count": len(ids)}))
    if cut is not None and cut.startswith("[R0449 KS] t="):
        c1.append(("TRUNCATED", {}))
    ld = next((l for l in L if l.startswith("[R0463] storage: loaded ")), None)
    if ld is None or ("sha256=" + A.SPOOKY_SHA) not in ld:
        c1.append(("NOT-SPOOKY", {}))
    last_t = max((tof(l) for _, l in S), default=0)
    if last_t < CAPTURE_END:
        c1.append(("SHORT-CAPTURE", {"last_t": last_t}))
    recs = [i for i, l in enumerate(L) if A.RING.match(l) and not l.startswith("[USBH] epst ")]
    cut_rec = cut is not None and (cut.startswith("[USBH] ") or ("[USBH] ".startswith(cut) and len(cut) >= 2))
    lr = recs[-1] if recs else -1
    sts = [i for i, l in S if i > lr]
    idle = any(not any(A.RING.match(x) for x in L[a + 1:b]) for a, b in zip(sts, sts[1:]))
    if cut_rec or not idle:
        c1.append(("LOG-NOT-DRAINED", {"status_after_last_record": len(sts)}))
    row("1", "capture", bool(c1), ", ".join(c for c, _ in c1) or "complete, one identity line, Spooky Town, to t=%d, drained" % last_t,
        inv[0], inv[1] + c1[0][0] if c1 else None, **(c1[0][1] if c1 else {}))

    # rank 2: the image - the tag, the SIMD token, R0582's boot lines, the keys
    c2 = []
    tag = None
    if len(ids) == 1:
        m = A.BANNER.match(ids[0])
        tag = m.group(1) if m else "?"
        if tag != TAG:
            c2.append(("WRONG-IMAGE", {"tag": tag}))
        mb = re.search(r" \[([^\]]*)\]", ids[0])
        ntok = (mb.group(1).split() if mb else []).count(TOKEN.strip())
        if ntok != 1:
            c2.append(("WRONG-IMAGE", {"simd": "absent" if ntok == 0 else "twice"}))
    for l in L:
        mo = re.match(r"^\[(R\d{4})\] presented area:", l)
        if mo and mo.group(1) != "R0581":
            c2.append(("WRONG-IMAGE", {"tag": mo.group(1) + "-line"}))
            break
    boots = [l for l in L if l.startswith(A.PREFIX)]
    pb = A.parse_boot(boots[0]) if len(boots) == 1 else None
    if not boots:
        c2.append(("BOOT-LINE-MISSING", {}))
    elif len(boots) > 1:
        c2.append(("BOOT-LINE-TWICE", {"count": len(boots)}))
    elif pb is None:
        c2.append(("BOOT-LINE-GRAMMAR", {}))
    elif pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None and (pb["width"] < 784 or pb["height"] < TALL_H):
        c2.append(("BOOT-LINE-GRAMMAR", {"width": pb["width"], "height": pb["height"]})); pb = None
    elif pb["nbuf"] != 0 and pb["nbuf"] != min(N_BUF, pb["virt_h"] // max(pb["height"], 1)):
        c2.append(("MALFORMED", {"nbuf": pb["nbuf"], "virt_h": pb["virt_h"], "height": pb["height"]}))
    cls = [l for l in L if l.startswith(C.CLEAN_PREFIX)]
    cm = C.CLEAN_RX.match(cls[0]) if len(cls) == 1 else None
    started = any(l.startswith(STARTED_PREFIX) for l in L)
    if not cls:
        if started:
            c2.append(("CLEAN-LINE-MISSING", {}))
    elif not started:
        c2.append(("CLEAN-LINE-WITHOUT-START", {}))
    elif len(cls) > 1:
        c2.append(("CLEAN-LINE-TWICE", {"count": len(cls)}))
    elif cm is None:
        c2.append(("CLEAN-LINE-GRAMMAR", {}))
    else:
        if cm.group(1) != RULE:
            c2.append(("CLEAN-RULE", {"rule": cm.group(1)}))
        if pb is not None and int(cm.group(3)) != C.want_len(pb["height"], pb["pitch"]):
            c2.append(("CLEAN-LEN", {"len": int(cm.group(3)), "want": C.want_len(pb["height"], pb["pitch"])}))
    FL = [(i, l) for i, l in S if " flip: on " in l]
    bad5 = [(i, l) for i, l in FL if A.field(l, "fcl") is None or A.field(l, "fcmax") is None]
    if bad5:
        c2.append(("KEYS-ABSENT", {"line": bad5[0][0] + 1}))
    row("2", "image", bool(c2), ", ".join(c for c, _ in c2) or "tag %s; ' simd=neon' once in the banner; the [R0581] line once, %d x %d, %d buffers; the [R0582] line once, rule %s; fcl=/fcmax= on %d flip lines"
        % (tag, pb and pb["width"] or 0, pb and pb["height"] or 0, pb and pb["nbuf"] or 0, cm and cm.group(1), len(FL)),
        inv[0], inv[1] + c2[0][0] if c2 else None, **(c2[0][1] if c2 else {}))

    # rank 3: STOP, the hard faults
    c3 = []
    neon = None
    for i, l in enumerate(L):
        mf = FATAL_C0.match(l)
        if mf and mf.group(2) == "fp-simd-trap":
            neon = (0, i); break
        mw = next((w for w in WARN_SMP.finditer(l) if (int(w.group(2), 16) >> 26) & 0x3F == EC_FPSIMD), None)   # every latched core on the line, not the first only
        if mw:
            neon = (int(mw.group(1)), i); break
    if neon is not None:
        c3.append(("NEON-NOT-EXECUTED", {"core": neon[0], "line": neon[1] + 1}))
    for i, l in enumerate(L):
        if l.startswith("FATAL cores-stall "):
            c3.append(("CORES-STALL", {"line": i + 1})); break
    for i, l in enumerate(L):
        if "FATAL" in l and not l.startswith("FATAL cores-stall ") and not (neon is not None and neon[0] == 0 and i == neon[1]):
            mf = FATAL_C0.match(l)
            c3.append(("FATAL", {"line": i + 1, "ec": mf.group(2) if mf else "none"})); break
    for i, l in enumerate(L):
        if l.startswith("WARNING flip-span"):
            c3.append(("SPAN", {"line": i + 1})); break
    for i, l in enumerate(L):
        if "WARNING" in l and not l.startswith("WARNING flip-span") and not (neon is not None and neon[0] != 0 and i == neon[1]):
            c3.append(("WARNING", {"line": i + 1})); break
    for l in L:
        if l.startswith("[R0449] fb/audio init failed"):
            c3.append(("INIT-FAILED", {})); break
        ms = re.match(r"^\*\*\* R0449: the Kickstart stage STOPPED \(code (\d+)\)", l)
        if ms:
            c3.append(("DENISE-RING" if int(ms.group(1)) == A.CAPACITY_CODE else "STAGE-STOPPED", {"code": ms.group(1)})); break
    for l in L:
        rd = A.field(l, "rows_dropped")
        if rd is not None and rd != 0:
            c3.append(("DENISE-RING", {"rows_dropped": rd})); break
    for i, l in S:
        thr = A.field(l, "throttled")
        if tof(l) >= THR_FROM and thr is not None and thr != 0:
            c3.append(("THROTTLED", {"line": i + 1})); break
    for word, cause in ((" flip: refused", "FLIP-REFUSED"), (" flip: torn", "FLIP-TORN"), (" flip: off", "FLIP-OFF")):
        k = next((i for i, l in S if word in l), None)
        if k is not None:
            c3.append((cause, {"line": k + 1}))
    if pb is not None and pb["nbuf"] == 0:
        c3.append(("FLIP-OFF", {"nbuf": 0}))
    if S:
        i, l = S[-1]
        for nm, cause in (("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX")):
            v = A.field(l, nm)
            if v is None or v != 0:
                c3.append((cause, {"line": i + 1, nm: v if v is not None else "absent"}))
    prev, excused = -1, []
    for i, l in S:
        t = tof(l)
        r = A.field(l, "ratio")
        swap = any(L[j].startswith("[R0479] disk change requested: ") or L[j].startswith("[R0463] storage: loaded ") for j in range(prev + 1, i))
        prev = i
        if swap and r is not None and r < 100:
            excused.append(t); continue
        if t > RATIO_FROM and (r is None or r < 100):
            c3.append(("RATIO", {"line": i + 1, "t": t})); break
    row("3", "stop", bool(c3), ", ".join(c for c, _ in c3) or "no FATAL, no WARNING, throttled 0, the flip core on, fstall fmis mix 0, ratio 100%s"
        % ("" if not excused else " (a card load excused at t=%s)" % ",".join(map(str, excused))), "STOP", c3[0][0] if c3 else None, **(c3[0][1] if c3 else {}))

    # rank 3g: the grant; R1
    n_vals = [int(mm.group(1)) for _, l in S for mm in [re.search(r" flip: on n=(\d+)", l)] if mm]
    if pb is None:
        row("3g", "grant", False, "not read (no parsed [R0581] line: rank 2)")
    elif not n_vals:
        # [Gate 3 test-authoring bug TA-4, found by the RED run's I-G2-C0-BOOT: a capture that halts before its first status line has no n;
        #  R0581's and R0582's text read that as n=0 and fired TALL-BUT-N4 beside the halt. Not read: the short capture is rank 1's, the halt rank 3's.]
        row("3g", "grant", False, "not read (no status line carries the flip's n)")
    else:
        nb = next((x for x in n_vals if x != N_BUF), N_BUF)
        tall_form = pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None
        if tall_form and nb != N_BUF:
            row("3g", "grant", True, "the TALL form with n=%d" % nb, "STOP", "TALL-BUT-N4", n=nb)
        elif tall_form:
            row("3g", "grant", False, "the TALL form %d x %d, n=5" % (pb["width"], pb["height"]))
            if pb["width"] > 784 or pb["height"] > TALL_H:
                rep.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((pb["width"] - 784) / 2.0, (pb["height"] - TALL_H) / 2.0))
        else:
            fname = pb["form"] + ("-NARROW" if pb["narrow"] is not None else "") + ("-572" if pb["hdr_h"] == TALL_H else "")
            row("3g", "grant", False, "not the TALL form (%s): reported, never accepted" % fname)
            rep.append("REPORTED: R1 NOT TALLER form=%s" % fname)

    # rank 3n: the clean never ran
    nc = None
    for (ia, la), (ib, lb) in zip(FL, FL[1:]):
        fa, fb, mx = A.field(la, "fl"), A.field(lb, "fl"), A.field(lb, "fcmax")
        if isinstance(fa, int) and isinstance(fb, int) and isinstance(mx, int) and fb - fa >= NOCLEAN_FL and mx == 0:
            nc = (tof(lb), fb - fa); break
    row("3n", "noclean", nc is not None, ("at t=%d fl grew by %d and fcmax=0" % nc) if nc else "fcmax > 0 wherever fl grew by 2 or more",
        "STOP-NOCLEAN", "FCMAX-0", **({"t": nc[0], "dfl": nc[1]} if nc else {}))

    # rank 4: his words, before rule L
    state, keys, why = A.read_statement(statement, KEYS)
    c4 = [c for k, b, c in (("sprites_wrong", "yes", "SPRITES"), ("sound_wrong", "yes", "SOUND"), ("streaks_or_tearing_seen", "yes", "STREAKS-TEAR"),
                            ("picture_sound_usual", "no", "NOT-USUAL")) if keys.get(k) == b]
    row("4", "words", bool(c4), " + ".join(c4) or "sprites_wrong %s, sound_wrong %s, streaks_or_tearing_seen %s, picture_sound_usual %s"
        % tuple(keys.get(k, "absent") for k in ("sprites_wrong", "sound_wrong", "streaks_or_tearing_seen", "picture_sound_usual")),
        "STOP-STATEMENT", " + ".join(c4) if c4 else None)

    # rank 5: rule L
    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu and tof(l) <= LEG_END]
    bwin, bwhy = load_r0582(base)
    bad = None
    worst = None
    for i, l in leg:
        t = tof(l)
        lead, late = A.aw_lead_late(l)
        r = A.field(l, "ratio")
        thr = A.field(l, "throttled")
        if isinstance(lead, int) and (worst is None or lead < worst[1]):
            worst = (t, lead)
        if bad is None and ((lead is not None and lead < LEAD_MIN) or r != 100 or (t >= THR_FROM and thr is not None and thr != 0)):
            bad = (t, lead, late, r)
    ts = [tof(l) for _, l in leg]
    leg_last = max(ts, default=0)
    if bad is not None:
        t, lead, late, r = bad
        wd = {"worst_t": worst[0], "worst_lead": worst[1]} if worst else {}
        if bwin is None:
            row("5", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s; R0582's capture %s" % (t, lead, late, r, bwhy), "FAIL RULE-L",
                "window t=%d; BASE-ABSENT; structure %s" % (t, cck), t=t, lead=lead, late=late, ratio=r, **wd)
        else:
            bl, bt = bwin.get(t, (None, None))
            row("5", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s" % (t, lead, late, r), "FAIL RULE-L",
                "window t=%d; R0582 lead=%s late=%s; structure %s" % (t, bl, bt, cck), t=t, lead=lead, late=late, ratio=r, r0582_lead=bl, r0582_late=bt, **wd)
    elif leg_last < LEG_END or any(x not in ts for x in LEG_NEED):
        row("5", "rule L", True, "no window violated, but the leg ends at t=%d" % leg_last, inv[0], inv[1] + "RULE-L-SHORT", leg_last=leg_last)
    elif bwin is None:
        row("5", "rule L", True, "held, but R0582's capture %s is %s: never a PASS" % (base, bwhy), "BASE-ABSENT", bwhy.replace(" ", "-"), leg_last=leg_last)
    else:
        row("5", "rule L", False, "%d windows to t=%d, none violated (worst %d at t=%d)" % (len(leg), leg_last, worst[1] if worst else 0, worst[0] if worst else 0))
    rep.append(context(leg, tof, bwin))

    # rank 6: the statement
    if state in ("missing", "badkey"):
        row("6", "statement", True, why, "NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    elif state == "words":
        row("6", "statement", True, why, "NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    else:
        row("6", "statement", False, "six keys, each yes or no")

    # REPORTED R3, R4, R5
    if keys.get("stutter_or_flashing_seen") == "yes":
        rep.append("REPORTED: R3 STUTTER stutter_or_flashing_seen=yes")
    if keys.get("firmware_same") == "no":
        rep.append("REPORTED: R4 FW-CHANGED firmware_same=no")
    mxs = [A.field(l, "fcmax") for _, l in FL]
    mxs = [v for v in mxs if isinstance(v, int)]
    if mxs:
        cl = [(A.field(l, "fcl"), A.field(l, "fl")) for _, l in FL]
        cl = [(a, b) for a, b in cl if isinstance(a, int) and isinstance(b, int)]
        fcl, fl = cl[-1] if cl else (0, 0)
        rep.append("REPORTED: R5 fcmax_max=%d fcl=%d fl=%d (recorded, not judged)" % (max(mxs), fcl, fl))
    return tab, hit, rep


def read(capture, statement=None, second=False, cck="NOT-GIVEN", base=BASE_LOG):
    tab, hit, rep = evaluate(capture, statement, second, cck, base)
    out = list(tab)
    top = next((r for r in ORDER if r in hit), None)
    if top is None:
        v, c, d = "PASS", "-", {}
    else:
        v, c, d = hit[top]
    out.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, d[k]) for k in sorted(d)) or "-"))
    for r in ORDER:
        if r in hit and r != top:
            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s | DIGITS: %s" % (r, hit[r][0], hit[r][1], " ".join("%s=%s" % (k, hit[r][2][k]) for k in sorted(hit[r][2])) or "-"))
    out += rep
    return out, (v, c, d)


def selftest():
    ok = True
    ok &= FATAL_C0.match("[SMP] FATAL core 0 el=1 vec=0 esr=0x1E000000 elr=0x0000000000081234 far=0x0000000000000000 spsr=0x00000000600003C5 ec=fp-simd-trap halted") is not None
    ok &= FATAL_C0.match("[SMP] FATAL core 0 el=1 vec=0 esr=1E000000 elr=0x0 far=0x0 spsr=0x0 ec=fp-simd-trap halted") is None
    ok &= (0x1E000000 >> 26) & 0x3F == EC_FPSIMD and (0x96000045 >> 26) & 0x3F == 0x25
    mw = WARN_SMP.search("[R0449 KS] t=5s x smp=3/3 wk=1/2/3 WARNING smp: core 1 fault esr=0x1E000000 elr=0x0000000000081234 far=0x0000000000000000 el=1 vec=0 benchmark=void")
    ok &= mw is not None and mw.group(1) == "1"
    b, why = load_r0582(BASE_LOG)
    ok &= b is not None and b.get(10) == (78, 0) and b.get(110) == (-1920, 1)
    ok &= ORDER.index("3") < ORDER.index("4") < ORDER.index("5") < ORDER.index("6")
    print("[%s] read_s1_r0583.py selftest (the core-0 FATAL grammar, EC 0x07 from esr, the core-N latched fault; R0582's capture pinned, t=10 +78/0 and t=110 -1920/1; "
          "the ladder's order; the injected cases are inject_s1_r0583.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    opts, args, k = {}, [], 1
    while k < len(argv):
        a = argv[k]
        if a in ("--cck", "--base"):
            opts[a] = argv[k + 1]; k += 2; continue
        if a == "--second":
            opts[a] = True; k += 1; continue
        args.append(a); k += 1
    if not args:
        print(__doc__); return 2
    out, _ = read(args[0], args[1] if len(args) > 1 else None, "--second" in opts, opts.get("--cck", "NOT-GIVEN"), opts.get("--base", BASE_LOG))
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
