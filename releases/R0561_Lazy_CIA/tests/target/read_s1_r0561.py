#!/usr/bin/env python3
"""read_s1_r0561.py - R0561's FIRST reader of the sitting S1 (ADR-0022 Amendment A1, RATIFIED by Francesco 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b;
Q4 a"; his answer of 2026-12-08 after the rebase, "a: la porto avanti": ONE F boot, rule L on Spooky Town, which says whether R0561 does harm and does not
measure the gain; docs/risposta_rebase.md). Model in force: Opus 5.5. WRITTEN BEFORE ANY CAPTURE of an R0561 image exists (docs/gate4/run_sheet_s1.txt).
Built on R0582's first reader (read_s1_r0582.py, imported by inclusion, unedited: its R0581 helpers, the [R0582] line's grammar and the geometry's len);
the second reader, read_s1b_r0561.py, is built on R0582's SECOND reader and shares no function with this one (inject_s1_r0561.py checks it); the two must
agree to the digit on every injected case.

ONE CAPTURE: kernel8-r0561-f (main's shipped configuration - R0581's 784 x 572 frame, 5 buffers, R0582's clean on core 2 - plus R0561's lazy CIA): Spooky
Town from power-on, menu closed, to t >= 390 s; then his four answers; then two minutes untouched (the drain).

WHY RULE L (check_cck_structure.sh reads DIFFERS at SC1 for R0561 against R0582's base, docs/rebase_record.txt 3.2; ADR-0023 A3 addendum D-A3.8 item 4):
a release whose F image reads DIFFERS carries a Spooky Town rule-L row. Here it is a NO-HARM check: every 5 s window to t = 365 with lead_min_us >= -5,000,
ratio 100, throttled 0 from t = 35, read against R0582's sat base (its sitting S1 repeat, logs/r0582_s1_f2.log, copied byte for byte beside this file,
sha256 pinned). Each window's difference from the base is REPORTED and never judged: the only judgement is rule L's.

HOW IT READS: EVERY ROW is evaluated on every capture, independently, and printed ("ROW <rank> <name>: applies|no - <evidence>"). The VERDICT is the
highest-ranked row that applies; every OTHER row that applies is printed under it ("ALSO APPLIES: rank <r> <verdict> | CAUSE: <cause>"): no row masks
another. REPORTED rows never decide; they are printed beside every verdict.
  rank 1  the capture: one identity line (NO-ID, TWO-ID); not cut inside a status line (TRUNCATED); Spooky Town loaded (NOT-SPOOKY); a status line at
          t >= 390 (SHORT-CAPTURE); drained (LOG-NOT-DRAINED) ........................... INVALID (with --second: STOP SECOND-INVALID <cause>)
  rank 2  the image: banner tag r0561-f (else WRONG-IMAGE tag=...: r0582-f, the base, above all); no other release's "presented area:" line; R0581's
          line once in its grammar (BOOT-LINE-MISSING / -TWICE / -GRAMMAR; MALFORMED buffer count); R0582's "[R0582] picture clean:" line once when the
          flip core started and never without it, rule L1, len = the geometry's (CLEAN-LINE-*, CLEAN-RULE, CLEAN-LEN) ..... INVALID (--second: STOP)
  rank 3  STOP, the hard faults: init failed; the stage stopped; rows dropped (DENISE-RING); FATAL; WARNING flip-span (SPAN); any other WARNING;
          throttled != 0 from t = 35; " flip: refused" / " torn" / " off", the boot line's 0 buffers; fstall, fmis (ECHO), mix not 0 on the last status
          line; ratio < 100 after t = 30 (a card load excused)
  rank 4  THE GRANT: the shipped configuration is the TALL form with " flip: on n=5". The TALL form with n != 5: STOP TALL-BUT-N4. Not the TALL form:
          INVALID NOT-TALLER (form=...): the boot did not run the configuration whose harm it is to read (--second: STOP SECOND-INVALID NOT-TALLER).
          A grant larger than 784 x 572 is REPORTED (R1 TALL-PADDED).
  rank 5  HIS ANSWERS that show harm or a changed bench: tearing_seen yes (TEAR), stutter_or_flashing_seen yes (STUTTER), picture_sound_usual no
          (SOUND-NOT-USUAL), firmware_same no (FW-CHANGED) ................................................ STOP (the causes joined by " + ")
  rank 6  RULE L: the leg from the boot to the first menu opening, windows with t <= 365; the FIRST violated window: FAIL RULE-L, beside the base's
          window and check_cck_structure.sh's verdict (--cck); no violation but the leg short (it ends before 365 or lacks t = 10, 120 or 350): INVALID
          RULE-L-SHORT (--second: STOP); the base absent or altered: BASE-ABSENT (never a PASS)
  rank 7  the statement absent, a key missing or outside its words: NO-STATEMENT; prose in place of a key: NEEDS-KEY
  rank 8  PASS (no row applies)
  REPORTED R1 TALL-PADDED; R2 one line per leg window, "t= lead= base= diff= late= base_late=" (diff = lead - base, in us; "none" where either is
           absent); R3 the leg's summary (windows, better/equal/worse than the base, the sum of the differences and its floor mean, the worst window of
           each, the structure verdict). Recorded, never judged.
Output: the ROW table, then exactly one "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>", the ALSO APPLIES lines, the REPORTED lines.
Usage: python3 -I -B read_s1_r0561.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1_r0561.py --selftest
"""
import hashlib
import importlib.util
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R0582_A = os.path.join(HERE, "..", "..", "..", "R0582_Clean_Core2", "tests", "target", "read_s1_r0582.py")


