#!/usr/bin/env python3
"""read_s1_r0582.py - R0582's FIRST reader of the sitting S1 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field
rule "L1: parte appena pulito (Recommended)"; specs/clean_core2.md revision 3, CC-17.2 - CC-17.8, DECLARED BEFORE ANY CAPTURE; docs/gate1/sitting_plan.txt revision 3).
Model in force: Opus 5.5. Written at Gate 3, before any capture of an R0582 image exists. R0581's read_s1_r0581.py shape (its S2 form: one capture, Spooky Town only),
F only; R0581's helpers are IMPORTED BY INCLUSION, unedited, where they stay equal (the TALL boot-line grammar, the status fields, the base's windows, the statement's
parse). The second reader, read_s1b_r0582.py, is written separately on read_s1b_r0581.py's helpers and shares no function with this one (inject_s1_r0582.py checks
it); the two must agree to the digit on every injected case (CC-17.3).

ONE CAPTURE: kernel8-r0582-f: Spooky Town from the boot, menu closed, to t >= 390 s; then two minutes untouched (the drain); his six keys (statement.txt).

HOW IT READS (CC-17.3 [r2, B-2]): EVERY ROW is evaluated on every capture, independently, and printed ("ROW <rank> <name>: applies|no - <evidence>"). The VERDICT
is the highest-ranked row that applies; every OTHER row that applies is printed under it, one line each, "ALSO APPLIES: rank <r> <verdict> | CAUSE: <cause>", so that
no row masks another. REPORTED rows never decide; they are printed beside every verdict ("REPORTED: R<n> ..."). Then one line on R0581's own rule L on this image.
  rank 1   the capture: one identity line; not cut inside a status line (TRUNCATED); Spooky Town loaded (NOT-SPOOKY); a status line at t >= 390 (SHORT-CAPTURE);
           drained (R0576's rule: LOG-NOT-DRAINED) ................................................ INVALID (with --second: STOP SECOND-INVALID <cause>)
  rank 2   the image: banner tag r0582-f (else WRONG-IMAGE tag=...: r0581-f2, r0580-*, any P image); no other release's "presented area:" line (WRONG-IMAGE);
           "[R0581] presented area: " once in R0581's grammar (BOOT-LINE-MISSING / -TWICE / -GRAMMAR; MALFORMED buffer count); "[R0582] picture clean: " once
           when "[R0546] flip core: started" is in the capture and never without it (main.c's fc_start prints it right after that line: CLEAN-LINE-MISSING /
           -WITHOUT-START / -TWICE / -GRAMMAR; a flip core never started - flip off, n=4 - is ranks 3 and 4's), its len = the geometry's (568 rows x pitch when the granted height is >= 572, else height x pitch: CLEAN-LEN),
           its rule the ratified build's, L1 (CLEAN-RULE) ......................................... INVALID (with --second: STOP SECOND-INVALID <cause>)
  rank 3   STOP: init failed, the stage stopped, rows dropped; FATAL; "WARNING flip-span" (cause SPAN); any other WARNING; throttled != 0 from t = 35; " flip:
           refused" / " torn" / " off", the boot line's 0 buffers; fstall, fmis (cause ECHO), mix not 0 on the last status line; ratio < 100 after t = 30
  rank 4   THE GRANT (R0581 row 4): the TALL form and " flip: on n=5" continue; the TALL form with n != 5: STOP TALL-BUT-N4; TALL-PADDED and NOT TALLER are REPORTED (R1)
  rank 5   the keys " fcl=" and " fcmax=" on every " flip: on" status line ................... MALFORMED
  rank 6   CONTRACT (his statement, whichever keys are present): streaks_seen yes (STREAKS), tearing_seen yes (TEAR) ......... STOP-CONTRACT
  rank 6b  THE CLEAN NEVER RAN: between two consecutive " flip: on" status lines fl grew by 2 or more and the later line's fcmax is 0 ...... STOP-NOCLEAN
  rank 7   RULE L (CC-17.2, R0581's row 5 unchanged): the leg from the boot to the first menu opening with t <= 365; every window lead_min_us >= -5,000, ratio 100,
           throttled 0 from t = 35; the FIRST violated window: FAIL RULE-L, beside the base (R0580's F first leg, R0581's committed copy, sha256 pinned), R0581's S1
           and S2 readings at t = 10 and 120 and check_cck_structure.sh's verdict (--cck); no violation and the leg short: INVALID RULE-L-SHORT; the base absent or
           altered: BASE-ABSENT (never a PASS)
  rank 8   the statement absent, a key missing or outside its words: NO-STATEMENT; prose in place of a key: NEEDS-KEY
  rank 9   STOP / not read: stutter_or_flashing_seen yes (STUTTER), picture_sound_usual no (SOUND-NOT-USUAL), firmware_same no (FW-CHANGED)
  rank 10  PASS
  REPORTED R1 TALL-PADDED / NOT TALLER (R0581 4b / 4c); R2 C-OUT-OF-MODEL: fcmax above 1,800 us on any status line; R3 LAG: lag_noticed yes; R4 the clean's own
           numbers (recorded, not judged: the largest fcmax, fcl against fl over the run and the largest per-interval share; fage/fph not comparable with R0580/R0581).
Output: the ROW table, then exactly one "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>", the ALSO APPLIES lines, the REPORTED lines, and one
"R0581 RULE L ON THIS IMAGE: ..." line.
Usage: python3 -I -B read_s1_r0582.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1_r0582.py --selftest
"""
import importlib.util
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R0581_A = os.path.join(HERE, "..", "..", "..", "R0581_Full_Height", "tests", "target", "read_s1_r0581.py")


