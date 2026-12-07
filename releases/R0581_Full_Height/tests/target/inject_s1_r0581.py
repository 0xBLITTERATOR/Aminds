#!/usr/bin/env python3
"""inject_s1_r0581.py - THE OWNER'S RULE 3 (2026-11-25), R0581's own (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci;
Q-2 compila (Recommended)"; specs/full_height.txt revision 3, 7.5, 7.6; R0580's inject_s1_r0580.py shape): every foreseen failure of the sitting S1 that a capture
can show is INJECTED on the PC into a good log, and BOTH readers (read_s1_r0581.py, read_s1b_r0581.py) must classify it as declared and agree to the digit.
Model in force: Opus 5.5. Written at Gate 3, before any capture of an R0581 image exists.

THE GOOD LOG (spec 7.5: "fixtures are real committed captures with the boot line produced by the real geom_print and the status lines edited"): R0580's fixture
builder, imported unedited (releases/R0580_Right_Edge/tests/target/inject_s1_r0580.py, Fixtures.f: the REAL committed capture
releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log, its head and its status lines edited to a good sitting; two [USBH] records;
State of the Art's swap block; the REWOUND line), with: the banner retagged r0581-f; the area line replaced by the line the REAL am_fb_rpi4_geom_print prints for the
form (../host/print_boot_lines_fh.sh, geom_lines_fh.c, built flip with the cut: the F image's build); the Spooky Town leg t = 5..390 (the menu opens after t = 390:
windows to 365 judged, 370..390 information); State of the Art t = 5..240 (the scene's stop at 120, then the two minutes). The base for rule L is R0580's real
capture logs/r0580_s2_f.log, read in place by the readers (its sha256 pinned in them); I-BASEMISSING points them at an absent file and at a copy with one byte changed.
THE STATEMENT every key as expected (spec 7.3) and a note.
THE SITTING S2 (Gate 3 ROUND 2, his "Q-1 (b) alleggerisci ... una seconda seduta lo legge"; docs/gate3/round2_design.txt section 6), the I-S2-* cases, read with
--s2 (opts s2): R0580's no-swap builder (Fixtures.p, imported unedited: the same real head, Spooky Town's status lines only, an optional menu open/close) with
the banner r0581-f2 (R0580's F banner retagged) and the TALL area line, to t = 390; the statement the four health keys and a note. They cover S2's own rows
(the tag both ways, no State of the Art step, a disk change after the leg told not judged, the four keys, S1's keys refused) and every S1 row S2 keeps.

Usage: python3 -I -B inject_s1_r0581.py [--readers DIR] [--quiet]   exit 0 iff every case reads as declared in both readers and they agree to the digit;
       --readers DIR reads read_s1_r0581.py / read_s1b_r0581.py from DIR (mutate_read_s1_r0581.sh)
"""
import importlib.util
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
R0580_INJECT = os.path.join(ROOT, "releases/R0580_Right_Edge/tests/target/inject_s1_r0580.py")
PRINT_LINES = os.path.join(HERE, "..", "host", "print_boot_lines_fh.sh")
BASE_LOG = os.path.join(HERE, "r0580_s2_f.log")   # F-9, his "a: copialo nella release": a byte-identical copy of logs/r0580_s2_f.log
SOTA = "State of the Art (Spaceballs).adf"
GOOD_STMT = {"sota_top_as_told": "yes", "sota_bottom_as_told": "yes", "menu_centred_as_told": "yes", "lastline_notch_wrong": "no", "tearing_seen": "no",
             "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no", "firmware_same": "yes"}
GOOD_STMT_S2 = {"tearing_seen": "no", "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no", "firmware_same": "yes"}   # round 2: the health keys only
S2_END = 390
LEG_END = 390
SOTA_END = 240