def _load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


R82 = _load(R0582_A, "read_s1_r0582_for_r0561")
A = R82.A                        # R0581's first reader's helpers, as R0582's first reader loaded them

TAG = "r0561-f"
RULE = "L1"                      # the shipped build's clean rule (R0582, his "L1: parte appena pulito")
CAPTURE_END = 390
LEG_END = 365
LEG_NEED = (10, 120, 350)
LEAD_MIN = -5000
THR_FROM = 35
RATIO_FROM = 30
N_BUF = 5
TALL_H = 572
TALL_W = 784
BASE_LOG = os.path.join(HERE, "r0582_s1_f2.log")   # R0582's sitting S1 repeat, byte for byte (logs/r0582_s1_f2.log, 412,009 bytes)
BASE_SHA = "44162d1d64c98a52064fc016aa6442004fde90c2f7ebf33fb3b7f4e5dc4a4c5f"
KEYS = ("tearing_seen", "stutter_or_flashing_seen", "picture_sound_usual", "firmware_same")
ORDER = ("1", "2", "3", "4", "5", "6", "7")
CLEAN_PREFIX = "[R0582] picture clean: "
STARTED_PREFIX = "[R0546] flip core: started"


def load_r0582_base(path):
    """-> ({t: (lead, late)} of the base's leg before any menu opening, None) or (None, why)"""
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


