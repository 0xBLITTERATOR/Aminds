#!/usr/bin/env python3
"""read_s5.py - R0578's reader of the sitting S5 (ONE boot, image kernel8-r0578-f, log r0578_s5_f.log; specs/usb_two_players.txt revision 5, section 13 (13.1-13.4), HP1-HP5, AT-6;
the criteria were written there BEFORE this script: revision 4 ratified by Francesco 2026-12-03 ("a: ratifico (Recommended)"); revision 5 (section 13 only, his G3-Q answer "c: tutti e due
(Recommended)": the mouse unplugged and replugged twice, d1 in the Workbench and d2 in the game) AWAITING HIS RATIFICATION; the plan is docs/gate1/sitting_plan.txt, the run sheet docs/gate3/run_sheet.txt).

  python3 -I -B read_s5.py --f r0578_s5_f.log --df0 Wb13_1.adf --wb-disk <his Workbench 1.3 under its card name> --game-disk <the joystick title's card name>
                           --q1 si|no ... --q12 si|no [--img <the kernel file he booted>] [--cfg <the config.txt he booted>]
  python3 -I -B read_s5.py --selftest

HIS TWELVE ANSWERS (rev 5: q1-q10 keep their numbers, q7 and q8 reworded for d1, q11 and q12 new for d2), all in the POSITIVE form (13.3; R0577's lesson), each si or no (no "na": every step of
the sheet is mandatory; a step not done is an INVALID boot). The steps on the board: a, b, d1, c, d2, e, f.
  q1 "il joystick era collegato prima di accendere"                 q2 "il puntatore segue la mano in tutte e quattro le direzioni"    q3 "il tasto sinistro seleziona un'icona"
  q4 "il tasto destro apre la barra dei menu"                       q5 "il titolo del joystick e' partito"                              q6 "il Competition Pro muove e spara"
  q7 (d1) "nel Workbench, senza mouse il puntatore resta fermo"      q8 (d1) "nel Workbench, ricollegato il mouse, il puntatore segue di nuovo la mano"
  q9 "scollegando il Competition Pro tutte le direzioni risultano rilasciate e, ricollegato, funziona"                        q10 "dopo aver ricollegato il ricevitore la tastiera funziona"
  q11 (d2) "nel gioco, senza mouse il Competition Pro muove e spara ancora e, lasciato, tutte le direzioni risultano rilasciate"
  q12 (d2) "nel gioco, ricollegato il mouse, il Competition Pro muove e spara ancora"
THE VERDICT OF EACH "no" (13.3 rev 5): q1 INVALID NOT-COLD; q5 INVALID NO-GAME; q2, q3, q4, q6 FAIL ANSWER-DIREZIONI, -SINISTRO, -DESTRO, -JOYSTICK (R0574's rows); q10 FAIL ANSWER-RICEVITORE
(R0576's); q7 FAIL ANSWER-POINTER-STILL; q8 FAIL ANSWER-MOUSE-RETURN; q9 and q11 FAIL STRANDED-BY-ANSWER; q12 FAIL ANSWER-PAD-AFTER-MOUSE.

HOW R0576's READER IS REUSED (not edited, not copied; 13.1: "loads read_s4.py by path as R0577's did"): releases/R0576_USB_Other_Pads/tests/target/read_s4.py is LOADED BY PATH as a private
instance; its read_boot4() reads the log as R0576's one boot (R0574's rows through R0574's reader, IPX1-IPX5, PADCLS, the receiver's lines, TORN, LOG-NOT-DRAINED, RECV-DROPPED, the cold cross-check,
step e (the Competition Pro replugged) and step f (the receiver replugged): S5's steps e and f are S4's). The instance's NAME, LOGNAME and pins are set to this sitting's. His answers are mapped onto
S4's: q1-q6 -> q1-q6, q10 -> q9; S4's q7 (typing with a direction held: not a step of S5) and S4's q8 are given as no answer (None: no row of S4 or R0574 fires on them); S5's q7, q8, q9, q11, q12
are read HERE.

THE RING'S ORDER (rev 5, 13.2): core 3 writes a mount's NOTE immediately BEFORE the device's dev record and an unmount's NOTE immediately BEFORE its gone record, in the same millisecond
(usb_enum.c:1183 before :1199, :652 before :663; T-ASSIGN's note_m transcript, TP_TX=1). Core 0 prints the ring FIFO, so that order is the log's. TEST-AUTHORING DEFECT OF REV 4, FOUND AT G3-Q
AND FIXED HERE: rev 4's RANK-LOST looked for the pad's gone record BETWEEN the n >= 1 NOTE and the n = 0 NOTE, and NOTE-M for the m = 0 NOTE AFTER the mouse's gone record - the order of rev 4's
synthetic generator, not the code's; on a real good log both would have FAILED (shown: docs/gate3/g3q_record.txt).

THE R0578 ROWS (13.2, 13.4; every failure is defined by a NAMED LOG FIELD, G2-13):
  P2-SPURIOUS   (i) px_p2on, px_p2off or px_p2sw > 0 on any status line with the full snapshot, OR a NOTE "players" record with n >= 2, d1 != 0 or p2 != 0 (the receiver ranked, or a pad counted twice)
  PX2-ABSENT    a full " px:" token without the three R0578 words p2on= p2off= p2sw= (the printer of an image that is not R0578's: TP-7.12)
  RANK-LOST     (ii) a NOTE with n = 0 while a pad is mounted: a NOTE with n = 0 right after a NOTE with n >= 1 with no "gone" record of a pad's slot between it and the NEXT NOTE (the code's order:
                the unmount's NOTE, then its gone record); or, at the end, px_mount - px_unmount = 1 and the last NOTE's n = 0 (or no NOTE with n >= 1 at all) - held NOT-JUDGED under LOG-NOT-DRAINED
  NOTE-M        a cycle of the mouse (its gone record, then its next dev record) without an m = 0 NOTE between the mouse's previous dev record and the gone record, or without an m = 1 NOTE
                between the gone record and the next dev record (13.2: "a NOTE is written at each change of the tuple"; the code's order) - held NOT-JUDGED under LOG-NOT-DRAINED
  FLUSH-UNPAIRED (iii-b) px_flush > px_defer on any full status line (a flush that no deferral opened). px_defer and px_flush themselves are INFORMATION (13.2; R2-3: OWED is WITHDRAWN)
  DROP          (iv) pd_drop or pd_lost > 0 (and pt_drop, kb_drop: 13.2's list) on any status line with the snapshot
  GAP           (v) kbd_seq_gaps > 0 on any status line
  DEAD          (x) a FATAL line, a "[USBH] dead" record or a " usb: st=dead" status token
  L             (vi) rule L: R0574's RULE-L row (lead_min_us >= -5,000 us, ratio = 100, throttled 0 in every window before the menu), its FAIL renamed L here
  FLOOR         (xi) the mouse's 1 Hz attach and 8 ms floor stopped while mounted: R0574's IP7b and IP8 rows, renamed FLOOR here
  TORN          (xii) R0576's TORN-DENSE (R-S3B-READER-TORN's bound: TORN n of N always printed)
  INVALID       (vii) the banner without " usb-pad2=on" (WRONG-IMAGE) or a wrong sha256 (WRONG-SHA); (viii) no "boot start=", two image lines, truncated without FATAL (R0574's REBOOTED,
                NO-USB-BOOT, BOOT-NOT-COMPLETED); (ix) the Competition Pro not plugged before power (q1 no or the log's cold cross-check: NOT-COLD); S4's CPRO-NOT-REPLUGGED (step e),
                RECV-NOT-REPLUGGED (step f), LOG-NOT-DRAINED, RECV-DROPPED; q5 no (NO-GAME, the title did not start);
                (xiii) rev 5, THE MOUSE'S TWO CYCLES: fewer than two cycles in the records (a gone record of the mouse followed by its next dev record): MOUSE-NOT-REPLUGGED; then, by the status
                lines' pt snapshot (NOT by the records' place: core 0 prints the records after the status lines, 16 records and 512 bytes a line, so a record can follow a reset line it preceded),
                no complete cycle between the last snapshot before the Workbench's reset and the last before the game's: MOUSE-D1-MISSING; none from there to the last snapshot: MOUSE-D2-MISSING.
                A window's complete cycles = the growth of pt_unmount, less one if the mouse is out at the window's end (pt_mount - pt_unmount = 0 there): an unplug in one phase replugged in the
                next counts in neither. The resets: the first REWOUND line after the last request of the Workbench's diskette (before the game's), and the first after the game's last request.
THE ORDER OF THE VERDICT (13.3 with R0576's order kept): (1) the INVALIDs of the capture itself (WRONG-IMAGE first, then R0574's early ones); (2) EVERY FAIL the log shows - R0578's rows
first (the sitting's purpose), then R0576's and R0574's, except those held NOT-JUDGED; (2b) LOG-NOT-DRAINED, RECV-DROPPED; (3) the INVALIDs of the precondition or the order (S4's, then
MOUSE-NOT-REPLUGGED, MOUSE-D1-MISSING, MOUSE-D2-MISSING); (4) his FAIL answers (S4's mapped ones, then q7, q8, q9, q11, q12 here).
Exit: 0 PASS, 1 FAIL, 2 the log unreadable, 3 INVALID, 4 a usage error.
"""
import hashlib, importlib.util, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))