def _load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


A = _load(R0581_A, "read_s1_r0581_for_r0582")

TAG = "r0582-f"
RULE = "L1"                      # the ratified build's rule (his "L1: parte appena pulito")
CAPTURE_END = 390                # the run sheet: Spooky Town to t >= 390
LEG_END = 365
LEG_NEED = (10, 120, 350)
LEAD_MIN = -5000
THR_FROM = 35
RATIO_FROM = 30
N_BUF = 5
TALL_H = 572
CLEAN_ROWS_TALL = 568            # 2 x 284 (ADR-0058 A6.D4): the clean never covers the black rows 568..571
FCMAX_MODEL_US = 1800            # CC-8.3: the model's range ends at C = 1.8 ms (R2)
NOCLEAN_FL = 2                   # rank 6b: fl grew by 2 or more
R0581_SEEN = {10: ((-24110, 76), (-9700, 69)), 120: ((-5858, 73), (-1241, 53))}   # CC-17.2: R0581's S1 and S2 readings (lead, late)
KEYS = ("streaks_seen", "tearing_seen", "stutter_or_flashing_seen", "lag_noticed", "picture_sound_usual", "firmware_same")
CLEAN_PREFIX = "[R0582] picture clean: "
STARTED_PREFIX = "[R0546] flip core: started"
CLEAN_RX = re.compile(r"^\[R0582\] picture clean: core 2, rule (L\d), base=0x([0-9A-F]{16}), len=(\d+), stride=(\d+)$")
ORDER = ("1", "2", "3", "4", "5", "6", "6b", "7", "8", "9")


def want_len(height, pitch):
    return (CLEAN_ROWS_TALL if height >= TALL_H else height) * pitch


def flip_lines(S):
    return [(i, l) for i, l in S if " flip: on " in l]