def load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def boot_lines():
    r = subprocess.run(["bash", PRINT_LINES], capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("[FAIL] print_boot_lines_fh.sh: %s" % r.stderr[-400:])
    d = {}
    for l in r.stdout.split("\n"):
        if "\t" in l:
            k, v = l.split("\t", 1)
            d[k] = v
    return d


def stmt_text(over=None, drop=(), extra=(), s2=False):
    d = dict(GOOD_STMT_S2 if s2 else GOOD_STMT)
    d.update(over or {})
    return "\n".join(["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]) + "\n"


def verdict_line(lines):
    v = [l for l in lines if l.startswith("VERDICT: ")]
    return v[-1] if len(v) == 1 else "NO-SINGLE-VERDICT (%d)" % len(v)


def cases(X, B, tmp, banner_f):
    T = B["TALL"]
    C = []

    def case(cid, what, build, ev, ec, digits=None, stmt="good", second=False, opts=None):
        C.append((cid, what, build, ev, ec, digits or {}, stmt, second, opts or {}))

    def fx(boot=None, **kw):
        kw.setdefault("leg_end", LEG_END)
        kw.setdefault("sota_end", SOTA_END)
        L = X.f(boot or T, **kw)
        return [l.replace("IMAGE: r0580-f [", "IMAGE: r0581-f [") for l in L]

    def F(**kw):
        return lambda: (fx(**kw), True)

    def FE(fn, **kw):
        return lambda: (fn(fx(**kw)), True)

    def FN(fn, **kw):
        return lambda: (fn(fx(**kw)), False)

    def ins_after(prefix, new):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith(prefix))
            return L[:k + 1] + [new] + L[k + 1:]
        return f

    def retag(new):
        return lambda L: [l.replace("IMAGE: r0581-f [", "IMAGE: %s [" % new) for l in L]

    def boot_sub(a, b):
        return lambda L: [l.replace(a, b) if l.startswith("[R0581] presented area:") else l for l in L]

    def trunc(L):
        L = list(L)
        L[-1] = L[-1][:80]
        return L

    def stopped(code):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=60s"))
            return L[:k] + ["", "*** R0449: the Kickstart stage STOPPED (code %d) - send the whole capture, do not interpret it. Halting. ***" % code]
        return f

    base_bad = os.path.join(tmp, "r0580_s2_f.one-byte-changed.log")
    raw = bytearray(open(BASE_LOG, "rb").read())
    raw[-2] = (raw[-2] + 1) % 256
    open(base_bad, "wb").write(bytes(raw))
    lead = lambda t, v, late=0: {(0, t): {"lead": v, "late": late}}   # noqa: E731

    # the grant (spec 7.5)
    case("I-GOOD", "TALL form, 784 x 572, n=5, rule L held to t=365, statement all as expected", F(), "PASS", "-",
         {"width": "784", "height": "572", "leg_last": "365"})
    case("I-TALL-PADDED", "TALL form, granted width 796, n=5", F(boot=B["TALL-PADDED"]), "REPORTED TALL-PADDED; PASS", "-",
         {"width": "796", "height": "572", "off_x": "6", "off_y": "0"})
    case("I-TALL-PADDED-H", "TALL form, granted height 580, n=5", F(boot=B["TALL-PADDED-H"]), "REPORTED TALL-PADDED; PASS", "-",
         {"height": "580", "off_x": "0", "off_y": "4"})
    case("I-TALL-PADDED-KEYS", "TALL-PADDED and sota_top_as_told no: read, not decisive", F(boot=B["TALL-PADDED-H"]), "REPORTED TALL-PADDED; PASS", "-",
         stmt=stmt_text({"sota_top_as_told": "no", "lastline_notch_wrong": "yes"}))
    case("I-TALL-PADDED-LEAD", "TALL-PADDED and rule L violated at t=10: the reading carried", F(boot=B["TALL-PADDED"], st=lead(10, -6000)),
         "REPORTED TALL-PADDED; FAIL RULE-L", "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", {"t": "10"})
    case("I-TALL-N4", "TALL form with n=4", F(boot=B["TALL-N4"], n=4), "STOP", "TALL-BUT-N4", {"n": "4", "width": "784", "height": "572"})
    case("I-TALL-PADDED-N4", "TALL form, padded, n=4: STOP, not REPORTED (4a before 4b)", F(boot=B["TALL-PADDED-N4"], n=4), "STOP", "TALL-BUT-N4",
         {"n": "4", "width": "796", "height": "580"})
    case("I-TALL-N6", "TALL form with n=6 on one status line", F(st={(0, 50): {"n": 6}}), "STOP", "TALL-BUT-N4", {"n": "6"})
    case("I-FELL-CONFIG", "784 x 512 after 'the 784 x 572 request was granted virt_h=2560, 4 buffers'", F(boot=B["FELL-CONFIG"]), "NOT TALLER",
         "WIDE; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", {"t_virt_h": "2560", "t_nbuf": "4", "form": "WIDE", "why": "TALL-UNDERGRANT"})
    case("I-FELL-REFUSED", "the tall request refused", F(boot=B["FELL-REFUSED"]), "NOT TALLER", "WIDE; TALL-REFUSED; then PASS", {"why": "TALL-REFUSED"})
    case("I-FELL-2800", "granted virt_h=2800 with 4 buffers: no config hint", F(boot=B["FELL-2800"]), "NOT TALLER", "WIDE; TALL-UNDERGRANT; then PASS",
         {"t_virt_h": "2800", "t_nbuf": "4"})
    case("I-TALL-SHORT-H", "granted height=540 with five buffers", F(boot=B["TALL-SHORT-H"]), "NOT TALLER", "WIDE; GEOMETRY; then PASS",
         {"t_height": "540", "t_virt_h": "3000", "t_nbuf": "5", "why": "GEOMETRY"})
    case("I-TALL-N4-SHORT-H", "granted virt_h=2560, 4 buffers, height=540: GEOMETRY, no config hint", F(boot=B["TALL-N4-SHORT-H"]), "NOT TALLER",
         "WIDE; GEOMETRY; then PASS", {"t_height": "540", "t_virt_h": "2560", "t_nbuf": "4"})
    case("I-FELL-MID", "672 x 512 with both causes' digits", F(boot=B["FELL-MID"]), "NOT TALLER",
         "MID; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", {"width": "672", "form": "MID"})
    case("I-FELL-MID-REFUSED", "672 x 512, both requests refused", F(boot=B["FELL-MID-REFUSED"]), "NOT TALLER", "MID; TALL-REFUSED; then PASS")
    case("I-FELL-STD", "640 x 512 with the three causes", F(boot=B["FELL-STD"]), "NOT TALLER", "STD; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS",
         {"width": "640"})
    case("I-FELL-NARROW", "the 512 grant narrower (700)", F(boot=B["FELL-NARROW"]), "NOT TALLER",
         "MID-NARROW; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", {"width": "700"})
    case("I-FELL-STD-NARROW-MID", "the 784 x 512 refused, the 672 grant narrower (660)", F(boot=B["FELL-STD-NARROW-MID"]), "NOT TALLER",
         "STD-NARROW; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", {"width": "660"})
    case("I-TALL-NARROW", "G3 F-2: the tall grant 700 wide (672 x 572): a narrow form", F(boot=B["TALL-NARROW"]), "NOT TALLER", "MID-NARROW-572; NO-TALL-CAUSE; then PASS",
         {"width": "700", "height": "572"})
    case("I-TALL-STD-NARROW", "G3 F-2: the tall grant 660 wide (640 x 572)", F(boot=B["TALL-STD-NARROW"]), "NOT TALLER", "STD-NARROW-572; NO-TALL-CAUSE; then PASS")
    case("I-FELL-KEYS", "NOT TALLER and the height keys no/yes: not decisive", F(boot=B["FELL-CONFIG"]), "NOT TALLER",
         "WIDE; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", stmt=stmt_text({"sota_top_as_told": "no", "sota_bottom_as_told": "no",
                                                                                                   "lastline_notch_wrong": "yes"}))
    case("I-FELL-MENU-NO", "NOT TALLER and menu_centred_as_told no: decisive (the regression boot)", F(boot=B["FELL-CONFIG"]), "NOT TALLER",
         "WIDE; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PARTIAL MENU", stmt=stmt_text({"menu_centred_as_told": "no"}))
    case("I-FELL-LEAD", "NOT TALLER and rule L violated at t=120", F(boot=B["FELL-REFUSED"], st=lead(120, -5100, 70)), "NOT TALLER",
         "WIDE; TALL-REFUSED; then FAIL RULE-L window t=120; base lead=-872 late=51; structure NOT-GIVEN", {"base_lead": "-872", "base_late": "51"})
    case("I-MALFORMED", "a form whose in-force count is not min(5, virt_h // height) (3000 rows, 4 buffers)",
         FE(boot_sub("in force: virt_h=3000, 5 buffers", "in force: virt_h=3000, 4 buffers")), "INVALID", "MALFORMED",
         {"nbuf": "4", "virt_h": "3000", "height": "572"})
    case("I-MALFORMED-512", "the 512 form with 2560 rows and 4 buffers in force", FE(boot_sub("in force: virt_h=2560, 5 buffers", "in force: virt_h=2560, 4 buffers"),
         boot=B["FELL-CONFIG"]), "INVALID", "MALFORMED", {"nbuf": "4", "virt_h": "2560", "height": "512"})
    case("I-FLIPOFF", "every rung short at 640, the 1024-row re-request, in force 0 buffers", F(boot=B["FLIPOFF"]), "STOP", "FLIP-OFF", {"nbuf": "0"})
    case("I-NOLINE", "no boot line", FE(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "INVALID", "BOOT-LINE-MISSING")
    case("I-TWOLINES", "the boot line twice", FE(ins_after("[R0581] presented area:", T)), "INVALID", "BOOT-LINE-TWICE", {"count": "2"})
    case("I-NOHEIGHT", "the boot line without 'height='", FE(boot_sub("granted width=784, height=572, pitch=3136", "granted width=784, pitch=3136")), "INVALID",
         "BOOT-LINE-GRAMMAR")
    case("I-SHORTER-TALL", "the TALL form with granted height 560 (impossible: tall is from the grant)", FE(boot_sub("height=572, pitch", "height=560, pitch")),
         "INVALID", "BOOT-LINE-GRAMMAR", {"height": "560"})
    case("I-RECT-WRONG", "the rectangle's words altered (lines 29..311): the grammar is the ratified text, not the prefix",
         FE(boot_sub("lines 29..312 and 2 black lines", "lines 29..311 and 2 black lines")), "INVALID", "BOOT-LINE-GRAMMAR")
    case("I-PREFIX-ONLY", "the prefix with other words", FE(boot_sub("784 x 572 (", "784 x 572 extra (")), "INVALID", "BOOT-LINE-GRAMMAR")
    case("I-OLDTAG", "'[R0579] presented area: 784 x 512 ...'", FE(lambda L: [("[R0579]" + l[7:]) if l.startswith("[R0581] presented area:") else l for l in L]),
         "INVALID", "WRONG-IMAGE", {"tag": "R0579-line"})
    case("I-OLDTAG-R0580", "'[R0580] presented area:'", FE(lambda L: [("[R0580]" + l[7:]) if l.startswith("[R0581] presented area:") else l for l in L]),
         "INVALID", "WRONG-IMAGE", {"tag": "R0580-line"})
    case("I-P-IMAGE", "banner r0580-p", FE(retag("r0580-p")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-p"})
    case("I-OLD-IMAGE", "banner r0580-f (the shipped image booted by mistake)", FE(retag("r0580-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-f"})
    case("I-NOID", "no identity line", FE(lambda L: [l for l in L if not l.startswith("=== Aminds IMAGE: ")]), "INVALID", "NO-ID")
    case("I-TWOID", "the identity line twice", FE(lambda L: L[:1] + L), "INVALID", "TWO-ID", {"count": "2"})
    case("I-SECOND", "a second invalid capture (--second)", FE(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "STOP",
         "SECOND-INVALID BOOT-LINE-MISSING", second=True)
    case("I-INITFAIL", "the init failure text, no line",
         FE(lambda L: L[:next(i for i, l in enumerate(L) if l.startswith("[R0581] presented area:"))] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."]),
         "STOP", "INIT-FAILED")
    case("I-STAGE-STOPPED", "the stage stopped (code 3) at t=60", FE(stopped(3)), "STOP", "STAGE-STOPPED", {"code": "3"})
    case("I-RINGOVF", "Denise's ring overflow (code 5)", FE(stopped(5)), "STOP", "DENISE-RING", {"code": "5"})
    # the hard faults
    case("I-FATAL", "a FATAL line", FE(ins_after("[R0479] inserted: ", "FATAL cores-stall wait=1234")), "STOP", "FATAL")
    case("I-WARN", "a WARNING line", FE(ins_after("[R0479] inserted: ", "WARNING flip-stall pending=3")), "STOP", "WARNING")
    case("I-THROTTLE", "throttled=0x00050005 at SotA's t=40", F(st={(1, 40): {"thr": 0x50005}}), "STOP", "THROTTLED")
    case("I-THROTTLE-30", "throttled at the leg's t=30 (before t=35): not row 3's; rule L judges throttled from 35 too: PASS", F(st={(0, 30): {"thr": 0x4}}), "PASS", "-")
    case("I-RATIO", "ratio=97 at SotA's t=100", F(st={(1, 100): {"ratio": 97}}), "STOP", "RATIO", {"t": "100"})
    case("I-FSTALL", "fstall=2 on the last status line", F(st={(1, SOTA_END): {"fstall": 2}}), "STOP", "FSTALL")
    case("I-FMIS", "fmis=1 on the last status line", F(st={(1, SOTA_END): {"fmis": 1}}), "STOP", "FMIS")
    case("I-MIX", "mix=3 on the last status line", F(st={(1, SOTA_END): {"mix": 3}}), "STOP", "MIX")
    case("I-TORN", "' flip: torn' at SotA's t=50", F(st={(1, 50): {"flip": "torn"}}), "STOP", "FLIP-TORN")
    case("I-REFUSED", "' flip: refused' at the leg's t=5", F(st={(0, 5): {"flip": "refused"}}), "STOP", "FLIP-REFUSED")
    case("I-FLIP-OFF-STATUS", "' flip: off' at the leg's t=5", F(st={(0, 5): {"flip": "off"}}), "STOP", "FLIP-OFF")
    # rule L
    case("I-LEAD-6000", "lead_min_us -6000 at t=10", F(st=lead(10, -6000, 2)), "FAIL RULE-L", "window t=10; base lead=-1226 late=43; structure NOT-GIVEN",
         {"t": "10", "lead": "-6000", "late": "2", "base_lead": "-1226", "base_late": "43"})
    case("I-LEAD-120", "-5,100 at t=120", F(st=lead(120, -5100, 70)), "FAIL RULE-L", "window t=120; base lead=-872 late=51; structure NOT-GIVEN", {"t": "120"})
    case("I-LEAD-350", "-5,100 at t=350", F(st=lead(350, -5100)), "FAIL RULE-L", "window t=350; base lead=-2507 late=1; structure NOT-GIVEN", {"t": "350"})
    case("I-LEAD-360", "-5,100 at t=360", F(st=lead(360, -5100)), "FAIL RULE-L", "window t=360; base lead=3680 late=0; structure NOT-GIVEN", {"t": "360"})
    case("I-LEAD-365", "-5,100 at t=365 (the leg's last window)", F(st=lead(365, -5100)), "FAIL RULE-L", "window t=365; base lead=3506 late=0; structure NOT-GIVEN")
    case("I-LEAD-366", "-5,100 in the window ending at t=370, after the leg", F(st=lead(370, -5100)), "PASS", "-")
    case("I-LEAD-5001", "-5,001 at t=10 (the threshold)", F(st=lead(10, -5001)), "FAIL RULE-L", "window t=10; base lead=-1226 late=43; structure NOT-GIVEN",
         {"lead": "-5001"})
    case("I-LEAD-5000", "-5,000 at t=10 (the floor holds)", F(st=lead(10, -5000)), "PASS", "-")
    case("I-LEAD-BOTH", "violated at t=10 and t=120: the t=10 one decides", F(st={(0, 10): {"lead": -6000}, (0, 120): {"lead": -7000}}), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", {"t": "10", "lead": "-6000"})
    case("I-DIFFERS", "check_cck_structure.sh DIFFERS and a violated window at t=10", F(st=lead(10, -6000)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure DIFFERS", opts={"cck": "DIFFERS"})
    case("I-SAME", "check_cck_structure.sh SAME and a violated window at t=10", F(st=lead(10, -6000)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure SAME", opts={"cck": "SAME"})
    case("I-RATIO-LEG", "ratio 98 at the leg's t=25 (before t=30: rule L's)", F(st={(0, 25): {"ratio": 98}}), "FAIL RULE-L",
         "window t=25; base lead=3799 late=0; structure NOT-GIVEN", {"ratio": "98"})
    case("I-RATIO-101", "ratio 101 at the leg's t=200 (a recovery)", F(st={(0, 200): {"ratio": 101}}), "FAIL RULE-L",
         "window t=200; base lead=-1264 late=1; structure NOT-GIVEN", {"ratio": "101"})
    case("I-THROTTLE-LEG", "throttled in the leg (t=40): row 3 before rule L", F(st={(0, 40): {"thr": 0x4}}), "STOP", "THROTTLED")
    case("I-LEAD-AFTER-MENU", "-60000 at t=400, after 'menu opened'", F(leg_end=400, st=lead(400, -60000)), "PASS", "-")
    case("I-LEAD-SOTA", "-60000 at SotA's t=60 (after the menu)", F(st={(1, 60): {"lead": -60000}}), "PASS", "-")
    case("I-SHORT-LEG", "the menu opened at t=300", F(menu_at=300), "INVALID", "RULE-L-SHORT", {"leg_last": "300"})
    case("I-SHORT-LEG-360", "the menu opened at t=360", F(menu_at=360), "INVALID", "RULE-L-SHORT", {"leg_last": "360"})
    case("I-SHORT-LEG-365", "the menu opened at t=365: the leg reaches 365", F(menu_at=365), "PASS", "-", {"leg_last": "365"})
    case("I-HOLE-120", "the status line t=120 missing from the leg", FE(lambda L: [l for l in L if not l.startswith("[R0449 KS] t=120s")]), "INVALID",
         "RULE-L-SHORT", {"leg_last": "365"})
    case("I-LEAD-SHORT-AND-BAD", "a violated window AND the leg short", F(menu_at=300, st=lead(100, -5500)), "FAIL RULE-L",
         "window t=100; base lead=1744 late=0; structure NOT-GIVEN")
    case("I-BASEMISSING", "the base capture absent: the violation without a base", F(st=lead(10, -6000)), "FAIL RULE-L", "window t=10; BASE-ABSENT; structure NOT-GIVEN",
         {"t": "10"}, opts={"base": os.path.join(tmp, "absent.log")})
    case("I-BASEMISSING-GOOD", "the base capture absent, rule L held: never a PASS", F(), "BASE-ABSENT", "absent", opts={"base": os.path.join(tmp, "absent.log")})
    case("I-BASE-HASH", "the base with one byte changed, rule L held: never a PASS", F(), "BASE-ABSENT", "sha256-differs", opts={"base": base_bad})
    case("I-BASE-HASH-BAD", "the base with one byte changed and a violation", F(st=lead(120, -5100)), "FAIL RULE-L", "window t=120; BASE-ABSENT; structure NOT-GIVEN",
         opts={"base": base_bad})
    # completeness
    case("I-TRUNC", "the capture ends inside the last status line", FN(trunc), "INVALID", "TRUNCATED")
    case("I-NOTDRAINED", "a [USBH] ring record after the last status line", F(rec_end=True), "INVALID", "LOG-NOT-DRAINED", {"status_after_last_record": "0"})
    case("I-NOTDRAINED-CUT", "the capture ends inside a ring record", FN(lambda L: L + ["[USBH] rdesc t=384057 slot=2 if=1 off=96 len=177 hex=00250119"]),
         "INVALID", "LOG-NOT-DRAINED")
    case("I-ORDER", "another title chosen before State of the Art",
         FE(lambda L: (lambda k: L[:k] + ["[R0479] disk change requested: Wb13_mio.adf"] + L[k:])(next(i for i, l in enumerate(L) if l.startswith("[R0479] disk change requested: ")))),
         "INVALID", "ORDER", {"chosen": "2"})
    case("I-ORDER-WRONG", "the wrong diskette chosen", FE(lambda L: [l.replace(SOTA, "TOKI.ADF") for l in L]), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NORESET", "no Ctrl-Amiga-Amiga after the load", F(order="noreset"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NOLOADED", "no loaded line", F(order="noloaded"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NOINSERTED", "no inserted line", F(order="noinserted"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-BEFORE", "the only reset before the load", F(order="before"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-RESET-IN-EMPTY", "the reset inside the 100 empty fields (R0579 D-17)", F(order="empty"), "PASS", "-")
    case("I-LAST-SCENE", "the log ends at State of the Art's t=100", F(sota_end=100), "INVALID", "LAST-SCENE", {"last_t": "100"})
    case("I-NOTSPOOKY", "the boot diskette is not Spooky Town", FE(lambda L: [re.sub(r"(storage: loaded Wb13_1\.adf .*sha256=)[0-9a-f]{64}", lambda m: m.group(1) + "ab" * 32, l)
                                                                          for l in L]), "INVALID", "NOT-SPOOKY")
    case("I-NOTDRAINED-AND-LEAD", "not drained AND rule L violated: row 1 first", F(rec_end=True, st=lead(10, -6000)), "INVALID", "LOG-NOT-DRAINED")
    case("I-FATAL-AND-LEAD", "a FATAL line AND rule L violated: row 3 before rule L", FE(ins_after("[R0479] inserted: ", "FATAL x"), st=lead(10, -6000)), "STOP", "FATAL")
    case("I-N4-AND-LEAD", "TALL n=4 AND rule L violated: the grant before rule L", F(boot=B["TALL-N4"], n=4, st=lead(10, -6000)), "STOP", "TALL-BUT-N4")
    # the statement
    case("I-NOSTMT", "no statement", F(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-STMT-MISSINGKEY", "firmware_same missing", F(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("firmware_same",)))
    case("I-BADKEY", "a key outside its words (tearing_seen: forse)", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"tearing_seen": "forse"}))
    case("I-BADKEY-NAME", "an unknown key (the dropped wb_borders_as_told)", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("wb_borders_as_told: yes",)))
    case("I-WORDS", "his prose in place of a key", F(), "NEEDS-KEY", "sota_top_as_told", stmt=stmt_text({"sota_top_as_told": "si', mi sembra di si"}))
    case("I-SOTA-TOP-NO", "sota_top_as_told no", F(), "PARTIAL", "SOTA-TOP", stmt=stmt_text({"sota_top_as_told": "no"}))
    case("I-SOTA-BOT-NO", "sota_bottom_as_told no", F(), "PARTIAL", "SOTA-BOTTOM", stmt=stmt_text({"sota_bottom_as_told": "no"}))
    case("I-MENU-NO", "menu_centred_as_told no", F(), "PARTIAL", "MENU", stmt=stmt_text({"menu_centred_as_told": "no"}))
    case("I-NOTCH-YES", "lastline_notch_wrong yes", F(), "PARTIAL", "NOTCH", stmt=stmt_text({"lastline_notch_wrong": "yes"}))
    case("I-NOTCH-AND-STUTTER", "notch yes AND stutter yes: row 7 before row 8", F(), "PARTIAL", "NOTCH",
         stmt=stmt_text({"lastline_notch_wrong": "yes", "stutter_or_flashing_seen": "yes"}))
    for k, v, c, cid in (("stutter_or_flashing_seen", "yes", "STUTTER", "I-STUTTER"), ("tearing_seen", "yes", "TEAR", "I-TEAR"),
                         ("firmware_same", "no", "FW-CHANGED", "I-FW-NO"), ("picture_sound_usual", "no", "SOUND-NOT-USUAL", "I-SOUND-NO")):
        case(cid, "%s: %s" % (k, v), F(), "STOP", c, stmt=stmt_text({k: v}))
    case("I-SI", "his 'si' and 'Si'' read yes", F(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "sota_top_as_told": "Si'"}))

    # ---------------- the sitting S2 (--s2; Gate 3 round 2; round2_design.txt section 6) ----------------
    S2 = {"s2": True}
    banner_s2 = banner_f.replace("IMAGE: r0580-f [", "IMAGE: r0581-f2 [")
    assert banner_s2 != banner_f

    def px(boot=None, end=S2_END, menu_at=None, st=None, n=5, banner=None):
        return X.p(boot or T, end=end, menu_at=menu_at, st=st or {}, n=n, banner=banner or banner_s2)

    def P(**kw):
        return lambda: (px(**kw), True)

    def PE(fn, **kw):
        return lambda: (fn(px(**kw)), True)

    def PN(fn, **kw):
        return lambda: (fn(px(**kw)), False)

    def s2o(**kw):
        d = dict(S2)
        d.update(kw)
        return d

    G2 = stmt_text(s2=True)
    plead = lambda t, v, late=0: {t: {"lead": v, "late": late}}   # noqa: E731
    disk = ["[R0479] disk change requested: TOKI.ADF", "[R0463] storage: loaded TOKI.ADF bytes=901120 clusters=1760 sectors=1760 stop=793626us sha256=%s" % ("7d" * 32),
            "[R0479] inserted: TOKI.ADF - DSKCHANGE stays low until the guest steps the heads (Table 8-5)"]

    def disk_after_menu(L):
        k = next(i for i, l in enumerate(L) if l.startswith("[R0564] menu opened"))
        return L[:k + 1] + disk + L[k + 1:]

    case("I-S2-GOOD", "S2: Spooky Town to t=390, menu closed, rule L held, the four keys as expected", P(), "PASS", "-",
         {"width": "784", "height": "572", "leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-READ-AS-S1", "the S2 capture read WITHOUT --s2: S1's tag wanted", P(), "INVALID", "WRONG-IMAGE", {"tag": "r0581-f2"}, stmt=G2)
    case("I-S2-S1-IMAGE", "S2 read of S1's image (banner r0581-f): the old round's image booted", PE(retag("r0581-f"), banner=banner_s2.replace("r0581-f2 [", "r0581-f [")),
         "INVALID", "WRONG-IMAGE", {"tag": "r0581-f"}, stmt=G2, opts=S2)
    case("I-S2-SHIPPED", "S2 read of the shipped image (banner r0580-f)", P(banner=banner_f), "INVALID", "WRONG-IMAGE", {"tag": "r0580-f"}, stmt=G2, opts=S2)
    case("I-S2-NOID", "S2: no identity line", PE(lambda L: [l for l in L if not l.startswith("=== Aminds IMAGE: ")]), "INVALID", "NO-ID", stmt=G2, opts=S2)
    case("I-S2-TWOID", "S2: the identity line twice", PE(lambda L: L[:1] + L), "INVALID", "TWO-ID", {"count": "2"}, stmt=G2, opts=S2)
    case("I-S2-SECOND", "S2: the menu at t=300 on the repeated capture", P(menu_at=300), "STOP", "SECOND-INVALID RULE-L-SHORT", {"leg_last": "300"}, stmt=G2,
         second=True, opts=S2)
    case("I-S2-INITFAIL", "S2: the init failure, no line",
         PE(lambda L: L[:next(i for i, l in enumerate(L) if l.startswith("[R0581] presented area:"))] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."]),
         "STOP", "INIT-FAILED", stmt=G2, opts=S2)
    case("I-S2-STAGE-STOPPED", "S2: the stage stopped (code 3) at t=60", PE(stopped(3)), "STOP", "STAGE-STOPPED", {"code": "3"}, stmt=G2, opts=S2)
    case("I-S2-RINGOVF", "S2: Denise's ring overflow (code 5)", PE(stopped(5)), "STOP", "DENISE-RING", {"code": "5"}, stmt=G2, opts=S2)
    case("I-S2-TRUNC", "S2: the capture ends inside the last status line", PN(trunc), "INVALID", "TRUNCATED", stmt=G2, opts=S2)
    case("I-S2-NOTSPOOKY", "S2: the boot diskette is not Spooky Town",
         PE(lambda L: [re.sub(r"(storage: loaded Wb13_1\.adf .*sha256=)[0-9a-f]{64}", lambda m: m.group(1) + "ab" * 32, l) for l in L]), "INVALID", "NOT-SPOOKY",
         stmt=G2, opts=S2)
    case("I-S2-NOTDRAINED", "S2: a [USBH] ring record after the last status line", PE(lambda L: L + ["[USBH] note t=999999 what=players n=1 m=1 d0=4 d1=0 p2=0 #99"]),
         "INVALID", "LOG-NOT-DRAINED", {"status_after_last_record": "0"}, stmt=G2, opts=S2)
    case("I-S2-NOTDRAINED-CUT", "S2: the capture ends inside a ring record", PN(lambda L: L + ["[USBH] rdesc t=384057 slot=2 if=1 off=96 len=177 hex=00250119"]),
         "INVALID", "LOG-NOT-DRAINED", stmt=G2, opts=S2)
    case("I-S2-NOLINE", "S2: no boot line", PE(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "INVALID", "BOOT-LINE-MISSING", stmt=G2,
         opts=S2)
    case("I-S2-OLDTAG", "S2: '[R0580] presented area:'", PE(lambda L: [("[R0580]" + l[7:]) if l.startswith("[R0581] presented area:") else l for l in L]),
         "INVALID", "WRONG-IMAGE", {"tag": "R0580-line"}, stmt=G2, opts=S2)
    case("I-S2-MALFORMED", "S2: 3000 rows and 4 buffers in force", PE(boot_sub("in force: virt_h=3000, 5 buffers", "in force: virt_h=3000, 4 buffers")),
         "INVALID", "MALFORMED", {"nbuf": "4"}, stmt=G2, opts=S2)
    case("I-S2-FATAL", "S2: a FATAL line", PE(ins_after("[R0581] presented area:", "FATAL cores-stall wait=1234")), "STOP", "FATAL", stmt=G2, opts=S2)
    case("I-S2-WARN", "S2: a WARNING line", PE(ins_after("[R0581] presented area:", "WARNING flip-stall pending=3")), "STOP", "WARNING", stmt=G2, opts=S2)
    case("I-S2-THROTTLE", "S2: throttled at t=40", P(st={40: {"thr": 0x50005}}), "STOP", "THROTTLED", stmt=G2, opts=S2)
    case("I-S2-THROTTLE-30", "S2: throttled at t=30 (before 35): PASS", P(st={30: {"thr": 0x4}}), "PASS", "-", stmt=G2, opts=S2)
    case("I-S2-RATIO", "S2: ratio 97 at t=200", P(st={200: {"ratio": 97}}), "STOP", "RATIO", {"t": "200"}, stmt=G2, opts=S2)
    case("I-S2-RATIO-LEG", "S2: ratio 98 at t=25 (before t=30: rule L's)", P(st={25: {"ratio": 98}}), "FAIL RULE-L", "window t=25; base lead=3799 late=0; structure NOT-GIVEN",
         {"ratio": "98"}, stmt=G2, opts=S2)
    case("I-S2-RATIO-101", "S2: ratio 101 at t=200", P(st={200: {"ratio": 101}}), "FAIL RULE-L", "window t=200; base lead=-1264 late=1; structure NOT-GIVEN",
         {"ratio": "101"}, stmt=G2, opts=S2)
    case("I-S2-FSTALL", "S2: fstall=2 on the last status line", P(st={S2_END: {"fstall": 2}}), "STOP", "FSTALL", stmt=G2, opts=S2)
    case("I-S2-FMIS", "S2: fmis=1 on the last status line", P(st={S2_END: {"fmis": 1}}), "STOP", "FMIS", stmt=G2, opts=S2)
    case("I-S2-MIX", "S2: mix=3 on the last status line", P(st={S2_END: {"mix": 3}}), "STOP", "MIX", stmt=G2, opts=S2)
    case("I-S2-TORN", "S2: ' flip: torn' at t=50", P(st={50: {"flip": "torn"}}), "STOP", "FLIP-TORN", stmt=G2, opts=S2)
    case("I-S2-REFUSED", "S2: ' flip: refused' at t=5", P(st={5: {"flip": "refused"}}), "STOP", "FLIP-REFUSED", stmt=G2, opts=S2)
    case("I-S2-FLIP-OFF", "S2: ' flip: off' at t=5", P(st={5: {"flip": "off"}}), "STOP", "FLIP-OFF", stmt=G2, opts=S2)
    case("I-S2-FLIPOFF-LINE", "S2: in force 0 buffers", P(boot=B["FLIPOFF"]), "STOP", "FLIP-OFF", {"nbuf": "0"}, stmt=G2, opts=S2)
    case("I-S2-N4", "S2: the TALL form with n=4", P(boot=B["TALL-N4"], n=4), "STOP", "TALL-BUT-N4", {"n": "4"}, stmt=G2, opts=S2)
    case("I-S2-PADDED", "S2: TALL form granted 796 wide", P(boot=B["TALL-PADDED"]), "REPORTED TALL-PADDED; PASS", "-", {"off_x": "6"}, stmt=G2, opts=S2)
    case("I-S2-FELL", "S2: 784 x 512 after the 2560 / 4-buffer grant", P(boot=B["FELL-CONFIG"]), "NOT TALLER",
         "WIDE; TALL-UNDERGRANT; CONFIG-LINE-ABSENT-OR-NOT-HONOURED; then PASS", {"form": "WIDE"}, stmt=G2, opts=S2)
    case("I-S2-FELL-LEAD", "S2: NOT TALLER and rule L violated at t=120", P(boot=B["FELL-REFUSED"], st=plead(120, -5100, 70)), "NOT TALLER",
         "WIDE; TALL-REFUSED; then FAIL RULE-L window t=120; base lead=-872 late=51; structure NOT-GIVEN", stmt=G2, opts=S2)
    case("I-S2-LEAD-10", "S2: -6,000 at t=10 (S1's failing window)", P(st=plead(10, -6000, 2)), "FAIL RULE-L", "window t=10; base lead=-1226 late=43; structure NOT-GIVEN",
         {"t": "10", "lead": "-6000", "late": "2", "base_lead": "-1226", "base_late": "43"}, stmt=G2, opts=S2)
    case("I-S2-LEAD-24110", "S2: S1's own reading repeated (-24,110 at t=10, late 76)", P(st=plead(10, -24110, 76)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", {"lead": "-24110", "late": "76"}, stmt=G2, opts=S2)
    case("I-S2-LEAD-5000", "S2: -5,000 at t=10 (the floor holds)", P(st=plead(10, -5000)), "PASS", "-", stmt=G2, opts=S2)
    case("I-S2-LEAD-5001", "S2: -5,001 at t=10", P(st=plead(10, -5001)), "FAIL RULE-L", "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", {"lead": "-5001"},
         stmt=G2, opts=S2)
    case("I-S2-LEAD-120", "S2: -5,858 at t=120 (S1's t=120 reading)", P(st=plead(120, -5858)), "FAIL RULE-L", "window t=120; base lead=-872 late=51; structure NOT-GIVEN",
         {"t": "120"}, stmt=G2, opts=S2)
    case("I-S2-LEAD-365", "S2: -5,100 at t=365 (the leg's last window)", P(st=plead(365, -5100)), "FAIL RULE-L", "window t=365; base lead=3506 late=0; structure NOT-GIVEN",
         stmt=G2, opts=S2)
    case("I-S2-LEAD-370", "S2: -5,100 at t=370 (after the leg: information)", P(st=plead(370, -5100)), "PASS", "-", stmt=G2, opts=S2)
    case("I-S2-LEAD-BOTH", "S2: violated at t=10 and t=120: t=10 decides", P(st={10: {"lead": -6000}, 120: {"lead": -7000}}), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", {"lead": "-6000"}, stmt=G2, opts=S2)
    case("I-S2-DIFFERS", "S2: check_cck_structure.sh DIFFERS and a violation at t=10", P(st=plead(10, -6000)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure DIFFERS", stmt=G2, opts=s2o(cck="DIFFERS"))
    case("I-S2-SAME", "S2: check_cck_structure.sh SAME and a violation at t=10", P(st=plead(10, -6000)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure SAME", stmt=G2, opts=s2o(cck="SAME"))
    case("I-S2-END-360", "S2: the capture ends at t=360", P(end=360), "INVALID", "RULE-L-SHORT", {"leg_last": "360"}, stmt=G2, opts=S2)
    case("I-S2-END-365", "S2: the capture ends at t=365 exactly", P(end=365), "PASS", "-", {"leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-MENU-300", "S2: the menu opened at t=300", P(menu_at=300), "INVALID", "RULE-L-SHORT", {"leg_last": "300"}, stmt=G2, opts=S2)
    case("I-S2-MENU-365", "S2: the menu opened at t=365: the leg reaches 365", P(menu_at=365), "PASS", "-", {"leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-HOLE-120", "S2: the status line t=120 missing", PE(lambda L: [l for l in L if not l.startswith("[R0449 KS] t=120s")]), "INVALID", "RULE-L-SHORT",
         {"leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-DISK-AFTER", "S2: the menu at t=375 and a disk change in it (after the leg): told, not judged", PE(disk_after_menu, menu_at=375), "PASS", "-",
         {"leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-DISK-IN-LEG", "S2: the menu at t=200 and a disk change in it: the leg ends at 200", PE(disk_after_menu, menu_at=200), "INVALID", "RULE-L-SHORT",
         {"leg_last": "200"}, stmt=G2, opts=S2)
    case("I-S2-SOTA-SWAP", "S2: State of the Art chosen after the leg (S1's step done by habit): told, not judged", FE(lambda L: [l.replace("IMAGE: r0581-f [", "IMAGE: r0581-f2 [")
         for l in L], leg_end=S2_END), "PASS", "-", {"leg_last": "365"}, stmt=G2, opts=S2)
    case("I-S2-BASEMISSING", "S2: the base absent and a violation", P(st=plead(10, -6000)), "FAIL RULE-L", "window t=10; BASE-ABSENT; structure NOT-GIVEN",
         stmt=G2, opts=s2o(base=os.path.join(tmp, "absent.log")))
    case("I-S2-BASEMISSING-GOOD", "S2: the base absent, rule L held: never a PASS", P(), "BASE-ABSENT", "absent", stmt=G2, opts=s2o(base=os.path.join(tmp, "absent.log")))
    case("I-S2-BASE-HASH", "S2: the base with one byte changed: never a PASS", P(), "BASE-ABSENT", "sha256-differs", stmt=G2, opts=s2o(base=base_bad))
    case("I-S2-FATAL-AND-LEAD", "S2: FATAL and a violation: row 3 first", PE(ins_after("[R0581] presented area:", "FATAL x"), st=plead(10, -6000)), "STOP", "FATAL",
         stmt=G2, opts=S2)
    case("I-S2-NOTDRAINED-AND-LEAD", "S2: not drained and a violation: row 1 first", PE(lambda L: L + ["[USBH] note t=999999 what=players n=1 m=1 d0=4 d1=0 p2=0 #99"],
         st=plead(10, -6000)), "INVALID", "LOG-NOT-DRAINED", stmt=G2, opts=S2)
    case("I-S2-NOSTMT", "S2: no statement", P(), "NO-STATEMENT", "MISSING", stmt=None, opts=S2)
    case("I-S2-S1-STMT", "S2 with S1's eight-key statement: the picture keys are unknown here", P(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(), opts=S2)
    case("I-S2-MISSINGKEY", "S2: firmware_same missing", P(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("firmware_same",), s2=True), opts=S2)
    case("I-S2-BADKEY", "S2: tearing_seen: forse", P(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"tearing_seen": "forse"}, s2=True), opts=S2)
    case("I-S2-WORDS", "S2: prose in place of a key", P(), "NEEDS-KEY", "tearing_seen", stmt=stmt_text({"tearing_seen": "no, mi pare di no"}, s2=True), opts=S2)
    for k, v, c, cid in (("stutter_or_flashing_seen", "yes", "STUTTER", "I-S2-STUTTER"), ("tearing_seen", "yes", "TEAR", "I-S2-TEAR"),
                         ("firmware_same", "no", "FW-CHANGED", "I-S2-FW-NO"), ("picture_sound_usual", "no", "SOUND-NOT-USUAL", "I-S2-SOUND-NO")):
        case(cid, "S2: %s: %s" % (k, v), P(), "STOP", c, stmt=stmt_text({k: v}, s2=True), opts=S2)
    case("I-S2-TEAR-AND-LEAD", "S2: a violation and tearing yes: rule L first", P(st=plead(10, -6000)), "FAIL RULE-L",
         "window t=10; base lead=-1226 late=43; structure NOT-GIVEN", stmt=stmt_text({"tearing_seen": "yes"}, s2=True), opts=S2)
    case("I-S2-SI", "S2: 'si' and 'Si'' read yes", P(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "picture_sound_usual": "Si'"}, s2=True), opts=S2)
    return C


def structural(d):
    """the two readers share no function: neither names nor imports the other; neither imports anything but the standard modules named"""
    bad = []
    a = open(os.path.join(d, "read_s1_r0581.py"), encoding="utf-8").read()
    b = open(os.path.join(d, "read_s1b_r0581.py"), encoding="utf-8").read()
    for me, src, other, allowed in (("read_s1_r0581.py", a, "read_s1b_r0581", "(hashlib|os|re|sys)"), ("read_s1b_r0581.py", b, "read_s1_r0581", "(hashlib|sys)")):
        code = src.split('"""', 2)[2]
        if re.search(r"\b%s\b" % other, code):
            bad.append("%s names %s outside its docstring" % (me, other))
        for ln in code.split("\n"):
            s = ln.strip()
            if re.match(r"^(import|from)\s", s) and not re.match(r"^import %s$" % allowed, s):
                bad.append("%s imports %s" % (me, s))
    fa = set(re.findall(r"^def (\w+)\(", a, re.M))
    fb = set(re.findall(r"^def (\w+)\(", b, re.M))
    common = sorted((fa & fb) - {"main", "selftest", "read"})
    if common:
        bad.append("function names in both readers: %s" % ", ".join(common))
    return bad


def main(argv):
    d = HERE
    if "--readers" in argv:
        d = argv[argv.index("--readers") + 1]
    quiet = "--quiet" in argv
    A = load(os.path.join(d, "read_s1_r0581.py"), "r0581_read_s1")
    Bm = load(os.path.join(d, "read_s1b_r0581.py"), "r0581_read_s1b")
    consts = [(A.TAG, Bm.WANT_TAG), (A.BASE_SHA, Bm.R0580_F_SHA256), (A.SPOOKY_SHA, Bm.SPOOKY), (A.SOTA_STOP_S, Bm.SCENE_END), (A.LEAD_MIN, Bm.LIMIT_US),
              (A.LEG_END_S, Bm.LEG_TO), (A.LEG_NEED, Bm.MUST_HAVE), (list(A.KEYS), Bm.STATEMENT_KEYS),
              (A.S2_TAG, Bm.S2_WANT_TAG), (list(A.S2_KEYS), Bm.S2_STATEMENT_KEYS), (list(A.S2_KEYS), list(GOOD_STMT_S2))]   # round 2: S2's tag and keys
    const_bad = [c for c in consts if c[0] != c[1]]
    fails = len(const_bad)
    if const_bad:
        print("[FAIL] the two readers' sheet constants differ: %s (the cases still run)" % const_bad)
    for bmsg in structural(d):
        print("[FAIL] structure: " + bmsg)
        fails += 1
    R80 = load(R0580_INJECT, "r0580_inject_s1")
    X = R80.Fixtures()
    BL = boot_lines()
    tmp = tempfile.mkdtemp(prefix="r0581_inj.", dir=os.environ.get("TMPDIR"))
    try:
        C = cases(X, BL, tmp, R80.BANNER_F)
        for cid, what, build, ev, ec, dg, stmt, second, opts in C:
            L, eol = build()
            cp = os.path.join(tmp, cid + ".log")
            open(cp, "w", encoding="latin-1").write("\n".join(L) + ("\n" if eol else ""))
            sp = None
            s = stmt_text() if stmt == "good" else stmt
            if s is not None:
                sp = os.path.join(tmp, cid + ".stmt.txt")
                open(sp, "w", encoding="utf-8").write(s)
            cck = opts.get("cck", "NOT-GIVEN")
            base = opts.get("base", BASE_LOG)
            s2 = bool(opts.get("s2", False))
            try:
                oa, _ = A.read(cp, sp, second, cck, base, s2=s2)
                va = verdict_line(oa.lines)
            except BaseException as e:      # noqa: BLE001 - a crash proves nothing about the rule
                va = "CRASH %s: %s" % (type(e).__name__, e)
            try:
                ob, _ = Bm.read(cp, sp, second, cck, base, s2=s2)
                vb = verdict_line(ob)
            except BaseException as e:      # noqa: BLE001
                vb = "CRASH %s: %s" % (type(e).__name__, e)
            m = re.match(r"^VERDICT: (.*) \| CAUSE: (.*) \| DIGITS: (.*)$", va)
            ok = va == vb and m is not None and m.group(1) == ev and m.group(2) == ec
            if ok and dg:
                have = dict(x.split("=", 1) for x in m.group(3).split(" ") if "=" in x)
                ok = all(have.get(k) == v for k, v in dg.items())
            if ok and cid in ("I-GOOD", "I-LEAD-6000", "I-FELL-CONFIG", "I-SECOND", "I-DIFFERS", "I-BASEMISSING", "I-S2-GOOD", "I-S2-LEAD-10", "I-S2-SECOND",
                              "I-S2-S1-IMAGE", "I-S2-READ-AS-S1", "I-S2-DISK-AFTER"):
                # the command line too: each reader's main() with the case's arguments gives the same line
                args = [cp] + ([sp] if sp else []) + (["--second"] if second else []) + (["--s2"] if s2 else []) + ["--cck", cck, "--base", base]
                for rd in ("read_s1_r0581.py", "read_s1b_r0581.py"):
                    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(d, rd)] + args, capture_output=True, text=True)
                    vc = verdict_line(r.stdout.split("\n"))
                    if vc != va:
                        ok = False
                        va = "%s (CLI %s: %s)" % (va, rd, vc)
            if not ok or not quiet:
                print("  [%s] %s: %s -> %s%s" % ("PASS" if ok else "FAIL", cid, what, va if va == vb else "A %r / B %r" % (va, vb),
                                               "" if ok else "   (declared: %s | %s %s)" % (ev, ec, dg)))
            fails += 0 if ok else 1
        print("inject_s1_r0581: %d cases; %s" % (len(C), "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
    finally:
        subprocess.run(["rm", "-rf", tmp])
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