def _load(name, rel):
    sp = importlib.util.spec_from_file_location(name, os.path.join(ROOT, rel))
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


S4 = _load("read_s4_for_r0578", "releases/R0576_USB_Other_Pads/tests/target/read_s4.py")   # R0576's reader, a PRIVATE instance (not edited); it loads R0574's as its own
R = S4.R
Unreadable = S4.Unreadable
YES, NO = S4.YES, S4.NO
NAME = "r0578-f"
LOGNAME = "r0578_s5_f.log"
# the delivered image (docs/gate3/images_build.txt; the run sheet): pinned at Gate 3 after the delivery of 2026-12-03 (built twice from 010f5e97, cmp-identical;
# /home/francesco/aminds-target-images/kernel8-r0578-f/)
PIN_IMG = "3c5fccc2fe3b0abbf6954eedb1bd5791147b86b949d3f5afe8bc1df1a258e898"
PIN_CFG = "78ea01ea624219c32688a4e3c3b3b89d00a6f1d09a5d515370d0aa0c3eddb184"
S4.NAME, S4.LOGNAME, S4.PIN_IMG, S4.PIN_CFG = NAME, LOGNAME, PIN_IMG, PIN_CFG

PX2 = re.compile(r" px: walk=\d+ .*?mfull=\d+ p2on=(\d+) p2off=(\d+) p2sw=(\d+)(?= |$)")
PXTOK = re.compile(r" px: walk=\d+ ")
NOTE_PL = re.compile(r"^\[USBH\] note t=(\d+) what=players n=(\d+) m=(\d+) d0=(\d+) d1=(\d+) p2=(\d+)(?: #\d+)?$")
PADCLS_DRV = re.compile(r"^\[USBH\] padcls t=\d+ slot=(\d+) if=\d+ coll=\d+/\d+ verdict=driven ")
RENAME = {"RULE-L": "L", "IP7b": "FLOOR", "IP8": "FLOOR"}
CPROS = (R.CPRO, ("0738", "2217"))
QUESTIONS = ["il joystick era collegato prima di accendere", "il puntatore segue la mano in tutte e quattro le direzioni", "il tasto sinistro seleziona un'icona",
             "il tasto destro apre la barra dei menu", "il titolo del joystick e' partito", "il Competition Pro muove e spara",
             "nel Workbench, senza mouse il puntatore resta fermo", "nel Workbench, ricollegato il mouse, il puntatore segue di nuovo la mano",
             "scollegando il Competition Pro tutte le direzioni risultano rilasciate e, ricollegato, funziona", "dopo aver ricollegato il ricevitore la tastiera funziona",
             "nel gioco, senza mouse il Competition Pro muove e spara ancora e, lasciato, tutte le direzioni risultano rilasciate",
             "nel gioco, ricollegato il mouse, il Competition Pro muove e spara ancora"]
