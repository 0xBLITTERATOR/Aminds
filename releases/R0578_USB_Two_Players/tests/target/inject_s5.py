#!/usr/bin/env python3
"""inject_s5.py - THE OWNER'S RULE OF 2026-11-25, R0578's own (specs/usb_two_players.txt revision 4, 13.4; AT-6): every foreseen failure of the sitting S5 that a log can show is INJECTED on the
PC into a good log of S5 and read_s5.py must classify it as the declared cause and no other; the log that must PASS beside them (13.4 (iii-b): a deferral closed by the pad's unplug, with no
flush) is read too. With --write <dir> each case's log is written to <dir>/<nn>_<case>.log and the table to <dir>/s5_injections.txt; the release commits the table alone
(docs/gate3/s5_injections.txt, R0576's precedent: synthetic logs are regenerated, not kept).

THE GOOD LOG IS SYNTHETIC, by the chain of generators the readers already trust (none edited, each loaded by path as a private instance): R0574's generator (inject_s3b.py) builds boot 1 of S3b,
R0576's good4() (inject_s4.py) changes it to S4's sheet (the receiver's real descriptors and PADCLS records, the Competition Pro unplugged and replugged once, the receiver unplugged and replugged,
the " px:" token from a model of core 3's counts). good5() changes S4's sheet to S5's: (a) step d, the mouse unplugged and replugged - R0574's own unplug at 195 s and replug at 199 s, which
good4() switched off (its option mouse_nounplug) and which is switched back on here by a wrapper of the private generator's timeline(); (b) the banner (r0578-f, " usb-pad2=on" after
" usb-pad=on"); (c) the " px:" token grows by R0578's three words (" p2on= p2off= p2sw=", TP-7.12, the printer's order after mfull=); (d) the NOTE "players" records core 3 writes at each change
of the tuple (M, p2_on, D0, D1), in the printer's form "[USBH] note t=<ms> what=players n=<n> m=<M> d0=<ws+1> d1=<ws+1> p2=<p2_on>" (usb_boot.c usb0_format_rec; test_tp_assign.c counts the same
text): the mouse's mount (n=0 m=1), the pad's mount (n=1 m=1 d0=4), the pad's unplug and replug (n=0, then n=1), the mouse's unplug and replug (m=0, then m=1). The step order on the board is the
plan's (d before e); the generator's is R0574's (the pad's replug before the mouse's): the reader reads neither order.
Usage: python3 -I -B inject_s5.py [--table] [--quick] [--write <dir>]      exit 0 iff every injection is classified as declared
"""
import importlib.util, os, re, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import read_s5 as R5

ROOT = R5.ROOT


def _load(name, rel):
    sp = importlib.util.spec_from_file_location(name, os.path.join(ROOT, rel))
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


I4 = _load("inject_s4_for_r0578", "releases/R0576_USB_Other_Pads/tests/target/inject_s4.py")   # R0576's generator (a private instance; it loads R0574's as its own)
_orig_timeline = I4.I.timeline


def _timeline_s5(boot, o):
    """R0574's timeline with S5's step d: good4() sets mouse_nounplug; s5_mouse takes it off again (R0574's own unplug at 195 s and replug at 199 s)"""
    o = dict(o)
    if o.pop("s5_mouse", False):
        o.pop("mouse_nounplug", None)
    return _orig_timeline(boot, o)


I4.I.timeline = _timeline_s5
DF0, WB, GAME = I4.DF0, I4.WB, I4.GAME
YES10 = {"q%d" % n: "si" for n in range(1, 11)}
NOTE = "[USBH] note t=%d what=players n=%d m=%d d0=%d d1=%d p2=%d #%d"
# the NOTE records of a good S5 log: (time s, n, m, d0); the generator's pad is on worker slot 3 (d0 = 4), its mount at 1.5 s, unplug 150 s, replug 156.3 s; the mouse at 0.5 s, 195 s, 199 s
NOTES_GOOD = [(0.51, 0, 1, 0), (1.51, 1, 1, 4), (150.0, 0, 1, 0), (156.31, 1, 1, 4), (195.0, 1, 0, 4), (199.11, 1, 1, 4)]