def fmt(v):
    return "none" if v is None else "%d" % v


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
    elif pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None and (pb["width"] < TALL_W or pb["height"] < TALL_H):
        c2.append(("BOOT-LINE-GRAMMAR", {"width": pb["width"], "height": pb["height"]})); pb = None
    elif pb["nbuf"] != 0 and pb["nbuf"] != min(N_BUF, pb["virt_h"] // max(pb["height"], 1)):
        c2.append(("MALFORMED", {"nbuf": pb["nbuf"], "virt_h": pb["virt_h"], "height": pb["height"]}))
    cls = [l for l in L if l.startswith(CLEAN_PREFIX)]
    cm = R82.CLEAN_RX.match(cls[0]) if len(cls) == 1 else None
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
        if pb is not None and int(cm.group(3)) != R82.want_len(pb["height"], pb["pitch"]):
            c2.append(("CLEAN-LEN", {"len": int(cm.group(3)), "want": R82.want_len(pb["height"], pb["pitch"])}))
    row("2", "image", bool(c2), ", ".join(c for c, _ in c2) or "tag %s; the [R0581] line once, form %s %d x %d, %d buffers; the [R0582] line once, rule %s, len %s"
        % (tag, pb and pb["form"], pb and pb["width"] or 0, pb and pb["height"] or 0, pb and pb["nbuf"] or 0, cm and cm.group(1), cm and cm.group(3)),
        inv[0], inv[1] + c2[0][0] if c2 else None, **(c2[0][1] if c2 else {}))

    # rank 3: STOP, the hard faults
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
    prev = -1
    for i, l in S:
        t = tof(l)
        r = A.field(l, "ratio")
        swap = any(L[j].startswith("[R0479] disk change requested: ") or L[j].startswith("[R0463] storage: loaded ") for j in range(prev + 1, i))
        prev = i
        if swap and r is not None and r < 100:
            continue
        if t > RATIO_FROM and (r is None or r < 100):
            c3.append(("RATIO", {"line": i + 1, "t": t})); break
    row("3", "stop", bool(c3), ", ".join(c for c, _ in c3) or "no FATAL, no WARNING, throttled 0, the flip core on, fstall fmis mix 0, ratio 100",
        "STOP", c3[0][0] if c3 else None, **(c3[0][1] if c3 else {}))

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
            if pb["width"] > TALL_W or pb["height"] > TALL_H:
                rep.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((pb["width"] - TALL_W) / 2.0, (pb["height"] - TALL_H) / 2.0))
        else:
            fname = pb["form"] + ("-NARROW" if pb["narrow"] is not None else "") + ("-572" if pb["hdr_h"] == TALL_H else "")
            row("4", "grant", True, "not the TALL form (%s): not the shipped configuration" % fname, inv[0], inv[1] + "NOT-TALLER", form=fname,
                width=pb["width"], height=pb["height"])

    # rank 5: his answers that show harm or a changed bench
    state, keys, why = A.read_statement(statement, KEYS)
    c5 = [c for k, b, c in (("tearing_seen", "yes", "TEAR"), ("stutter_or_flashing_seen", "yes", "STUTTER"), ("picture_sound_usual", "no", "SOUND-NOT-USUAL"),
                            ("firmware_same", "no", "FW-CHANGED")) if keys.get(k) == b]
    row("5", "answers", bool(c5), " + ".join(c5) or "as expected (or not given: rank 7)", "STOP", " + ".join(c5) if c5 else None)

    # rank 6: rule L against R0582's base
    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu and tof(l) <= LEG_END]
    bwin, bwhy = load_r0582_base(base)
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
    if bad is not None:
        t, lead, late, r = bad
        if bwin is None:
            row("6", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s; the base %s" % (t, lead, late, r, bwhy), "FAIL RULE-L",
                "window t=%d; BASE-ABSENT; structure %s" % (t, cck), t=t, lead=lead, late=late, ratio=r)
        else:
            bl, bt = bwin.get(t, (None, None))
            row("6", "rule L", True, "the first violated window t=%d lead=%s late=%s ratio=%s" % (t, lead, late, r), "FAIL RULE-L",
                "window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck), t=t, lead=lead, late=late, ratio=r, base_lead=bl, base_late=bt)
    elif leg_last < LEG_END or any(x not in ts for x in LEG_NEED):
        row("6", "rule L", True, "no window violated, but the leg ends at t=%d or lacks a required window" % leg_last, inv[0], inv[1] + "RULE-L-SHORT",
            leg_last=leg_last)
    elif bwin is None:
        row("6", "rule L", True, "held, but the base %s is %s: never a PASS" % (base, bwhy), "BASE-ABSENT", bwhy.replace(" ", "-"), leg_last=leg_last)
    else:
        row("6", "rule L", False, "%d windows to t=%d, none violated" % (len(leg), leg_last))

    # rank 7: the statement itself
    if state in ("missing", "badkey"):
        row("7", "statement", True, why, "NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    elif state == "words":
        row("7", "statement", True, why, "NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    else:
        row("7", "statement", False, "four keys, each yes or no")

    # REPORTED R2 (each window against the base) and R3 (the summary); never judged
    diffs, better, worse, equal = [], 0, 0, 0
    worst = bworst = None
    for i, l in leg:
        t = tof(l)
        lead, late = A.aw_lead_late(l)
        bl, bt = (bwin or {}).get(t, (None, None))
        d = None if lead is None or bl is None else lead - bl
        rep.append("REPORTED: R2 t=%d lead=%s base=%s diff=%s late=%s base_late=%s" % (t, fmt(lead), fmt(bl), fmt(d), fmt(late), fmt(bt)))
        if d is not None:
            diffs.append(d)
            if d > 0:
                better += 1
            elif d < 0:
                worse += 1
            else:
                equal += 1
        if lead is not None and (worst is None or lead < worst[1]):
            worst = (t, lead)
        if bl is not None and (bworst is None or bl < bworst[1]):
            bworst = (t, bl)
    rep.append("REPORTED: R3 windows=%d compared=%d better=%d equal=%d worse=%d sum_diff=%d mean_diff_floor=%s worst=%s base_worst=%s structure=%s (recorded, not judged)"
               % (len(leg), len(diffs), better, equal, worse, sum(diffs), fmt(sum(diffs) // len(diffs) if diffs else None),
                  "%d@t=%d" % (worst[1], worst[0]) if worst else "none", "%d@t=%d" % (bworst[1], bworst[0]) if bworst else "none", cck))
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
            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))
    out += rep
    return out, (v, c, d)


def selftest():
    ok = True
    b, why = load_r0582_base(BASE_LOG)
    ok &= b is not None and b.get(10) == (78, 0) and b.get(120) == (-50, 1) and b.get(110) == (-1920, 1)
    ok &= len([t for t in b if t <= LEG_END]) == 73 if b else False
    ok &= R82.want_len(572, 3136) == 1781248
    ok &= ORDER.index("3") < ORDER.index("4") < ORDER.index("5") < ORDER.index("6") < ORDER.index("7")
    print("[%s] read_s1_r0561.py selftest (the base r0582_s1_f2.log by its sha256: t=10 +78/0, t=110 -1920/1, t=120 -50/1, 73 windows to t=365; the "
          "geometry's len; the ladder's order; the injected cases are inject_s1_r0561.py's)" % ("PASS" if ok else "FAIL"))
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