NQ = len(QUESTIONS)
# rev 5 (13.3): his own FAIL answers read here, in this order, with the verdict of each "no"
MY_ANSWERS = (("q7", "ANSWER-POINTER-STILL"), ("q8", "ANSWER-MOUSE-RETURN"), ("q9", "STRANDED-BY-ANSWER"), ("q11", "STRANDED-BY-ANSWER"), ("q12", "ANSWER-PAD-AFTER-MOUSE"))
IF_MOUSE = re.compile(r"^\[USBH\] if t=\d+ slot=(\d+) if=\d+ cls=3/1/2 ")


def mouse_cycles(L, rec):
    """rev 5: the mouse's cycles in the RECORDS. The mouse = the device whose dev record precedes (the code's order: dev, then its if records) an if record of class 3/1/2 on its slot (failing
    that, the first enumeration whose own if list holds 3/1/2, R0574's reading). A cycle = a gone record of the mouse's current slot, then the mouse's next dev record.
    -> (cycles [{"prev": i of the previous dev record, "gone": i, "dev": i}], number of the mouse's dev records)"""
    devs = rec["enums"]
    mid = None
    for i, l in enumerate(L):
        m = IF_MOUSE.match(l)
        if m:
            sl = int(m.group(1))
            prev = [e for e in devs if e["slot"] == sl and e["i"] < i]
            nxt = [e for e in devs if e["slot"] == sl and e["i"] > i]
            e = prev[-1] if prev else (nxt[0] if nxt else None)
            if e:
                mid = (e["vid"], e["pid"])
                break
    if mid is None:
        mice = [e for e in devs if any(f["cls"] == (3, 1, 2) for f in e["ifs"])]
        mid = (mice[0]["vid"], mice[0]["pid"]) if mice else None
    if mid is None:
        return [], 0
    ev = [(e["i"], "dev", e["slot"]) for e in devs if (e["vid"], e["pid"]) == mid] + [(g[0], "gone", g[2]) for g in rec["gones"]]
    ev.sort()
    cycles, last_dev, cur, gone = [], None, None, None
    for i, k, sl in ev:
        if k == "dev":
            if gone is not None:
                cycles.append({"prev": last_dev, "gone": gone, "dev": i})
                gone = None
            last_dev, cur = i, sl
        elif cur is not None and sl == cur and gone is None:
            gone, cur = i, None
    return cycles, sum(1 for x in ev if x[1] == "dev")


