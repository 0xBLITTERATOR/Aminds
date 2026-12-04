#!/usr/bin/env python3
"""inject_s5.py - THE OWNER'S RULE OF 2026-11-25, R0578's own (specs/usb_two_players.txt revision 5, 13.4; AT-6): every foreseen failure of the sitting S5 that a log can show is INJECTED on the
PC into a good log of S5 and read_s5.py must classify it as the declared cause and no other; the logs that must PASS beside them (13.4 (iii-b): a deferral closed by the pad's unplug, with no
flush; rev 5: the real drain, the d1 records printed after the game's reset line, a third unplug outside d1 and d2) are read too. With --write <dir> each case's log is written to
<dir>/<nn>_<case>.log and the table to <dir>/s5_injections.txt; the release commits the table alone (docs/gate3/s5_injections.txt, R0576's precedent: synthetic logs are regenerated, not kept).

THE GOOD LOG IS SYNTHETIC, by the chain of generators the readers already trust (none edited, each loaded by path as a private instance): R0574's generator (inject_s3b.py) builds boot 1 of S3b,
R0576's good4() (inject_s4.py) changes it to S4's sheet (the receiver's real descriptors and PADCLS records, the Competition Pro unplugged and replugged once, the receiver unplugged and replugged,
the " px:" token from a model of core 3's counts). good5() changes S4's sheet to S5's, revision 5:
  (a) THE MOUSE'S CYCLES (rev 5, his G3-Q answer c): R0574's own unplug at 195 s stays off (good4's mouse_nounplug) and the wrapper of the private generator's timeline() adds each cycle of
      `cycles` [(unplug s, replug s), ...] - the records R0574 prints for its own unplug (port disconnect, gone; port connect, hid, dev) plus the mouse's if record, the counters pt_unmount and
      pt_mount (pt_mount 0.1 s after the dev record, as R0574's), and the mouse's floor and repeat paused while it is out (R0574's floor_pause / stat_pause). The good sitting's cycles:
      d1 = (75, 79) in the Workbench (after b's mouse moves at 46-72 s, before F12 at 80 s; the Workbench's reset at 40 s, the game's at 110 s) and d2 = (128, 132) in the game (the pad playing
      at 115-145 s, before e's unplug at 150 s): the sheet's order a, b, d1, c, d2, e, f;
  (b) the banner (r0578-f, " usb-pad2=on" after " usb-pad=on"); (c) the " px:" token grows by R0578's three words (" p2on= p2off= p2sw=", TP-7.12, the printer's order after mfull=);
  (d) THE NOTE "players" RECORDS in the printer's form "[USBH] note t=<ms> what=players n=<n> m=<M> d0=<ws+1> d1=<ws+1> p2=<p2_on>" (usb_boot.c usb0_format_rec) IN THE CODE'S PLACE (rev 5,
      13.2): a mount's NOTE immediately BEFORE the device's dev record, an unmount's NOTE immediately BEFORE its gone record, in the same millisecond (usb_enum.c:1183 before :1199, :652 before :663;
      the transcript of T-ASSIGN's note_m printed by TP_TX=1 shows exactly this order). Rev 4's generator put them AFTER the records (a test-authoring defect found at G3-Q: the reader it fed
      read the same wrong order, see read_s5.py). Labels: m0 (the mouse's first mount), p0 (the pad's first mount), c<k>u / c<k>r (cycle k's unplug / replug), pu / pr (step e's pad unplug /
      replug); `notes` = {"drop": {labels}, "set": {label: (n, m, d0, d1, p2)}, "extra": [(t s, n, m, d0, d1, p2), ...] placed by time, "after": True (every NOTE after its record: the
      wrong order, for the one row that shows what the reader then says)}.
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
DF0, WB, GAME = I4.DF0, I4.WB, I4.GAME
NQ = 12
YES12 = {"q%d" % n: "si" for n in range(1, NQ + 1)}
NOTE = "[USBH] note t=%d what=players n=%d m=%d d0=%d d1=%d p2=%d #%d"
CYCLES_GOOD = ((75.0, 79.0), (128.0, 132.0))                  # d1 in the Workbench, d2 in the game (the docstring's (a))
PAD_MOUNT, PAD_UNPLUG, PAD_REPLUG = 1.26, 150.0, 156.0        # R0574's timeline: cpro(1.26), the unplug at 150 s, cpro(156.0) on hub port 0.2 (R0576 removed the 185 s unplug)
MOUSE_DEV = "[USBH] dev t=%d slot=1 id=2 addr=2 speed=ls root=1 route=0x00001 parent=0.1 vid=0x046d pid=0xc05a bcd=0x0200 cls=0/0/0 mps0=8 cfg=1 len=34 #%d"   # R0574's mouse


def _pad_at(t):
    return PAD_MOUNT <= t < PAD_UNPLUG or t >= PAD_REPLUG


def _mouse_at(t, cyc):
    return not any(u <= t < (r if r is not None else 10 ** 9) for u, r in cyc)


def _timeline_s5(boot, o):
    """R0574's timeline with S5's mouse cycles and NOTE records (the docstring's (a), (d))"""
    o = dict(o)
    cyc = tuple(o.pop("s5_cycles", ()))
    ns = o.pop("s5_notes", None) or {}
    o["mouse_nounplug"] = True                                   # R0574's own cycle at 195/199 s off: S5's cycles are added here
    pauses = [(u, (r + 0.2) if r is not None else 10 ** 6) for u, r in cyc]
    o["floor_pause"] = list(o.get("floor_pause", [])) + pauses
    o["stat_pause"] = list(o.get("stat_pause", [])) + pauses
    m, lines, end = _orig_timeline(boot, o)
    for k, (u, r) in enumerate(cyc):
        us = int(u * 1000)
        lines += [(u, "[USBH] port t=%d hub=0.1 ev=disconnect speed=- st=0x0100 ch=0x0001 #%d" % (us, 500 + 10 * k)),
                  (u, "[USBH] gone t=%d slot=1 reason=detach xfer=9000 #%d" % (us, 502 + 10 * k))]
        m.add(u, "c", pt_unmount=1)
        if r is not None:
            rs = int(r * 1000)
            lines += [(r - 0.2, "[USBH] port t=%d hub=0.1 ev=connect speed=- st=0x0301 ch=0x0001 #%d" % (rs - 200, 503 + 10 * k)),
                      (r, "[USBH] hid t=%d slot=1 if=0 rdlen=52 rdsum=0x00000a20 #%d" % (rs, 504 + 10 * k)),
                      (r, MOUSE_DEV % (rs, 506 + 10 * k)),
                      (r, "[USBH] if t=%d slot=1 if=0 cls=3/1/2 ep=0x81 mps=4 bint=10 ival=10 ring=A ce=1 #%d" % (rs, 507 + 10 * k))]
            m.add(r + 0.1, "c", pt_mount=1, pt_prot_ok=1)
    # the NOTE records in the code's place (the docstring's (d))
    want = [("m0", 0.513, "[USBH] dev t=513 slot=1 "), ("p0", PAD_MOUNT, "[USBH] dev t=%d slot=3 " % int(PAD_MOUNT * 1000)),
            ("pu", PAD_UNPLUG, "[USBH] gone t=%d slot=3 " % int(PAD_UNPLUG * 1000)), ("pr", PAD_REPLUG, "[USBH] dev t=%d slot=3 " % int(PAD_REPLUG * 1000))]
    for k, (u, r) in enumerate(cyc):
        want.append(("c%du" % (k + 1), u, "[USBH] gone t=%d slot=1 " % int(u * 1000)))
        if r is not None:
            want.append(("c%dr" % (k + 1), r, "[USBH] dev t=%d slot=1 " % int(r * 1000)))
    for n_, (lab, t, anchor) in enumerate(want):
        if lab in ns.get("drop", ()):
            continue
        # the tuple at the NOTE: the state just AFTER the event (the NOTE is written at the exit of the reconcile that the mount or unmount called)
        if lab == "m0":
            pad, mouse = False, True                             # the mouse mounts at 0.5 s, before the pad (1.26 s)
        elif lab in ("p0", "pr"):
            pad, mouse = True, _mouse_at(t, cyc)
        elif lab == "pu":
            pad, mouse = False, _mouse_at(t, cyc)
        else:
            pad, mouse = _pad_at(t), lab.endswith("r")           # c<k>u: the mouse out; c<k>r: the mouse in
        v = ns.get("set", {}).get(lab, (1 if pad else 0, 1 if mouse else 0, 4 if pad else 0, 0, 0))
        idx = [i for i, x in enumerate(lines) if x[1].startswith(anchor)]
        if not idx:
            continue                                             # its record is not in this log (an option removed it)
        text = NOTE % ((int(round(t * 1000)),) + tuple(v) + (400 + n_,))
        i = idx[0]
        lines.insert(i + 1 if ns.get("after") else i, (lines[i][0], text))
    for k, x in enumerate(ns.get("extra", ())):
        t, n, mm, d0 = x[:4]
        d1 = x[4] if len(x) > 4 else 0
        np2 = x[5] if len(x) > 5 else 0
        lines.append((t, NOTE % (int(t * 1000), n, mm, d0, d1, np2, 450 + k)))
    return m, lines, end


I4.I.timeline = _timeline_s5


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


def good5(cycles=CYCLES_GOOD, notes=None, banner=True, p2=(), p2_absent=False, edit=None, final=None, **opt):
    """edit: an edit of the status lines BEFORE R0574's with_resets renumbers the printed t= after the keyboard resets at 40 s and 110 s (good4's own edit= hook; times are the sitting's
    seconds, as R0576's cases use them); p2 is applied there too, for the same reason. final: an edit of the printed log (after the renumbering and the drain)"""
    opt["s5_cycles"] = cycles
    opt["s5_notes"] = notes
    def ed(L):
        L = p2_edit(L, p2, p2_absent)
        return edit(L) if edit else L
    L = I4.good4(edit=ed, **opt)
    if banner:
        L = [re.sub(r"^=== Aminds IMAGE: \S+ \[", "=== Aminds IMAGE: %s [" % R5.NAME, l).replace(" usb-pad=on", " usb-pad=on usb-pad2=on") if l.startswith("=== Aminds IMAGE") else l for l in L]
    else:
        L = [re.sub(r"^=== Aminds IMAGE: \S+ \[", "=== Aminds IMAGE: %s [" % R5.NAME, l) if l.startswith("=== Aminds IMAGE") else l for l in L]
    if final:
        L = final(L)
    return L


def late_d1():
    """rev 5: d1 just before the game's reset (unplug 104 s, replug 107 s) with an epst batch of core 3 at 106.5 s ahead of its replug records, through the REAL drain (16 records, 512 bytes a
    status line): the mouse's dev record of d1 is PRINTED AFTER the game's reset line. The case asserts that it is (else the row would not show what it claims)"""
    L = good5(cycles=((104.0, 107.0), (128.0, 132.0)), drain=1, end=330, epst=(106.5,))
    rew = [i for i, l in enumerate(L) if l.startswith(R5.R.REWOUND)]
    dv = [i for i, l in enumerate(L) if l.startswith("[USBH] dev t=107000 slot=1 ")]
    assert len(rew) == 2 and dv and dv[0] > rew[1], "late_d1: the d1 dev record is not printed after the game's reset line (rew %r, dev %r)" % (rew, dv)
    return L


def classify5(L, ans=None, **kw):
    d = tempfile.mkdtemp(prefix="s5_inj.", dir=os.environ.get("TMPDIR"))
    p = os.path.join(d, R5.LOGNAME)
    open(p, "wb").write(("\n".join(L) + "\n").encode("latin-1"))
    a = {"name": R5.NAME, "df0": DF0, "wb_disk": WB, "game_disk": GAME, "ans": {k: R5.norm(v) for k, v in dict(YES12 if ans is None else ans).items()}, "img": kw.get("img"), "cfg": kw.get("cfg")}
    try:
        v, rows, hk, info = R5.read_boot5(p, a)
    finally:
        for f in os.listdir(d):
            os.unlink(os.path.join(d, f))
        os.rmdir(d)
    causes = {r.split()[1].rstrip(":") for r in rows if r.startswith("FAIL-ROW ")}
    return {"st": v["st"], "cause": v["cause"], "why": v["why"], "causes": causes, "rows": rows, "hk": {k: x[0] for k, x in hk.items()}, "info": info}


def Q(**kw):
    a = dict(YES12); a.update(kw); return a


def st_edit(fn, t0=0, t1=10 ** 9):
    def ed(L):
        return [I4._st(l, fn, t0, t1) for l in L]
    return ed


R0578_CAUSES = {"P2-SPURIOUS", "PX2-ABSENT", "RANK-LOST", "NOTE-M", "FLUSH-UNPAIRED", "DROP", "GAP", "DEAD"}


def cases():
    C = []

    def case(fid, label, build, **exp):
        C.append((fid, label, build, exp))
    D1, D2 = CYCLES_GOOD
    case("GOOD", "a good log of S5, rev 5 (d1 in the Workbench, d2 in the game; his twelve answers si): PASS; HP2, HP3, HP4 CONFIRMED", lambda: (good5(), Q()), st="PASS",
         hk={"HP2": "CONFIRMED", "HP3": "CONFIRMED", "HP4": "CONFIRMED", "HP5": "NOT-REACHED"}, rows=["MOUSE 2 cycle(s)"])
    case("GOOD-DRAIN", "the good log through core 0's REAL drain (16 records, 512 bytes a status line), two minutes after step f: PASS", lambda: (good5(drain=1, end=330), Q()), st="PASS")
    case("DEFER-CLOSED", "13.4 (iii-b)'s log that must PASS: a deferral (px_defer 1) opened at the pad's unplug and closed by it, with no flush (px_flush 0): PASS, px_defer INFORMATION",
         lambda: (good5(edit=I4.pxw("defer", 1, 150)), Q()), st="PASS", info=["px_defer 1 px_flush 0"])
    case("P2-SPURIOUS", "px_p2on 1 from t=100 (a DEV_STATUS 0x0B sent with one pad): FAIL P2-SPURIOUS", lambda: (good5(p2=[(100, (1, 0, 0))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "px_p2sw 1 from t=120 (a player-2 word sent): FAIL P2-SPURIOUS", lambda: (good5(p2=[(120, (0, 0, 1))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "px_p2off 1 from t=160 (a 0x0A with no player 2 ever): FAIL P2-SPURIOUS", lambda: (good5(p2=[(160, (0, 1, 0))]), Q()), st="FAIL", cause="P2-SPURIOUS")
    case("P2-SPURIOUS", "a NOTE n=2 d1=3 (the receiver ranked as a second device) at 208.5 s: FAIL P2-SPURIOUS (and HP3 REFUTED)",
         lambda: (good5(notes={"extra": [(208.5, 2, 1, 4, 3, 0)]}), Q()), st="FAIL", cause="P2-SPURIOUS", hk={"HP3": "REFUTED"})
    case("RANK-LOST", "a NOTE n=0 at 120 s while the pad is mounted (no gone record of a pad's slot between the NOTEs around it): FAIL RANK-LOST",
         lambda: (good5(notes={"extra": [(120.0, 0, 1, 0)]}), Q()), st="FAIL", cause="RANK-LOST")
    case("RANK-LOST", "the pad replugged and mounted (px_mount - px_unmount = 1) but its NOTE missing: the last NOTE says n = 0: FAIL RANK-LOST",
         lambda: (good5(notes={"drop": {"pr"}}), Q()), st="FAIL", cause="RANK-LOST")
    case("NOTE-M", "rev 5: d1's two NOTEs missing (the mouse unplugged and replugged in the Workbench, the tuple's change not written): FAIL NOTE-M",
         lambda: (good5(notes={"drop": {"c1u", "c1r"}}), Q()), st="FAIL", cause="NOTE-M")
    case("NOTE-M", "rev 5: d2's two NOTEs missing (in the game): FAIL NOTE-M", lambda: (good5(notes={"drop": {"c2u", "c2r"}}), Q()), st="FAIL", cause="NOTE-M")
    case("NOTE-M", "rev 5: only d1's replug NOTE (m=1) missing - a later NOTE carries m=1 again, so only the cycle's own window shows it: FAIL NOTE-M",
         lambda: (good5(notes={"drop": {"c1r"}}), Q()), st="FAIL", cause="NOTE-M")
    case("NOTE-M", "rev 5: only d2's unplug NOTE (m=0) missing: FAIL NOTE-M", lambda: (good5(notes={"drop": {"c2u"}}), Q()), st="FAIL", cause="NOTE-M")
    case("NOTE-ORDER", "rev 5: every NOTE AFTER its gone/dev record (rev 4's generator order, NOT the code's, 13.2): the pad's n=0 NOTE has no gone after it: FAIL RANK-LOST (the reader reads the code's order)",
         lambda: (good5(notes={"after": True}), Q()), st="FAIL", cause="RANK-LOST")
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
    case("INVALID", "his q5 no (the title did not start): INVALID NO-GAME", lambda: (good5(), Q(q5="no")), st="INVALID", cause="NO-GAME")
    case("INVALID", "step f not in the log (the receiver never replugged): INVALID RECV-NOT-REPLUGGED (S4's)", lambda: (good5(no_recv_replug=1), Q()), st="INVALID", cause="RECV-NOT-REPLUGGED")
    # ---- rev 5: the mouse's two cycles (13.4 (xiii)): the step not done, or done at the wrong time
    case("MOUSE", "rev 5: the mouse never unplugged (no cycle; no mouse NOTEs): INVALID MOUSE-NOT-REPLUGGED", lambda: (good5(cycles=()), Q()), st="INVALID", cause="MOUSE-NOT-REPLUGGED")
    case("MOUSE", "rev 5: ONE cycle only, d2 in the game (rev 4's sheet): INVALID MOUSE-NOT-REPLUGGED", lambda: (good5(cycles=(D2,)), Q()), st="INVALID", cause="MOUSE-NOT-REPLUGGED")
    case("MOUSE", "rev 5: ONE cycle only, d1 in the Workbench: INVALID MOUSE-NOT-REPLUGGED", lambda: (good5(cycles=(D1,)), Q()), st="INVALID", cause="MOUSE-NOT-REPLUGGED")
    case("MOUSE", "rev 5: d1 missing - two cycles, both in the game (128 s and 170 s): INVALID MOUSE-D1-MISSING", lambda: (good5(cycles=(D2, (170.0, 174.0))), Q()),
         st="INVALID", cause="MOUSE-D1-MISSING")
    case("MOUSE", "rev 5: d2 missing - two cycles, both in the Workbench's phase (75 s and 92 s): INVALID MOUSE-D2-MISSING", lambda: (good5(cycles=(D1, (92.0, 96.0))), Q()),
         st="INVALID", cause="MOUSE-D2-MISSING")
    case("MOUSE", "rev 5: wrong phase - the first cycle in the demo (15 s, before the Workbench's reset), d2 in the game: INVALID MOUSE-D1-MISSING", lambda: (good5(cycles=((15.0, 19.0), D2)), Q()),
         st="INVALID", cause="MOUSE-D1-MISSING")
    case("MOUSE", "rev 5: wrong phase - unplugged in the Workbench (100 s), replugged in the game (115 s), then d2: the first cycle counts in neither phase: INVALID MOUSE-D1-MISSING",
         lambda: (good5(cycles=((100.0, 115.0), D2)), Q()), st="INVALID", cause="MOUSE-D1-MISSING")
    case("MOUSE-OK", "rev 5: three cycles (one more in the demo at 15 s, then d1 and d2): PASS (a cycle outside d1 and d2 is INFORMATION)", lambda: (good5(cycles=((15.0, 19.0), D1, D2)), Q()),
         st="PASS", info=["outside d1 and d2"])
    case("MOUSE-OK", "rev 5: d1 just before the game's reset, its records printed by the REAL drain AFTER the game's reset line: PASS (the phase is the status counters', not the records' place)",
         lambda: (late_d1(), Q()), st="PASS")
    # ---- his answers (13.3 rev 5: the verdict of each no)
    case("ANSWER", "rev 5: his q7 no (in the Workbench, without the mouse the pointer did not stay still): FAIL ANSWER-POINTER-STILL", lambda: (good5(), Q(q7="no")), st="FAIL", cause="ANSWER-POINTER-STILL",
         hk={"HP4": "REFUTED"})
    case("ANSWER", "rev 5: his q8 no (in the Workbench, the replugged mouse does not move the pointer): FAIL ANSWER-MOUSE-RETURN", lambda: (good5(), Q(q8="no")), st="FAIL", cause="ANSWER-MOUSE-RETURN")
    case("ANSWER", "his q9 no (a direction stayed pressed after the Competition Pro's unplug): FAIL STRANDED-BY-ANSWER", lambda: (good5(), Q(q9="no")), st="FAIL", cause="STRANDED-BY-ANSWER")
    case("ANSWER", "rev 5: his q11 no (in the game, without the mouse the pad stopped, or a direction stayed pressed): FAIL STRANDED-BY-ANSWER", lambda: (good5(), Q(q11="no")), st="FAIL",
         cause="STRANDED-BY-ANSWER", hk={"HP4": "REFUTED"})
    case("ANSWER", "rev 5: his q12 no (in the game, the pad after the mouse's replug): FAIL ANSWER-PAD-AFTER-MOUSE", lambda: (good5(), Q(q12="no")), st="FAIL", cause="ANSWER-PAD-AFTER-MOUSE",
         hk={"HP4": "REFUTED"})
    case("ANSWER", "his q10 no (the keyboard after the receiver's replug): FAIL (S4's ANSWER-RICEVITORE)", lambda: (good5(), Q(q10="no")), st="FAIL", cause="ANSWER-RICEVITORE")
    case("ANSWER", "his q2 no (the pointer in four directions): FAIL ANSWER-DIREZIONI (R0574's row)", lambda: (good5(), Q(q2="no")), st="FAIL", cause="ANSWER-DIREZIONI")
    case("ANSWER", "his q3 no (the left button): FAIL ANSWER-SINISTRO (R0574's row)", lambda: (good5(), Q(q3="no")), st="FAIL", cause="ANSWER-SINISTRO")
    case("ANSWER", "his q4 no (the right button): FAIL ANSWER-DESTRO (R0574's row)", lambda: (good5(), Q(q4="no")), st="FAIL", cause="ANSWER-DESTRO")
    case("ANSWER", "his q6 no (the Competition Pro): FAIL ANSWER-JOYSTICK (R0574's row)", lambda: (good5(), Q(q6="no")), st="FAIL", cause="ANSWER-JOYSTICK")
    # ---- the order of the verdict
    case("ORDER", "a FAIL in the log beats his INVALID answer: P2-SPURIOUS with q1 no: FAIL P2-SPURIOUS", lambda: (good5(p2=[(100, (1, 0, 0))]), Q(q1="no")), st="FAIL", cause="P2-SPURIOUS")
    case("ORDER", "rev 5: a FAIL in the log beats a missing cycle: d2's NOTEs missing and d1 not done: FAIL NOTE-M", lambda: (good5(cycles=(D2,), notes={"drop": {"c1u", "c1r"}}), Q()),
         st="FAIL", cause="NOTE-M")
    case("ORDER", "rev 5: a missing cycle (an INVALID of the step) beats his no: d1 not done and q7 no: INVALID MOUSE-NOT-REPLUGGED", lambda: (good5(cycles=(D2,)), Q(q7="no")),
         st="INVALID", cause="MOUSE-NOT-REPLUGGED")
    return C


def run_case(c):
    fid, label, build, exp = c
    try:
        L, ans = build()
    except AssertionError as e:
        return [], {"st": "BUILD", "cause": "ASSERT", "why": str(e), "causes": set(), "rows": [], "hk": {}, "info": []}, False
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
    for s in exp.get("rows", []):
        ok = ok and any(s in x for x in r["rows"])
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
    a = {"name": R5.NAME, "df0": "Wb13_1.adf", "wb_disk": "Wb13_mio.adf", "game_disk": "XENON.ADF", "ans": {k: R5.norm(v) for k, v in YES12.items()}}
    d = tempfile.mkdtemp(prefix="s5_real.", dir=os.environ.get("TMPDIR"))
    q = os.path.join(d, R5.LOGNAME)
    open(q, "wb").write(("\n".join(L)).encode("latin-1"))
    try:
        v, rows, hk, info = R5.read_boot5(q, a)
    finally:
        os.unlink(q); os.rmdir(d)
    mine = [r for r in rows if r.startswith("FAIL-ROW ") and r.split()[1].rstrip(":") in R0578_CAUSES and not (r.startswith("FAIL-ROW RANK-LOST:") and "no NOTE players record in the log" in r)]
    return v, mine, rows


def sheet_questions():
    """the run sheet's question lines (docs/gate3/run_sheet.txt): '  qN  "<text>"  (...)' -> {N: text}; and its RISPOSTE line"""
    p = os.path.join(ROOT, "releases/R0578_USB_Two_Players/docs/gate3/run_sheet.txt")
    txt = open(p, encoding="utf-8").read()
    qs = {int(m.group(1)): m.group(2) for m in re.finditer(r'(?m)^  q(\d+) +"([^"]+)"', txt)}
    ri = re.search(r'(?m)^RISPOSTE="([^"]*)"$', txt)
    return qs, (ri.group(1) if ri else None)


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
    ca = [R5.check_answers({k: R5.norm(v) for k, v in Q(q5="na").items()}), R5.check_answers({k: R5.norm(v) for k, v in YES12.items()}),
          R5.check_answers({k: R5.norm(v) for k, v in Q(q12=None).items()}), R5.check_answers({k: R5.norm(v) for k, v in Q(q11="na").items()})]
    ok3 = len(ca[0]) == 1 and ca[1] == [] and len(ca[2]) == 1 and len(ca[3]) == 1
    table.append(("NA", "check_answers: no question accepts na (q5, q11); a missing answer (q12) is a usage error; the twelve si accepted", "na rejected", "ok" if ok3 else "WRONG %r" % ca, ok3, ""))
    bad += not ok3
    nq = len(R5.QUESTIONS) == NQ
    table.append(("QCOUNT", "rev 5: the reader asks twelve questions (q1-q10 kept, q11 and q12 new)", "12", "%d" % len(R5.QUESTIONS), nq, ""))
    bad += not nq
    plan = open(os.path.join(ROOT, "releases/R0578_USB_Two_Players/docs/gate1/sitting_plan.txt"), encoding="utf-8").read()
    qok = all(('q%d "%s"' % (k + 1, q)) in plan or ('q%d (d1) "%s"' % (k + 1, q)) in plan or ('q%d (d2) "%s"' % (k + 1, q)) in plan for k, q in enumerate(R5.QUESTIONS))
    table.append(("QTEXT", "the twelve questions of the reader equal the plan's sentences, number by number (docs/gate1/sitting_plan.txt, rev 5), all in the positive form", "equal", "equal" if qok else "DIFFERENT", qok, ""))
    bad += not qok
    sq, ris = sheet_questions()
    sok = sq == {k + 1: q for k, q in enumerate(R5.QUESTIONS)}
    table.append(("QTEXT-SHEET", "rev 5: the run sheet's twelve questions (docs/gate3/run_sheet.txt) equal the reader's, number by number", "equal", "equal" if sok else "DIFFERENT %r" % sorted(set(sq) ^ set(range(1, NQ + 1))), sok, ""))
    bad += not sok
    rok = ris == " ".join("--q%d si" % k for k in range(1, NQ + 1))
    table.append(("RISPOSTE", "rev 5: the run sheet's RISPOSTE line carries --q1 ... --q12, each si", "q1..q12 si", "ok" if rok else "WRONG %r" % ris, rok, ""))
    bad += not rok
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