def p2_edit(L, p2=(), absent=False):
    """the three R0578 words after mfull= on every ' px:' token; p2 = [(t0, (p2on, p2off, p2sw)), ...] from that status time on"""
    out = []
    for l in L:
        m = R5.R.STATUS.match(l)
        if m and " px: walk=" in l:
            t = int(m.group(1))
            v = (0, 0, 0)
            for t0, vv in p2:
                if t >= t0:
                    v = vv
            if not absent:
                l = re.sub(r"( mfull=\d+)", lambda mm: "%s p2on=%d p2off=%d p2sw=%d" % ((mm.group(1),) + v), l, count=1)
        out.append(l)
    return out


def good5(notes=None, mouse=True, banner=True, p2=(), p2_absent=False, edit=None, final=None, **opt):
    """edit: an edit of the status lines BEFORE R0574's with_resets renumbers the printed t= after the keyboard resets at 40 s and 110 s (good4's own edit= hook; times are the sitting's
    seconds, as R0576's cases use them); p2 is applied there too, for the same reason. final: an edit of the printed log (after the renumbering and the drain)"""
    nl = NOTES_GOOD if notes is None else notes
    extra = list(opt.pop("extra_lines", []))
    for k, x in enumerate(nl):          # x = (time s, n, m, d0[, d1[, p2]])
        t, n, m, d0 = x[:4]
        d1 = x[4] if len(x) > 4 else 0
        np2 = x[5] if len(x) > 5 else 0
        extra.append((t, NOTE % (int(t * 1000), n, m, d0, d1, np2, 400 + k)))
    if mouse:
        opt["s5_mouse"] = True
    def ed(L):
        L = p2_edit(L, p2, p2_absent)
        return edit(L) if edit else L
    L = I4.good4(extra_lines=extra, edit=ed, **opt)
    if banner:
        L = [re.sub(r"^=== Aminds IMAGE: \S+ \[", "=== Aminds IMAGE: %s [" % R5.NAME, l).replace(" usb-pad=on", " usb-pad=on usb-pad2=on") if l.startswith("=== Aminds IMAGE") else l for l in L]
    else:
        L = [re.sub(r"^=== Aminds IMAGE: \S+ \[", "=== Aminds IMAGE: %s [" % R5.NAME, l) if l.startswith("=== Aminds IMAGE") else l for l in L]
    if final:
        L = final(L)
    return L


def classify5(L, ans=None, **kw):
    d = tempfile.mkdtemp(prefix="s5_inj.", dir=os.environ.get("TMPDIR"))
    p = os.path.join(d, R5.LOGNAME)
    open(p, "wb").write(("\n".join(L) + "\n").encode("latin-1"))
    a = {"name": R5.NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": {k: R5.norm(v) for k, v in dict(YES10 if ans is None else ans).items()}, "img": kw.get("img"), "cfg": kw.get("cfg")}
    try:
        v, rows, hk, info = R5.read_boot5(p, a)
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "rows": rows, "hk": {k: x[0] for k, x in hk.items()}, "info": info}


def Q(**kw):
    a = dict(YES10); a.update(kw); return a


def st_edit(fn, t0=0, t1=10 ** 9):
    def ed(L):
        return [I4._st(l, fn, t0, t1) for l in L]
    return ed


R0578_CAUSES = {"P2-SPURIOUS", "PX2-ABSENT", "RANK-LOST", "NOTE-M", "FLUSH-UNPAIRED", "DROP", "GAP", "DEAD"}