def mouse_phases(L, S, a):
    """rev 5: the complete cycles of the mouse in each phase, by the status lines' pt snapshot (13.2, 13.4 (xiii)). -> dict or None (the two resets not found: S4's swap rows say why)"""
    reqs = [(i, R.REQ.match(l).group(1).strip()) for i, l in enumerate(L) if R.REQ.match(l)]
    rew = [i for i, l in enumerate(L) if l.startswith(R.REWOUND)]
    gi = [i for i, n in reqs if n == a.get("game_disk")]
    wi = [i for i, n in reqs if n == a.get("wb_disk") and (not gi or i < gi[-1])]
    if not gi or not wi:
        return None
    r_wb = next((r for r in rew if wi[-1] < r < gi[-1]), None)
    r_gm = next((r for r in rew if r > gi[-1]), None)
    if r_wb is None or r_gm is None:
        return None
    snaps = [s for s in S if s["snap"]]

    def last_before(i):
        c = [s for s in snaps if s["i"] < i]
        return c[-1] if c else None

    def complete(b, e):
        """the cycles completed inside the window (b, e]: pt_unmount's growth, less one if the mouse is out at e"""
        if e is None:
            return 0
        bu = b["pt"]["unmount"] if b else 0
        du = e["pt"]["unmount"] - bu
        out = (e["pt"]["mount"] - e["pt"]["unmount"]) == 0
        return max(0, du - (1 if (out and du > 0) else 0))
    b1, e1 = last_before(r_wb), last_before(r_gm)
    e2 = snaps[-1] if snaps and snaps[-1]["i"] > r_gm else None
    lbl = lambda s: s["lbl"] if s else "-"
    return {"d1": complete(b1, e1) if (b1 and e1 and e1["i"] > b1["i"]) else 0, "d2": complete(e1, e2) if (e1 and e2) else 0, "demo": complete(None, b1),
            "w1": "%s .. %s" % (lbl(b1), lbl(e1)), "w2": "%s .. %s" % (lbl(e1), lbl(e2)), "r_wb": r_wb, "r_gm": r_gm}