def evaluate(capture, statement=None, second=False, cck="NOT-GIVEN", base=A.BASE_LOG):
    """-> (table lines, {rank: (verdict, cause, digits)}, reported lines, r0581 line)"""
    tab, hit, rep = [], {}, []

    def row(rank, name, applies, evidence, verdict=None, cause=None, **digits):
        tab.append("ROW %s %s: %s - %s" % (rank, name, "applies" if applies else "no", evidence))
        if applies and rank not in hit:
            hit[rank] = (verdict, cause, digits)

    try:
        raw = open(capture, "rb").read()
    except OSError as e:
        row("1", "capture", True, "unreadable", "INVALID", "CAPTURE-UNREADABLE", why=str(e).replace(" ", "_"))
        return tab, hit, rep, "R0581 RULE L ON THIS IMAGE: not read (the capture is unreadable)"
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

    # rank 2: the image and the two boot lines
    c2 = []
    tag = None
    if len(ids) == 1:
        m = A.BANNER.match(ids[0])
        tag = m.group(1) if m else "?"
        if tag != TAG:
            c2.append(("WRONG-IMAGE", {"tag": tag}))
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
    cls = [l for l in L if l.startswith(CLEAN_PREFIX)]
    cm = CLEAN_RX.match(cls[0]) if len(cls) == 1 else None
    started = any(l.startswith(STARTED_PREFIX) for l in L)      # main.c fc_start prints the [R0582] line right after "started", never without it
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
        if pb is not None and int(cm.group(3)) != want_len(pb["height"], pb["pitch"]):
            c2.append(("CLEAN-LEN", {"len": int(cm.group(3)), "want": want_len(pb["height"], pb["pitch"])}))
    row("2", "image", bool(c2), ", ".join(c for c, _ in c2) or "tag %s; the [R0581] line once, form %s %d x %d pitch %d, %d buffers; the [R0582] line once, rule %s, len %s"
        % (tag, pb and pb["form"], pb and pb["width"] or 0, pb and pb["height"] or 0, pb and pb["pitch"] or 0, pb and pb["nbuf"] or 0, cm and cm.group(1), cm and cm.group(3)),
        inv[0], inv[1] + c2[0][0] if c2 else None, **(c2[0][1] if c2 else {}))

    # rank 3: STOP
    c3 = []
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
    for i, l in enumerate(L):
        if "FATAL" in l:
            c3.append(("FATAL", {"line": i + 1})); break
    for i, l in enumerate(L):
        if l.startswith("WARNING flip-span"):
            c3.append(("SPAN", {"line": i + 1})); break
    for i, l in enumerate(L):
        if "WARNING" in l and not l.startswith("WARNING flip-span"):
            c3.append(("WARNING", {"line": i + 1})); break
    for i, l in S:
        t = tof(l)
        thr = A.field(l, "throttled")
        if t >= THR_FROM and thr is not None and thr != 0:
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

    # rank 4: the grant; R1
    if pb is None:
        row("4", "grant", False, "not read (no parsed [R0581] line: rank 2)")
    else:
        n_vals = [int(mm.group(1)) for _, l in S for mm in [re.search(r" flip: on n=(\d+)", l)] if mm]
        nb = next((x for x in n_vals if x != N_BUF), N_BUF if n_vals else 0)
        tall_form = pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None
        if tall_form and nb != N_BUF:
            row("4", "grant", True, "the TALL form with n=%d" % nb, "STOP", "TALL-BUT-N4", n=nb, width=pb["width"], height=pb["height"])
        elif tall_form:
            row("4", "grant", False, "the TALL form %d x %d, n=5" % (pb["width"], pb["height"]))
            if pb["width"] > 784 or pb["height"] > TALL_H:
                rep.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((pb["width"] - 784) / 2.0, (pb["height"] - TALL_H) / 2.0))
        else:
            fname = pb["form"] + ("-NARROW" if pb["narrow"] is not None else "") + ("-572" if pb["hdr_h"] == TALL_H else "")
            why = {None: "NO-TALL-CAUSE", "refused": "TALL-REFUSED", "under": "TALL-UNDERGRANT", "short": "GEOMETRY"}[pb["tall_cause"]]
            if pb["tall_cause"] == "under" and "t_height" in pb["tc"] and pb["tc"]["t_height"] != TALL_H:
                why = "GEOMETRY"
            cfg = (pb["tall_cause"] == "under" and pb["tc"].get("t_virt_h") == 2560 and pb["tc"].get("t_nbuf") == 4 and pb["tc"].get("t_height", TALL_H) == TALL_H)
            row("4", "grant", False, "not the TALL form (%s): reported, never accepted" % fname)
            rep.append("REPORTED: R1 NOT TALLER form=%s why=%s%s" % (fname, why, " CONFIG-LINE-ABSENT-OR-NOT-HONOURED" if cfg else ""))

    # rank 5: the keys
    FL = flip_lines(S)
    bad5 = [(i, l) for i, l in FL if A.field(l, "fcl") is None or A.field(l, "fcmax") is None]
    row("5", "keys", bool(bad5), ("%d status line(s) without fcl= or fcmax=, the first at line %d" % (len(bad5), bad5[0][0] + 1)) if bad5
        else "fcl= and fcmax= on all %d flip status lines" % len(FL), "MALFORMED", "KEYS-ABSENT", **({"line": bad5[0][0] + 1} if bad5 else {}))

    # the statement (rank 6 reads whatever keys are present)
    state, keys, why = A.read_statement(statement, KEYS)
    c6 = [c for k, c in (("streaks_seen", "STREAKS"), ("tearing_seen", "TEAR")) if keys.get(k) == "yes"]
    row("6", "contract", bool(c6), " and ".join(c6) or "streaks_seen %s, tearing_seen %s" % (keys.get("streaks_seen", "absent"), keys.get("tearing_seen", "absent")),
        "STOP-CONTRACT", " + ".join(c6) if c6 else None)

    # rank 6b: the clean never ran
    nc = None
    for (ia, la), (ib, lb) in zip(FL, FL[1:]):
        fa, fb, mx = A.field(la, "fl"), A.field(lb, "fl"), A.field(lb, "fcmax")
        if isinstance(fa, int) and isinstance(fb, int) and isinstance(mx, int) and fb - fa >= NOCLEAN_FL and mx == 0:
            nc = (tof(lb), fb - fa); break
    row("6b", "noclean", nc is not None, ("at t=%d fl grew by %d and fcmax=0" % nc) if nc else "fcmax > 0 wherever fl grew by 2 or more",
        "STOP-NOCLEAN", "FCMAX-0", **({"t": nc[0], "dfl": nc[1]} if nc else {}))

    # rank 7: rule L
    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu and tof(l) <= LEG_END]
    bwin, bwhy = A.load_base(base)
    bad = None
    for i, l in leg:
        t = tof(l)
        lead, late = A.aw_lead_late(l)
        r = A.field(l, "ratio")
        thr = A.field(l, "throttled")
        if (lead is not None and lead < LEAD_MIN) or r != 100 or (t >= THR_FROM and thr is not None and thr != 0):
            bad = (t, lead, late, r); break
    ts = [tof(l) for _, l in leg]
    leg_last = max(ts, default=0)
    r0581 = None
    if bad is not None:
        t, lead, late, r = bad
        seen = R0581_SEEN.get(t)
        sseen = ("R0581 S1 lead=%d late=%d, S2 lead=%d late=%d" % (seen[0] + seen[1])) if seen else "R0581 S1/S2 not on file at t=%d" % t
        if bwin is None:
            cause = "window t=%d; BASE-ABSENT; %s; structure %s" % (t, sseen, cck)
            row("7", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s; the base %s" % (t, lead, late, r, bwhy), "FAIL RULE-L", cause,
                t=t, lead=lead, late=late, ratio=r)
        else:
            bl, bt = bwin.get(t, (None, None))
            cause = "window t=%d; base lead=%s late=%s; %s; structure %s" % (t, bl, bt, sseen, cck)
            row("7", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s" % (t, lead, late, r), "FAIL RULE-L", cause,
                t=t, lead=lead, late=late, ratio=r, base_lead=bl, base_late=bt)
        r0581 = "FAIL (window t=%d lead_min_us=%s)" % (t, lead)
    elif leg_last < LEG_END or any(x not in ts for x in LEG_NEED):
        row("7", "rule L", True, "no window violated, but the leg ends at t=%d" % leg_last, inv[0], inv[1] + "RULE-L-SHORT", leg_last=leg_last)
        r0581 = "not read (the leg ends at t=%d)" % leg_last
    elif bwin is None:
        row("7", "rule L", True, "held, but the base %s is %s: never a PASS" % (base, bwhy), "BASE-ABSENT", bwhy.replace(" ", "-"), leg_last=leg_last)
        r0581 = "held (the base absent: no PASS)"
    else:
        row("7", "rule L", False, "%d windows to t=%d, none violated" % (len(leg), leg_last))
        r0581 = "held (windows to t=%d)" % leg_last

    # rank 8, rank 9
    if state in ("missing", "badkey"):
        row("8", "statement", True, why, "NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    elif state == "words":
        row("8", "statement", True, why, "NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    else:
        row("8", "statement", False, "six keys, each yes or no")
    c9 = [c for k, b, c in (("stutter_or_flashing_seen", "yes", "STUTTER"), ("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ("firmware_same", "no", "FW-CHANGED"))
          if keys.get(k) == b]
    row("9", "health", bool(c9), ", ".join(c9) or "as expected", "STOP", c9[0] if c9 else None)

    # REPORTED R2, R3, R4
    mxs = [(tof(l), A.field(l, "fcmax")) for _, l in FL if isinstance(A.field(l, "fcmax"), int)]
    over = [(t, v) for t, v in mxs if v > FCMAX_MODEL_US]
    if over:
        rep.append("REPORTED: R2 C-OUT-OF-MODEL fcmax_max=%d first_t=%d" % (max(v for _, v in over), over[0][0]))
    if keys.get("lag_noticed") == "yes":
        rep.append("REPORTED: R3 LAG lag_noticed=yes")
    if mxs:
        cl = [(A.field(l, "fcl"), A.field(l, "fl")) for _, l in FL]
        cl = [(a, b) for a, b in cl if isinstance(a, int) and isinstance(b, int)]
        per = [(c2_ - c1_) * 1000 // (f2 - f1) for (c1_, f1), (c2_, f2) in zip(cl, cl[1:]) if f2 > f1]
        fcl, fl = cl[-1] if cl else (0, 0)
        rep.append("REPORTED: R4 fcmax_max=%d fcl=%d fl=%d fcl_permille=%d fcl_interval_max_permille=%d (recorded, not judged; fage and fph not comparable with R0580/R0581)"
                   % (max(v for _, v in mxs), fcl, fl, (fcl * 1000 // fl) if fl else 0, max(per, default=0)))
    return tab, hit, rep, "R0581 RULE L ON THIS IMAGE: " + r0581


def read(capture, statement=None, second=False, cck="NOT-GIVEN", base=A.BASE_LOG):
    tab, hit, rep, r0581 = evaluate(capture, statement, second, cck, base)
    out = list(tab)
    top = next((r for r in ORDER if r in hit), None)
    if top is None:
        v, c, d = "PASS", "-", {}
    else:
        v, c, d = hit[top]
    out.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, d[k]) for k in sorted(d)) or "-"))
    for r in ORDER:
        if r in hit and r != top:
            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))
    out += rep
    out.append(r0581)
    return out, (v, c, d)


def selftest():
    ok = True
    ok &= CLEAN_RX.match("[R0582] picture clean: core 2, rule L1, base=0x000000003E8FA000, len=1781248, stride=64") is not None
    ok &= CLEAN_RX.match("[R0582] picture clean: core 2, rule L1, base=0x3E8FA000, len=1781248, stride=64") is None
    ok &= want_len(572, 3136) == 1781248 and want_len(580, 3136) == 1781248 and want_len(512, 3136) == 1605632
    b, _ = A.load_base(A.BASE_LOG)
    ok &= b is not None and b.get(10) == (-1226, 43)
    ok &= ORDER.index("6") < ORDER.index("6b") < ORDER.index("7") and ORDER.index("3") < ORDER.index("7")
    print("[%s] read_s1_r0582.py selftest (the [R0582] line's grammar, 16 hex digits; the geometry's len 568 x pitch tall, height x pitch at 512; the base's t=10 "
          "-1226/43; the ladder's order; the injected cases are inject_s1_r0582.py's)" % ("PASS" if ok else "FAIL"))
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
    out, _ = read(args[0], args[1] if len(args) > 1 else None, "--second" in opts, opts.get("--cck", "NOT-GIVEN"), opts.get("--base", A.BASE_LOG))
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