def cases():
    C = []

    def case(fid, label, build, **exp):
        C.append((fid, label, build, exp))
    no_mouse_notes = [x for x in NOTES_GOOD if x[0] < 190]
    case("GOOD", "a good log of S5 (his ten answers si): PASS; HP2, HP3, HP4 CONFIRMED", lambda: (good5(), Q()), st="PASS", hk={"HP2": "CONFIRMED", "HP3": "CONFIRMED", "HP4": "CONFIRMED", "HP5": "NOT-REACHED"})
    case("DEFER-CLOSED", "13.4 (iii-b)'s log that must PASS: a deferral (px_defer 1) opened at the pad's unplug and closed by it, with no flush (px_flush 0): PASS, px_defer INFORMATION",
         lambda: (good5(edit=I4.pxw("defer", 1, 150)), Q()), st="PASS", info=["px_defer 1 px_flush 0"])
    case("P2-SPURIOUS", "px_p2on 1 from t=100 (a DEV_STATUS 0x0B sent with one pad): FAIL P2-SPURIOUS", lambda: (good5(p2=[(100, (1, 0, 0))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "px_p2sw 1 from t=120 (a player-2 word sent): FAIL P2-SPURIOUS", lambda: (good5(p2=[(120, (0, 0, 1))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "px_p2off 1 from t=160 (a 0x0A with no player 2 ever): FAIL P2-SPURIOUS", lambda: (good5(p2=[(160, (0, 1, 0))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "a NOTE n=2 d1=3 (the receiver ranked as a second device) at 208.5 s: FAIL P2-SPURIOUS (and HP3 REFUTED)",
         lambda: (good5(notes=NOTES_GOOD + [(208.5, 2, 1, 4, 3, 0)]), Q()), st="FAIL", cause="P2-SPURIOUS", hk={"HP3": "REFUTED"})
    case("RANK-LOST", "a NOTE n=0 at 120 s while the pad is mounted (no gone record of its slot): FAIL RANK-LOST",
         lambda: (good5(notes=sorted(NOTES_GOOD + [(120.0, 0, 1, 0)])), Q()), st="FAIL", cause="RANK-LOST")
    case("RANK-LOST", "the pad replugged and mounted (px_mount - px_unmount = 1) but every later NOTE says n = 0: FAIL RANK-LOST",
         lambda: (good5(notes=[(0.51, 0, 1, 0), (1.51, 1, 1, 4), (150.0, 0, 1, 0), (195.0, 0, 0, 0), (199.11, 0, 1, 0)]), Q()), st="FAIL", cause="RANK-LOST")
    case("NOTE-M", "the mouse unplugged and replugged but no NOTE m=0 / m=1 (the tuple's change not written): FAIL NOTE-M",
         lambda: (good5(notes=no_mouse_notes), Q()), st="FAIL", cause="NOTE-M")
    case("FLUSH-UNPAIRED", "px_flush 1 > px_defer 0 from t=100 (a flush that no deferral opened): FAIL FLUSH-UNPAIRED (R0576's IPX5 too, reported after)",
         lambda: (good5(edit=I4.pxw("flush", 1, 100)), Q()), st="FAIL", cause="FLUSH-UNPAIRED")
    case("DROP", "pd_drop 1 from t=100: FAIL DROP", lambda: (good5(edit=st_edit(lambda x: re.sub(r"( pd: rep=\d+ chg=\d+ lost=\d+) drop=0", r"\1 drop=1", x, count=1), 100)), Q()), st="FAIL", cause="DROP")
    case("DROP", "pd_lost 1 from t=120: FAIL DROP", lambda: (good5(edit=st_edit(lambda x: re.sub(r"( pd: rep=\d+ chg=\d+) lost=0", r"\1 lost=1", x, count=1), 120)), Q()), st="FAIL", cause="DROP")
    case("GAP", "kbd_seq_gaps 1 (a SEQ gap on the wire): FAIL GAP", lambda: (good5(seq_gaps=1), Q()), st="FAIL", cause="GAP")
    case("L", "rule L: a window before the menu with lead_min_us -5001: FAIL L (R0574's RULE-L)", lambda: (good5(lead={20: -5001}), Q()), st="FAIL", cause="L", hk={"HP1": "REFUTED"})
    case("L-EDGE", "rule L: lead_min_us exactly -5000: PASS", lambda: (good5(lead={20: -5000}), Q()), st="PASS")
    case("L", "rule L: a window throttled before the menu: FAIL L", lambda: (good5(thr={25: 0x50005}), Q()), st="FAIL", cause="L")
    case("FLOOR", "the mouse's floor and repeat frozen from t=60 while it is mounted: FAIL FLOOR (R0574's IP7b/IP8)", lambda: (good5(floor_freeze_from=60, stat_freeze_from=60), Q()), st="FAIL", cause="FLOOR")
    case("DEAD", "a '[USBH] dead' record at 170 s: FAIL DEAD", lambda: (good5(extra_lines=[(170.0, "[USBH] dead t=170000 why=xhc st=0x00000004 #450")]), Q()), st="FAIL", cause="DEAD")
    case("DEAD", "a FATAL line after the last status line: FAIL DEAD", lambda: (good5(final=lambda L: L + ["[R0449 KS] FATAL: guest halted"]), Q()), st="FAIL", cause="DEAD")
    case("TORN", "the snapshot torn on the last status line: FAIL TORN-DENSE (R-S3B-READER-TORN's rule (c))", lambda: (good5(torn={230: 1}), Q()), st="FAIL", cause="TORN-DENSE")
    case("PX2-ABSENT", "the ' px:' token without p2on= p2off= p2sw= (R0577's printer): FAIL PX2-ABSENT", lambda: (good5(p2_absent=True), Q()), st="FAIL", cause="PX2-ABSENT")
    case("INVALID", "the banner without ' usb-pad2=on' (R0577's image booted): INVALID WRONG-IMAGE", lambda: (good5(banner=False), Q()), st="INVALID", cause="WRONG-IMAGE")
    case("INVALID", "no '[USBH] boot start=' line: INVALID NO-USB-BOOT", lambda: (good5(final=lambda L: [l for l in L if not l.startswith("[USBH] boot start=")]), Q()), st="INVALID", cause="NO-USB-BOOT")
    case("INVALID", "two image lines (the board restarted): INVALID REBOOTED", lambda: (good5(final=lambda L: L[:40] + [x for x in L if x.startswith("=== Aminds IMAGE")] + L[40:]), Q()),
         st="INVALID", cause="REBOOTED")
    case("INVALID", "a wrong kernel file (its sha256 is not the delivered image's): INVALID WRONG-SHA", lambda: (good5(), Q()), st="INVALID", cause="WRONG-SHA", img=True)
    case("INVALID", "his q1 no (the joystick plugged after power): INVALID NOT-COLD", lambda: (good5(), Q(q1="no")), st="INVALID", cause="NOT-COLD")
    case("INVALID", "his q5 no (the title did not start): INVALID", lambda: (good5(), Q(q5="no")), st="INVALID")
    case("INVALID", "step d not in the log (the mouse never unplugged; no mouse NOTEs): INVALID MOUSE-NOT-REPLUGGED", lambda: (good5(mouse=False, notes=no_mouse_notes), Q()),
         st="INVALID", cause="MOUSE-NOT-REPLUGGED")
    case("INVALID", "step f not in the log (the receiver never replugged): INVALID RECV-NOT-REPLUGGED (S4's)", lambda: (good5(no_recv_replug=1), Q()), st="INVALID", cause="RECV-NOT-REPLUGGED")
    case("ANSWER", "his q7 no (without the mouse the joystick stopped, or the pointer stayed): FAIL STRANDED-BY-ANSWER", lambda: (good5(), Q(q7="no")), st="FAIL", cause="STRANDED-BY-ANSWER", hk={"HP4": "REFUTED"})
    case("ANSWER", "his q9 no (a direction stayed pressed after the Competition Pro's unplug): FAIL STRANDED-BY-ANSWER", lambda: (good5(), Q(q9="no")), st="FAIL", cause="STRANDED-BY-ANSWER")
    case("ANSWER", "his q8 no (the pointer did not return): FAIL ANSWER-MOUSE-RETURN", lambda: (good5(), Q(q8="no")), st="FAIL", cause="ANSWER-MOUSE-RETURN")
    case("ANSWER", "his q10 no (the keyboard after the receiver's replug): FAIL (S4's ANSWER-RICEVITORE)", lambda: (good5(), Q(q10="no")), st="FAIL", cause="ANSWER-RICEVITORE")
    case("ANSWER", "his q6 no (the Competition Pro): FAIL (R0574's answer row)", lambda: (good5(), Q(q6="no")), st="FAIL")
    case("ORDER", "a FAIL in the log beats his INVALID answer: P2-SPURIOUS with q1 no: FAIL P2-SPURIOUS", lambda: (good5(p2=[(100, (1, 0, 0))]), Q(q1="no")), st="FAIL", cause="P2-SPURIOUS")
    return C


def run_case(c):
    fid, label, build, exp = c
    L, ans = build()
    kw = {}
    if exp.get("img"):
        d = tempfile.mkdtemp(prefix="s5_img.", dir=os.environ.get("TMPDIR"))
        p = os.path.join(d, "kernel8-r0578-f.img"); open(p, "wb").write(b"not the delivered image")
        kw["img"] = p
    try:
        r = classify5(L, ans, **kw)
    finally:
        if kw.get("img"):
            os.unlink(kw["img"]); os.rmdir(os.path.dirname(kw["img"]))
    ok = r["st"] == exp["st"]
    if ok and "cause" in exp:
        ok = r["cause"] == exp["cause"]
    for k, v in exp.get("hk", {}).items():
        ok = ok and r["hk"].get(k) == v
    for s in exp.get("info", []):
        ok = ok and any(s in x for x in r["info"])
    if ok and exp["st"] == "PASS":
        ok = not (r["causes"] & R0578_CAUSES)
    return L, r, ok


def real_format():
    """the R0578 rows on the REAL printer's lines: logs/r0577_s3_f2.log (R0577's boot 1, the pair image: the same printer as r0578-f less R0578's words) with the banner and the three px words
    added as R0578's printer writes them, and no NOTE record: none of R0578's FAIL rows may fire on it but ONE, declared: the end-of-log RANK-LOST "no NOTE players record in the log" (the
    pad is mounted at the end and R0577's printer writes no NOTE players; on R0578's image that absence IS the defect the row names). Its purpose: the PX2 regex and the rows' parsers read
    the real printer's lines (a PX2-ABSENT or a P2-SPURIOUS here would be a reader defect)"""
    p = os.path.join(ROOT, "logs", "r0577_s3_f2.log")
    if not os.path.isfile(p):
        p = "/home/francesco/projects/Aminds/logs/r0577_s3_f2.log"
    if not os.path.isfile(p):
        return None
    L = open(p, "rb").read().decode("latin-1").replace("\r", "").replace("\x00", "").split("\n")
    L = [re.sub(r"^=== Aminds IMAGE: \S+ \[", "=== Aminds IMAGE: %s [" % R5.NAME, l).replace(" usb-pad=on", " usb-pad=on usb-pad2=on") if l.startswith("=== Aminds IMAGE") else l for l in L]
    L = p2_edit(L)
    a = {"name": R5.NAME, "df0": "Wb13_1.adf", "wb_disk": "Wb13_mio.adf", "game_disk": "XENON.ADF", "ans": {k: R5.norm(v) for k, v in YES10.items()}}
    d = tempfile.mkdtemp(prefix="s5_real.", dir=os.environ.get("TMPDIR"))
    q = os.path.join(d, R5.LOGNAME)
    open(q, "wb").write(("\n".join(L)).encode("latin-1"))
    try:
        v, rows, hk, info = R5.read_boot5(q, a)
    finally:
        os.unlink(q); os.rmdir(d)
    mine = [r for r in rows if r.startswith("FAIL-ROW ") and r.split()[1].rstrip(":") in R0578_CAUSES and not (r.startswith("FAIL-ROW RANK-LOST:") and "no NOTE players record in the log" in r)]
    return v, mine, rows


def main(argv):
    quick = "--quick" in argv
    wdir = argv[argv.index("--write") + 1] if "--write" in argv else None
    table, bad = [], 0
    for n, c in enumerate(cases()):
        L, r, ok = run_case(c)
        e = c[3]
        exp_s = e["st"] + (" " + e["cause"] if "cause" in e else "")
        got = r["st"] + ("" if r["st"] == "PASS" else " " + r["cause"])
        table.append((c[0], c[1], exp_s, got, ok, r["why"]))
        bad += not ok
        if wdir:
            os.makedirs(wdir, exist_ok=True)
            open(os.path.join(wdir, "%02d_%s.log" % (n + 1, c[0].lower())), "wb").write(("\n".join(L) + "\n").encode("latin-1"))
    rf = real_format()
    if rf is None:
        table.append(("REAL-FMT", "logs/r0577_s3_f2.log not present: the real-format guard not run", "-", "SKIPPED", True, ""))
    else:
        v, mine, rows = rf
        ok = not mine and v["st"] != "PASS" and any(r.startswith("FAIL-ROW RANK-LOST:") and "no NOTE players record" in r for r in rows)
        table.append(("REAL-FMT", "the R0578 rows on R0577's real boot-1 log (banner and px words as R0578's printer writes them, no NOTE): only the declared RANK-LOST (no NOTE record) fires",
                      "RANK-LOST (no NOTE) only", "%s %s; R0578 rows: %s" % (v["st"], v["cause"], mine[:2] or "none"), ok, ""))
        bad += not ok
    ca = [R5.check_answers({k: R5.norm(v) for k, v in Q(q5="na").items()}), R5.check_answers({k: R5.norm(v) for k, v in YES10.items()}), R5.check_answers({k: R5.norm(v) for k, v in Q(q10=None).items()})]
    ok3 = len(ca[0]) == 1 and ca[1] == [] and len(ca[2]) == 1
    table.append(("NA", "check_answers: no question accepts na; a missing answer is a usage error", "na rejected", "ok" if ok3 else "WRONG %r" % ca, ok3, ""))
    bad += not ok3
    plan = open(os.path.join(ROOT, "releases/R0578_USB_Two_Players/docs/gate1/sitting_plan.txt"), encoding="utf-8").read()
    qok = all(('"%s"' % q) in plan for q in R5.QUESTIONS)
    table.append(("QTEXT", "the ten questions of the reader equal the plan's sentences (docs/gate1/sitting_plan.txt), all in the positive form", "equal", "equal" if qok else "DIFFERENT", qok, ""))
    bad += not qok
    if "--table" in argv or wdir:
        out = ["%-15s %-150s %-34s %-34s %s" % ("ROW", "INJECTION (one edit of a good S5 log)", "DECLARED", "THE READER SAYS", "OK")]
        for fid, label, e, g, ok, why in table:
            out.append("%-15s %-150s %-34s %-34s %s" % (fid, label[:150], e[:34], g[:34], "ok" if ok else "*** WRONG: " + why[:90]))
        print("\n".join(out))
        if wdir:
            open(os.path.join(wdir, "s5_injections.txt"), "w").write("\n".join(out) + "\ninject_s5: %d rows, %d classified as declared, %d wrong\n" % (len(table), len(table) - bad, bad))
    print("inject_s5: %d rows, %d classified as declared, %d wrong" % (len(table), len(table) - sum(1 for t in table if not t[4]), sum(1 for t in table if not t[4])))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