def r0578_rows(L, S, cut, a=None):
    """-> (fails [(cause, why)], held [(cause, why)], info [str], facts dict) - the rows of 13.2/13.4 read on the printed log"""
    fails, held, info = [], [], []
    idle, _ = S4.drain_idle(L, cut)
    # DEAD (x)
    for i, l in enumerate(L):
        if "FATAL" in l or l.startswith("[USBH] dead ") or " usb: st=dead " in l:
            fails.append(("DEAD", "log line %d: %s" % (i + 1, l[:160])))
            break
    full = [s for s in S if s["full"]]
    # P2-SPURIOUS (i) and PX2-ABSENT on the status lines
    for s in S:
        l = L[s["i"]]
        if not s["full"] or not PXTOK.search(l):
            continue
        m = PX2.search(l)
        if not m:
            fails.append(("PX2-ABSENT", "%s: the ' px:' token lacks p2on= p2off= p2sw= (an image without R0578's printer, TP-7.12)" % s["lbl"]))
            break
        p2on, p2off, p2sw = (int(x) for x in m.groups())
        if p2on or p2off or p2sw:
            fails.append(("P2-SPURIOUS", "%s: px_p2on %d px_p2off %d px_p2sw %d (a player-2 frame with one pad on the board)" % (s["lbl"], p2on, p2off, p2sw)))
            break
    # FLUSH-UNPAIRED (iii-b), DROP (iv), GAP (v)
    for s in full:
        x = s["px"]
        if x["flush"] > x["defer"]:
            fails.append(("FLUSH-UNPAIRED", "%s: px_flush %d > px_defer %d (a flush that no deferral opened)" % (s["lbl"], x["flush"], x["defer"])))
            break
    for s in S:
        if not s["snap"]:
            continue
        d = []
        for nm, v in (("pd_drop", s["pd"]["drop"]), ("pd_lost", s["pd"]["lost"]), ("pt_drop", s["pt"]["drop"]), ("kb_drop", s["kb"]["drop"])):
            if v:
                d.append("%s %d" % (nm, v))
        if d:
            fails.append(("DROP", "%s: %s" % (s["lbl"], ", ".join(d))))
            break
    for s in S:
        if s["kbd_seq_gaps"]:
            fails.append(("GAP", "%s: kbd_seq_gaps %d" % (s["lbl"], s["kbd_seq_gaps"])))
            break
    # the NOTE records, the pads' slots, the mouse
    rec = R.usb_records(L)
    notes = []
    for i, l in enumerate(L):
        m = NOTE_PL.match(l)
        if m:
            notes.append({"i": i, "n": int(m.group(2)), "m": int(m.group(3)), "d0": int(m.group(4)), "d1": int(m.group(5)), "p2": int(m.group(6))})
    for nt in notes:
        if nt["n"] >= 2 or nt["d1"] != 0 or nt["p2"] != 0:
            fails.append(("P2-SPURIOUS", "log line %d: NOTE players n=%d m=%d d0=%d d1=%d p2=%d (a second player ranked: the receiver, or a pad counted twice)" % (nt["i"] + 1, nt["n"], nt["m"], nt["d0"], nt["d1"], nt["p2"])))
            break
    padslot = {}           # slot -> True while it holds a pad (a Competition Pro's dev record, or a driven PADCLS record), False after its gone
    events = []            # (i, kind, slot)
    for e in rec["enums"]:
        if (e["vid"], e["pid"]) in CPROS:
            events.append((e["i"], "pad", e["slot"]))
    for i, l in enumerate(L):
        m = PADCLS_DRV.match(l)
        if m:
            events.append((i, "pad", int(m.group(1))))
    for g in rec["gones"]:
        events.append((g[0], "gone", g[2]))
    events.sort()
    def pad_gone_between(lo, hi):
        """a gone record, at a line strictly between lo and hi, of a slot that holds a pad there"""
        cur = {}
        for i, k, sl in events:
            if i >= hi:
                break
            if k == "pad":
                cur[sl] = True
            elif k == "gone" and cur.get(sl) and i > lo:
                return True
            elif k == "gone":
                cur[sl] = False
        return False
    # rev 5: the code's order (13.2): the pad's unmount writes its n = 0 NOTE, THEN the gone record (usb_enum.c:652, :663): the gone is looked for between the n = 0 NOTE and the next NOTE
    for k, nt in enumerate(notes):
        if nt["n"] == 0 and k > 0 and notes[k - 1]["n"] >= 1:
            hi = notes[k + 1]["i"] if k + 1 < len(notes) else len(L)
            if not pad_gone_between(nt["i"], hi):
                fails.append(("RANK-LOST", "log line %d: NOTE players n=0 after the NOTE n=%d at line %d with no gone record of a pad's slot after it before the next NOTE (the pad's rank lost)"
                              % (nt["i"] + 1, notes[k - 1]["n"], notes[k - 1]["i"] + 1)))
                break
    if full:
        x = full[-1]["px"]
        if x["mount"] - x["unmount"] == 1 and (not notes or notes[-1]["n"] == 0):
            w = ("RANK-LOST", "px_mount - px_unmount = 1 on the last snapshot (a pad mounted) but %s" % ("no NOTE players record in the log" if not notes else "the last NOTE (line %d) has n = 0" % (notes[-1]["i"] + 1)))
            (fails if idle else held).append(w)
    # steps d1 and d2 (rev 5): the mouse's cycles in the records, each with its two NOTEs in the code's place (13.2)
    cyc, mdevs = mouse_cycles(L, rec)
    facts = {"mouse_enums": mdevs, "mouse_cycles": len(cyc), "cycles": cyc, "notes": notes, "phases": mouse_phases(L, S, a or {})}
    for k, c in enumerate(cyc):
        lo = c["prev"] if c["prev"] is not None else -1
        m0 = any(lo < nt["i"] < c["gone"] and nt["m"] == 0 for nt in notes)
        m1 = any(c["gone"] < nt["i"] < c["dev"] and nt["m"] == 1 for nt in notes)
        if not (m0 and m1):
            w = ("NOTE-M", "the mouse's cycle %d (gone at log line %d, dev again at line %d) without %s (13.2: a NOTE at each change of the tuple, the unmount's before the gone record, the mount's "
                 "before the dev record)" % (k + 1, c["gone"] + 1, c["dev"] + 1, " and ".join(x for x, ok_ in (("an m = 0 NOTE between its previous dev record and its gone record", m0),
                                                                                                         ("an m = 1 NOTE between the gone record and the dev record", m1)) if not ok_)))
            (fails if idle else held).append(w)
            break
    if full:
        x = full[-1]["px"]
        info.append("INFORMATION: px_defer %d px_flush %d on the last snapshot (13.2: expected 0 with one pad; a non-zero value is information, never a FAIL by itself)" % (x["defer"], x["flush"]))
    info.append("INFORMATION: %d NOTE players record(s): %s" % (len(notes), "; ".join("n=%d m=%d d0=%d" % (nt["n"], nt["m"], nt["d0"]) for nt in notes[:12])))
    return fails, held, info, facts


def read_boot5(path, a):
    L = R.lines_of(path)
    cut = S4._CUR["cut"]
    b1 = [l for l in L if l.startswith("=== Aminds IMAGE")]
    if len(b1) == 1:
        m = R.BANNER.match(b1[0].strip())
        if m and " usb-pad2=on" not in m.group(2):
            return R.verdict("INVALID", "WRONG-IMAGE", "the banner lacks ' usb-pad2=on' (the wrong image: R0577's or another; 13.4 (vii))"), [], {}, []
    ans = a.get("ans", {})
    a4 = dict(a)
    a4["ans"] = {"q1": ans.get("q1"), "q2": ans.get("q2"), "q3": ans.get("q3"), "q4": ans.get("q4"), "q5": ans.get("q5"), "q6": ans.get("q6"), "q7": None, "q8": None, "q9": ans.get("q10")}
    v, rows, hk4, info = S4.read_boot4(path, a4)
    hk = {}
    if v["st"] == "INVALID" and v["cause"] in ("REBOOTED", "CAPTURE-LATE", "WRONG-IMAGE", "WRONG-DISKETTE", "NO-USB-BOOT"):
        return v, rows, hk, info
    L = R.lines_of(path)
    cut = S4._CUR["cut"]
    S = S4.parse_px(R.parse_status(L))
    fails, held, info5, facts = r0578_rows(L, S, cut, a)
    info += info5
    ph = facts["phases"]
    rows.append("MOUSE %d cycle(s) in the records (a gone record, then the mouse's dev record again: %s); by the status snapshot: d1 (the Workbench, %s) %s, d2 (the game, %s) %s"
                % (facts["mouse_cycles"], ", ".join("lines %d-%d" % (c["gone"] + 1, c["dev"] + 1) for c in facts["cycles"]) or "none",
                   ph["w1"] if ph else "-", ph["d1"] if ph else "not read", ph["w2"] if ph else "-", ph["d2"] if ph else "not read"))
    if ph and ph["demo"]:
        info.append("INFORMATION: %d cycle(s) of the mouse outside d1 and d2 (before the Workbench's reset: not a step of the sheet; never a condition)" % ph["demo"])
    for c, w in held:
        rows.append("NOT-JUDGED %s (LOG-NOT-DRAINED): %s" % (c, w))
    for c, w in fails:
        rows.append("FAIL-ROW %s: %s" % (c, w))
    # the hypotheses (SPEC 11, HP1-HP5)
    hk["HP1"] = ("REFUTED", "rule L violated (FAIL L)") if (v["st"] == "FAIL" and v["cause"] == "RULE-L") else ("CONFIRMED", "R0574's rule L row holds on the log") if v["st"] != "INVALID" else ("NOT-REACHED", "the boot is INVALID")
    p2 = any(c in ("P2-SPURIOUS", "RANK-LOST") for c, _ in fails)
    hk["HP2"] = ("REFUTED", "; ".join(w for c, w in fails if c in ("P2-SPURIOUS", "RANK-LOST"))) if p2 or ans.get("q6") == NO or ans.get("q2") == NO else \
        ("CONFIRMED", "one pad ranked (n <= 1 in every NOTE), no player-2 counter moved, his q2 and q6 si") if ans.get("q6") == YES and ans.get("q2") == YES else ("NOT-REACHED", "-")
    hk["HP3"] = ("REFUTED", "a NOTE with n >= 2 or a player-2 counter") if any(c == "P2-SPURIOUS" for c, _ in fails) else \
        ("CONFIRMED", "%d NOTE players record(s), n <= 1 in each, with the receiver on the bus (and replugged: step f)" % len(facts["notes"])) if facts["notes"] else ("NOT-REACHED", "no NOTE players record")
    hk4q = ("q7", "q8", "q9", "q11", "q12")
    two = facts["mouse_cycles"] >= 2 and ph is not None and ph["d1"] >= 1 and ph["d2"] >= 1
    hk["HP4"] = ("REFUTED", "his q7, q8, q9, q11 or q12 no, or NOTE-M / RANK-LOST") if (any(ans.get(k) == NO for k in hk4q) or any(c in ("NOTE-M", "RANK-LOST") for c, _ in fails)) else \
        ("CONFIRMED", "the mouse unplugged and replugged in the Workbench and in the game (%d cycles in the records), the pad replugged, his q7, q8, q9, q11, q12 si" % facts["mouse_cycles"]) \
        if two and all(ans.get(k) == YES for k in hk4q) else ("NOT-REACHED", "step d1, d2 or e not read")
    hk["HP5"] = ("NOT-REACHED", "two real pads: not on the board (his D5 b), R-USB-TWOPAD-REAL")
    for k, x in hk4.items():
        info.append("INFORMATION: R0576's %s %s %s" % (k, x[0], x[1]))
    # ---- the verdict (the order of the docstring)
    if fails:
        return R.verdict("FAIL", fails[0][0], fails[0][1]), rows, hk, info
    if v["st"] == "FAIL" and not v["cause"].startswith("ANSWER-"):
        return R.verdict("FAIL", RENAME.get(v["cause"], v["cause"]), ("%s: " % v["cause"] if v["cause"] in RENAME else "") + v["why"]), rows, hk, info
    if v["st"] == "INVALID":
        return v, rows, hk, info
    if facts["mouse_cycles"] < 2:
        return R.verdict("INVALID", "MOUSE-NOT-REPLUGGED", "%d cycle(s) of the mouse in the records (a gone record, then its dev record again; %d dev record(s) of the mouse): steps d1 and d2 "
                         "(unplug the mouse and replug it, in the Workbench and in the game) are two" % (facts["mouse_cycles"], facts["mouse_enums"])), rows, hk, info
    if ph is None:
        return R.verdict("INVALID", "MOUSE-D1-MISSING", "the Workbench's and the game's resets were not found (the swaps' rows), so d1 and d2 cannot be placed"), rows, hk, info
    if ph["d1"] < 1:
        return R.verdict("INVALID", "MOUSE-D1-MISSING", "no complete cycle of the mouse between the last status snapshot before the Workbench's reset and the last before the game's (%s; pt_unmount, "
                         "pt_mount): step d1 not done, or done at another time" % ph["w1"]), rows, hk, info
    if ph["d2"] < 1:
        return R.verdict("INVALID", "MOUSE-D2-MISSING", "no complete cycle of the mouse after the game's reset (%s; pt_unmount, pt_mount): step d2 not done, or done at another time" % ph["w2"]), rows, hk, info
    if v["st"] == "FAIL":
        return v, rows, hk, info
    for k, c in MY_ANSWERS:
        if ans.get(k) == NO:
            return R.verdict("FAIL", c, "his %s '%s' = no" % (k, QUESTIONS[int(k[1:]) - 1])), rows, hk, info
    return R.verdict("PASS"), rows, hk, info


def norm(v):
    return S4.norm(v)


def check_answers(ans):
    return ["--q%d must be si or no" % n for n in range(1, NQ + 1) if ans.get("q%d" % n) not in (YES, NO)]


TABLE = """THE VERDICT TABLE (decided before the sitting: specs/usb_two_players.txt 13.3, 13.4, revision 5; docs/gate1/sitting_plan.txt revision 5):
  PASS (the log's rows - R0578's, R0576's and R0574's that still apply - rule L, the mouse's two cycles d1 and d2, and his twelve answers si) ... PASSES: the release goes to its freeze (Gate 5)
  FAIL P2-SPURIOUS (a player-2 frame or a second rank with one pad) ... DOES NOT PASS, and the release returns to Gate 1 before anything else (the plan's "SE L'ATTESA CAMBIA")
  FAIL in another rule (RANK-LOST, NOTE-M, FLUSH-UNPAIRED, DROP, GAP, L, FLOOR, DEAD, TORN-DENSE, R0576's and R0574's named rows) ... DOES NOT PASS: the rule named, a corrective release
  INVALID (the banner without usb-pad2, a wrong sha, no boot start, two image lines, a truncated log, the joystick not plugged before power, the title did not start, step e or f not in the log,
           fewer than two cycles of the mouse (MOUSE-NOT-REPLUGGED), none in the Workbench (MOUSE-D1-MISSING) or none in the game (MOUSE-D2-MISSING),
           the log ended before core 0 printed every record, the receiver dropped during its request) ... NOT a reading: the same boot repeated ONCE
  a no of his (q2-q4, q6-q12) with a healthy log ... FAIL (q7: ANSWER-POINTER-STILL; q8: ANSWER-MOUSE-RETURN; q9 or q11: STRANDED-BY-ANSWER; q12: ANSWER-PAD-AFTER-MOUSE;
           q2, q3, q4, q6, q10: R0574's and R0576's ANSWER rows); q1 or q5 no is INVALID
  INFORMATION, never a FAIL: px_defer, px_flush (a deferral may close without a flush), px_prj, px_or, px_dt_max, px_mfull, a last line cut by the power-off (dropped)"""


def run(path, a, out=print):
    v, rows, hk, info = read_boot5(path, a)
    for r in rows:
        out("  " + r)
    for i in info:
        out("  " + i)
    out("HYPOTHESES")
    for k in ["HP%d" % n for n in range(1, 6)]:
        s, w = hk.get(k, ("NOT-REACHED", "the boot was not read"))
        out("  %s %-11s %s" % (k, s, w))
    out("S5 VERDICT %s%s" % (v["st"], "" if v["st"] == "PASS" else " (%s: %s)" % (v["cause"], v["why"])))
    return v, {"PASS": 0, "FAIL": 1, "INVALID": 3}[v["st"]]


def main(argv):
    if argv[:1] == ["--selftest"]:
        sys.path.insert(0, HERE)
        import inject_s5
        return inject_s5.main(["--quick"])
    import argparse

    class P(argparse.ArgumentParser):
        def error(self, m):
            sys.stderr.write("usage error: %s\n" % m)
            sys.exit(4)
    ap = P()
    ap.add_argument("--f", required=True)
    ap.add_argument("--name", default=NAME)
    ap.add_argument("--df0", required=True)
    ap.add_argument("--wb-disk", required=True)
    ap.add_argument("--game-disk", required=True)
    ap.add_argument("--img"); ap.add_argument("--cfg")
    for n in range(1, NQ + 1):
        ap.add_argument("--q%d" % n)
    ns = ap.parse_args(argv)
    ans = {"q%d" % n: norm(getattr(ns, "q%d" % n)) for n in range(1, NQ + 1)}
    e = check_answers(ans)
    if e:
        ap.error("; ".join(e))
    a = {"name": ns.name, "df0": ns.df0, "wb_disk": ns.wb_disk, "game_disk": ns.game_disk, "ans": ans, "img": ns.img, "cfg": ns.cfg}
    try:
        _, code = run(ns.f, a)
    except Unreadable as e:
        print("UNREADABLE: %s" % e)
        return 2
    print(TABLE)
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
