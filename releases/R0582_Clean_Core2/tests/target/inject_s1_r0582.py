#!/usr/bin/env python3
"""inject_s1_r0582.py - THE OWNER'S RULE 3 (2026-11-25), R0582's own (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1;
specs/clean_core2.md revision 3, CC-17.6; R0581's inject_s1_r0581.py shape): every foreseen failure of the sitting S1 that a capture can show is INJECTED on the PC
into a good log, and BOTH readers (read_s1_r0582.py, read_s1b_r0582.py) must give the declared VERDICT and CAUSE (and the declared digits, ALSO APPLIES ranks and
REPORTED rows) and agree to the digit on every line that carries a reading (VERDICT, ALSO APPLIES, REPORTED, the R0581 line). Model in force: Opus 5.5.
Written at Gate 3, before any capture of an R0582 image exists.

THE GOOD LOG (CC-17.6: "fixtures are real committed captures with the boot lines produced by the real printing code and the status lines edited"): R0580's fixture
builder, imported unedited (releases/R0580_Right_Edge/tests/target/inject_s1_r0580.py, Fixtures.p: the REAL committed capture
releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log, its head and its status lines, Spooky Town only), with: the banner r0582-f (R0580's
F banner retagged); the area line the REAL am_fb_rpi4_geom_print prints (R0581's print_boot_lines_fh.sh, built flip with the cut); after "[R0546] flip core:
started" the "[R0582] picture clean:" line composed from the REAL literals of main.c's fc_start (read from the source: its four uart0_puts strings, the 16
upper-case hex digits of put_hex64, put_dec's decimal), with len = the geometry's (568 x pitch on the tall frame, height x pitch below 572) and stride 64, the base
an arbitrary 4 KiB-aligned value (the readers do not judge it); Spooky Town's status lines t = 5..400, each flip block given fl = 249 x (k - 1) (cumulative, as
the board prints it), fcl = 7 x (k - 1) and fcmax = 560 us (0 on the first line) inserted after fph (the grammar's KEYS_R0582 order). The base for rule L is R0581's
committed copy of R0580's capture (r0580_s2_f.log), read in place by the readers (its sha256 pinned in them). THE STATEMENT: the six keys of CC-17.4 as expected.
Usage: python3 -I -B inject_s1_r0582.py [--readers DIR] [--quiet]   exit 0 iff every case reads as declared in both readers and they agree to the digit;
       --readers DIR reads read_s1_r0582.py / read_s1b_r0582.py from DIR (mutate_read_s1_r0582.sh)
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
R0580_INJECT = os.path.join(ROOT, "releases/R0580_Right_Edge/tests/target/inject_s1_r0580.py")
PRINT_LINES = os.path.join(ROOT, "releases/R0581_Full_Height/tests/host/print_boot_lines_fh.sh")
MAIN_C = os.path.join(ROOT, "src/hal/rpi4/main.c")
BASE_LOG = os.path.join(ROOT, "releases/R0581_Full_Height/tests/target/r0580_s2_f.log")
GOOD_STMT = {"streaks_seen": "no", "tearing_seen": "no", "stutter_or_flashing_seen": "no", "lag_noticed": "no", "picture_sound_usual": "yes", "firmware_same": "yes"}
END = 400
FB_BASE = 0x3E8FA000
STRIDE = 64
FL_STEP, FCL_STEP, FCMAX = 249, 7, 560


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
    return dict(l.split("\t", 1) for l in r.stdout.split("\n") if "\t" in l)


def clean_literals():
    """main.c's fc_start: the four literals of the [R0582] line, in order (the line is literal1 HEX16 literal2 DEC literal3 DEC)"""
    src = open(MAIN_C, encoding="utf-8").read()
    k = src.index('uart0_puts("[R0582] picture clean: ')
    seg = src[k:k + 400]
    lits = re.findall(r'uart0_puts\("((?:[^"\\]|\\.)*)"\)', seg)[:4]
    calls = re.findall(r"(put_hex64|put_dec)\(", seg)[:3]
    if len(lits) != 4 or lits[3] != "\\n" or calls != ["put_hex64", "put_dec", "put_dec"]:
        raise SystemExit("[FAIL] main.c's [R0582] line is not literal, put_hex64, literal, put_dec, literal, put_dec, newline: %r %r" % (lits, calls))
    return lits[:3]


def stmt_text(over=None, drop=(), extra=()):
    d = dict(GOOD_STMT)
    d.update(over or {})
    return "\n".join(["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]) + "\n"


def geometry(boot):
    m = re.search(r"granted width=(\d+), height=(\d+), pitch=(\d+)", boot)
    h, p = int(m.group(2)), int(m.group(3))
    return (568 if h >= 572 else h) * p


def flip_edit(l, k, ed):
    """the flip block: fl cumulative; fcl and fcmax inserted after fph (or dropped)"""
    if " flip: on " not in l:
        return l
    fl = ed.get("fl", FL_STEP * (k - 1))
    fcl = ed.get("fcl", FCL_STEP * (k - 1))
    mx = ed.get("fcmax", FCMAX if k > 1 else 0)
    l = re.sub(r" fl=\d+", " fl=%d" % fl, l, count=1)
    if not ed.get("nokeys"):
        l = re.sub(r"( fph=\d+/\d+/\d+)", r"\1 fcl=%d fcmax=%d" % (fcl, mx), l, count=1)
    return l


def verdict_lines(lines):
    """the lines that carry a reading: VERDICT, ALSO APPLIES, REPORTED, the R0581 line"""
    return [l for l in lines if l.startswith(("VERDICT: ", "ALSO APPLIES: ", "REPORTED: ", "R0581 RULE L ON THIS IMAGE: "))]


def cases(X, BL, tmp, lits, banner):
    T = BL["TALL"]
    C = []

    def case(cid, what, build, ev, ec, dg=None, also=(), rep=("R4",), stmt="good", second=False, opts=None):
        C.append((cid, what, build, ev, ec, dg or {}, set(also), set(rep) if rep is not None else None, stmt, second, opts or {}))

    def fx(boot=None, st=None, cl=None, end=END, menu_at=None, n=5):
        boot = boot or T
        st = st or {}
        base_st = {t: {kk: vv for kk, vv in e.items() if kk not in ("fl", "fcl", "fcmax", "nokeys")} for t, e in st.items()}
        L = X.p(boot, end=end, menu_at=menu_at, st=base_st, n=n, banner=banner)
        L = [l.replace("IMAGE: r0580-f [", "IMAGE: r0582-f [") for l in L]
        out, k = [], 0
        for l in L:
            m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
            if m:
                k += 1
                l = flip_edit(l, k, st.get(int(m.group(1)), {}))
            out.append(l)
            if l.startswith("[R0546] flip core: started"):
                ln = geometry(boot) if cl is None else cl
                out.append(lits[0] + "%016X" % FB_BASE + lits[1] + str(ln) + lits[2] + str(STRIDE))
        return out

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
        return lambda L: [l.replace("IMAGE: r0582-f [", "IMAGE: %s [" % new) for l in L]

    def sub_clean(a, b):
        return lambda L: [l.replace(a, b) if l.startswith("[R0582] picture clean:") else l for l in L]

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
    lead = lambda t, v, late=0: {t: {"lead": v, "late": late}}   # noqa: E731
    L10 = "window t=10; base lead=-1226 late=43; R0581 S1 lead=-24110 late=76, S2 lead=-9700 late=69; structure NOT-GIVEN"
    RL = ("7 FAIL RULE-L",)

    # the good sittings
    case("I-GOOD", "TALL 784 x 572, n=5, the [R0582] line, the keys, rule L held to t=365, the six keys as expected", F(), "PASS", "-")
    case("I-GOOD-R0582", "the good sitting read with check_cck_structure.sh's SAME", F(), "PASS", "-", opts={"cck": "SAME"})
    case("I-SI", "'si' and 'Si'' read yes", F(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "picture_sound_usual": "Si'"}))
    # rank 1
    case("I-TRUNC", "the capture cut inside a status line", FN(trunc), "INVALID", "TRUNCATED")
    case("I-NOTDRAINED", "a USB record after the last status line", FE(lambda L: L + ["[USBH] note t=999999 what=players n=1 m=1 d0=4 d1=0 p2=0 #99"]),
         "INVALID", "LOG-NOT-DRAINED")
    case("I-SHORT-CAPTURE", "the capture ends at t=385", F(end=385), "INVALID", "SHORT-CAPTURE", {"last_t": "385"})
    case("I-NOID", "no identity line", FE(lambda L: [l for l in L if not l.startswith("=== Aminds IMAGE: ")]), "INVALID", "NO-ID")
    case("I-TWOID", "the identity line twice", FE(lambda L: L[:1] + L), "INVALID", "TWO-ID", {"count": "2"})
    case("I-NOT-SPOOKY", "another diskette loaded first", FE(lambda L: [re.sub(r"sha256=[0-9a-f]{64}", "sha256=" + "ab" * 32, l) if l.startswith("[R0463] storage: loaded ")
                                                                      else l for l in L]), "INVALID", "NOT-SPOOKY")
    case("I-SECOND", "a second invalid capture (--second)", FN(trunc), "STOP", "SECOND-INVALID TRUNCATED", second=True)
    # rank 2
    case("I-BASE-OLD", "banner r0581-f2 (R0581's S2 image)", FE(retag("r0581-f2")), "INVALID", "WRONG-IMAGE", {"tag": "r0581-f2"})
    case("I-OLD-IMAGE", "banner r0580-f (the shipped image)", FE(retag("r0580-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-f"})
    case("I-P-IMAGE", "banner r0580-p", FE(retag("r0580-p")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-p"})
    case("I-OLDTAG", "'[R0580] presented area:'", FE(lambda L: [("[R0580]" + l[7:]) if l.startswith("[R0581] presented area:") else l for l in L]),
         "INVALID", "WRONG-IMAGE", {"tag": "R0580-line"})
    case("I-NOLINE", "no [R0581] line", FE(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "INVALID", "BOOT-LINE-MISSING")
    case("I-TWOLINES", "the [R0581] line twice", FE(ins_after("[R0581] presented area:", T)), "INVALID", "BOOT-LINE-TWICE", {"count": "2"})
    case("I-NOCLEANLINE", "no [R0582] line", FE(lambda L: [l for l in L if not l.startswith("[R0582] picture clean:")]), "INVALID", "CLEAN-LINE-MISSING")
    case("I-TWOCLEANLINES", "the [R0582] line twice", FE(lambda L: [x for l in L for x in ([l, l] if l.startswith("[R0582] picture clean:") else [l])]),
         "INVALID", "CLEAN-LINE-TWICE", {"count": "2"})
    case("I-CLEANLINE-GRAMMAR", "the base in lower-case hex (not put_hex64's)", FE(sub_clean("3E8FA000", "3e8fa000")), "INVALID", "CLEAN-LINE-GRAMMAR")
    case("I-CLEANLEN-WRONG", "len = 572 x 3136 (the black rows cleaned)", F(cl=572 * 3136), "INVALID", "CLEAN-LEN", {"len": "1793792", "want": "1781248"})
    case("I-CLEANLEN-512", "len = 512 x 3136 on the tall grant", F(cl=512 * 3136), "INVALID", "CLEAN-LEN", {"len": "1605632", "want": "1781248"})
    case("I-RULE-LETTER", "the line's rule L2, not the ratified build's", FE(sub_clean("rule L1,", "rule L2,")), "INVALID", "CLEAN-RULE", {"rule": "L2"})
    case("I-CLEAN-NOSTART", "the [R0582] line without the flip core's started line", FE(lambda L: [l for l in L if not l.startswith("[R0546] flip core: started")]),
         "INVALID", "CLEAN-LINE-WITHOUT-START")
    case("I-MALFORMED", "in force 4 buffers on 3000 rows", FE(lambda L: [l.replace("in force: virt_h=3000, 5 buffers", "in force: virt_h=3000, 4 buffers")
                                                                  if l.startswith("[R0581] presented area:") else l for l in L]), "INVALID", "MALFORMED", {"nbuf": "4"})
    # rank 3
    case("I-INITFAIL", "the init failure text", FE(lambda L: L[:-3] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."] + L[-3:]), "STOP", "INIT-FAILED")
    case("I-STAGE-STOPPED", "the stage stopped (code 3) at t=60: the capture ends there", FE(stopped(3)), "INVALID", "SHORT-CAPTURE", {"last_t": "55"},
         also=("3 STOP", "7 INVALID"))
    case("I-RINGOVF", "Denise's ring overflow (code 5)", FE(stopped(5)), "INVALID", "SHORT-CAPTURE", {"last_t": "55"}, also=("3 STOP", "7 INVALID"))
    case("I-FATAL", "a FATAL line", FE(ins_after("[R0546] flip core: anchored", "FATAL cores-stall wait=1234")), "STOP", "FATAL")
    case("I-WARN", "a WARNING flip-stall line", FE(ins_after("[R0546] flip core: anchored", "WARNING flip-stall: 50 fields unconsumed")), "STOP", "WARNING")
    case("I-SPAN-REFUSED", "WARNING flip-span (a published index outside the grant)",
         FE(ins_after("[R0546] flip core: anchored", "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted")), "STOP", "SPAN")
    case("I-FMIS-1", "fmis=1 on the last status line", F(st={END: {"fmis": 1}}), "STOP", "ECHO", {"fmis": "1"})
    case("I-FSTALL", "fstall=1 on the last status line", F(st={END: {"fstall": 1}}), "STOP", "FSTALL")
    case("I-MIX", "mix=1 on the last status line", F(st={END: {"mix": 1}}), "STOP", "MIX")
    case("I-THROTTLE", "throttled at t=50", F(st={50: {"thr": 0x50005}}), "STOP", "THROTTLED", also=RL)
    case("I-RATIO", "ratio 99 at t=50", F(st={50: {"ratio": 99}}), "STOP", "RATIO", {"t": "50"}, also=RL)
    case("I-TORN", "' flip: torn' at t=50", F(st={50: {"flip": "torn"}}), "STOP", "FLIP-TORN")
    case("I-REFUSED", "' flip: refused' at t=5", F(st={5: {"flip": "refused"}}), "STOP", "FLIP-REFUSED")
    case("I-FLIP-OFF", "' flip: off' at t=5", F(st={5: {"flip": "off"}}), "STOP", "FLIP-OFF")
    case("I-FLIPOFF", "in force 0 buffers", F(boot=BL["FLIPOFF"], cl=geometry(BL["FLIPOFF"])), "STOP", "FLIP-OFF", {"nbuf": "0"}, rep=("R1", "R4"))
    case("I-FLIPOFF-NOSTART", "in force 0 buffers, as the board prints it: no started line, no [R0582] line (not CLEAN-LINE-MISSING)",
         FE(lambda L: [l for l in L if not l.startswith(("[R0546] flip core: started", "[R0582] picture clean:"))], boot=BL["FLIPOFF"]), "STOP", "FLIP-OFF",
         {"nbuf": "0"}, rep=("R1", "R4"))
    # rank 4 and R1
    case("I-TALL-PADDED", "TALL, granted width 796", F(boot=BL["TALL-PADDED"]), "PASS", "-", rep=("R1", "R4"))
    case("I-TALL-PADDED-H", "TALL, granted height 580 (len still 568 x pitch)", F(boot=BL["TALL-PADDED-H"]), "PASS", "-", rep=("R1", "R4"))
    case("I-TALL-N4", "TALL with n=4", F(boot=BL["TALL-N4"], n=4), "STOP", "TALL-BUT-N4", {"n": "4"})
    case("I-TALL-PADDED-N4", "TALL padded with n=4", F(boot=BL["TALL-PADDED-N4"], n=4), "STOP", "TALL-BUT-N4", {"n": "4"})
    case("I-FELL-CONFIG", "784 x 512 after the tall grant of 4 buffers (len 512 x pitch)", F(boot=BL["FELL-CONFIG"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-REFUSED", "the tall request refused", F(boot=BL["FELL-REFUSED"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-2800", "granted virt_h=2800 with 4 buffers", F(boot=BL["FELL-2800"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-MID-REFUSED", "672 x 512, both requests refused", F(boot=BL["FELL-MID-REFUSED"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-NARROW", "the 512 grant narrower (700)", F(boot=BL["FELL-NARROW"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-STD-NARROW-MID", "the 784 x 512 refused, the 672 grant narrower", F(boot=BL["FELL-STD-NARROW-MID"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-MID", "672 x 512",F(boot=BL["FELL-MID"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-STD", "640 x 512", F(boot=BL["FELL-STD"]), "PASS", "-", rep=("R1", "R4"))
    case("I-TALL-SHORT-H", "granted height 540", F(boot=BL["TALL-SHORT-H"]), "PASS", "-", rep=("R1", "R4"))
    case("I-FELL-LEAD", "NOT TALLER and rule L violated at t=120", F(boot=BL["FELL-REFUSED"], st=lead(120, -5100, 70)), "FAIL RULE-L",
         "window t=120; base lead=-872 late=51; R0581 S1 lead=-5858 late=73, S2 lead=-1241 late=53; structure NOT-GIVEN", rep=("R1", "R4"))
    # rank 5
    case("I-NOKEYS", "fcl/fcmax absent on every status line", F(st={t: {"nokeys": True} for t in range(5, END + 1, 5)}), "MALFORMED", "KEYS-ABSENT", rep=())
    case("I-NOKEYS-ONE", "fcl/fcmax absent at t=200", F(st={200: {"nokeys": True}}), "MALFORMED", "KEYS-ABSENT")
    # rank 6, 6b
    case("I-STREAKS-YES", "streaks_seen yes", F(), "STOP-CONTRACT", "STREAKS", stmt=stmt_text({"streaks_seen": "yes"}))
    case("I-TEAR-YES", "tearing_seen yes", F(), "STOP-CONTRACT", "TEAR", stmt=stmt_text({"tearing_seen": "yes"}))
    case("I-STREAKS-TEAR", "both", F(), "STOP-CONTRACT", "STREAKS + TEAR", stmt=stmt_text({"streaks_seen": "yes", "tearing_seen": "yes"}))
    case("I-FCMAX-0", "fcmax=0 at t=200 with fl +249", F(st={200: {"fcmax": 0}}), "STOP-NOCLEAN", "FCMAX-0", {"t": "200", "dfl": "249"})
    case("I-FCMAX-0-FLAT", "fcmax=0 at t=200 where fl did not grow", F(st={200: {"fcmax": 0, "fl": FL_STEP * 38}}), "PASS", "-")
    case("I-FCMAX-0-FL1", "fcmax=0 at t=200, fl +1", F(st={200: {"fcmax": 0, "fl": FL_STEP * 38 + 1}, 205: {"fl": FL_STEP * 38 + 1}}), "PASS", "-")
    case("I-FCMAX-0-FL2", "fcmax=0 at t=200, fl +2", F(st={200: {"fcmax": 0, "fl": FL_STEP * 38 + 2}}), "STOP-NOCLEAN", "FCMAX-0", {"dfl": "2"})
    # rank 7
    case("I-LEAD-6000", "lead -6000 at t=10", F(st=lead(10, -6000, 44)), "FAIL RULE-L", L10, {"t": "10", "lead": "-6000", "base_lead": "-1226"})
    case("I-LEAD-120", "lead -5100 at t=120", F(st=lead(120, -5100, 60)), "FAIL RULE-L",
         "window t=120; base lead=-872 late=51; R0581 S1 lead=-5858 late=73, S2 lead=-1241 late=53; structure NOT-GIVEN")
    case("I-LEAD-200", "lead -5100 at t=200 (inside the leg)", F(st=lead(200, -5100)), "FAIL RULE-L", "window t=200; base lead=*", {"t": "200"})
    case("I-LEAD-350", "lead -5100 at t=350", F(st=lead(350, -5100)), "FAIL RULE-L", "window t=350; base lead=*", {"t": "350"})
    case("I-LEAD-360", "lead -5100 at t=360", F(st=lead(360, -5100)), "FAIL RULE-L", "window t=360; base lead=*", {"t": "360"})
    case("I-LEAD-365","lead -5100 at t=365 (the leg's last window)", F(st=lead(365, -5100)), "FAIL RULE-L", "window t=365; base lead=*", {"t": "365"})
    case("I-LEAD-366", "lead -5100 at t=370: after the leg, information", F(st=lead(370, -5100)), "PASS", "-")
    case("I-LEAD-5000", "lead -5000 at t=10: the boundary holds", F(st=lead(10, -5000)), "PASS", "-")
    case("I-LEAD-5001", "lead -5001 at t=10", F(st=lead(10, -5001)), "FAIL RULE-L", "window t=10; base lead=*", {"lead": "-5001"})
    case("I-LEAD-BOTH", "violations at t=120 then t=10: the first decides", F(st={**lead(120, -7000), **lead(10, -5500)}), "FAIL RULE-L", "window t=10; base lead=*",
         {"t": "10", "lead": "-5500"})
    case("I-AFTER-MENU", "the menu opens at t=370, lead -9000 at t=375", F(menu_at=370, st=lead(375, -9000)), "PASS", "-")
    case("I-SHORT-LEG", "the menu opens at t=200", F(menu_at=200), "INVALID", "RULE-L-SHORT", {"leg_last": "200"})
    case("I-TWO-MENUS", "the menu opened at t=200 and again at t=370, lead -6000 at t=250 between them: the FIRST opening ends the leg",
         FE(lambda L: [x for l in L for x in ([l, "[R0564] menu opened at field 10010", "[R0564] menu closed at field 10040"] if l.startswith("[R0449 KS] t=200s ") else [l])],
            menu_at=370, st=lead(250, -6000)), "INVALID", "RULE-L-SHORT", {"leg_last": "200"})
    case("I-SHORT-LEG-LEAD", "the menu at t=200 and lead -6000 at t=100", F(menu_at=200, st=lead(100, -6000)), "FAIL RULE-L", "window t=100; base lead=*")
    case("I-BASEMISSING", "the base absent", F(), "BASE-ABSENT", "absent", opts={"base": os.path.join(tmp, "absent.log")})
    case("I-BASE-HASH", "the base with one byte changed", F(), "BASE-ABSENT", "sha256-differs", opts={"base": base_bad})
    case("I-BASEMISSING-LEAD", "the base absent and a violation at t=10", F(st=lead(10, -6000)), "FAIL RULE-L",
         "window t=10; BASE-ABSENT; R0581 S1 lead=-24110 late=76, S2 lead=-9700 late=69; structure NOT-GIVEN", opts={"base": os.path.join(tmp, "absent.log")})
    case("I-DIFFERS", "a violation with check_cck_structure.sh DIFFERS", F(st=lead(10, -6000)), "FAIL RULE-L", L10.replace("NOT-GIVEN", "DIFFERS"), opts={"cck": "DIFFERS"})
    # rank 8, 9
    case("I-NOSTMT", "no statement", F(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-MISSINGKEY", "lag_noticed missing", F(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("lag_noticed",)))
    case("I-BADKEY", "streaks_seen: forse", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"streaks_seen": "forse"}))
    case("I-R0581-KEY", "R0581's sota_top_as_told: an unknown key here", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("sota_top_as_told: yes",)))
    case("I-WORDS", "prose in place of a key", F(), "NEEDS-KEY", "lag_noticed", stmt=stmt_text({"lag_noticed": "forse un poco"}))
    case("I-STUTTER", "stutter_or_flashing_seen yes", F(), "STOP", "STUTTER", stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    case("I-SOUND-NO", "picture_sound_usual no", F(), "STOP", "SOUND-NOT-USUAL", stmt=stmt_text({"picture_sound_usual": "no"}))
    case("I-FW-NO", "firmware_same no", F(), "STOP", "FW-CHANGED", stmt=stmt_text({"firmware_same": "no"}))
    # REPORTED
    case("I-FCMAX-1800", "fcmax 1800 at t=100: read, not reported", F(st={100: {"fcmax": 1800}}), "PASS", "-")
    case("I-FCMAX-1801", "fcmax 1801 at t=100: PASS with C-OUT-OF-MODEL beside, not closed", F(st={100: {"fcmax": 1801}}), "PASS", "-", rep=("R2", "R4"))
    case("I-FCMAX-1801+PASS", "fcmax 1801 at t=300 on an otherwise good sitting: PASS, C-OUT-OF-MODEL beside, not closed", F(st={300: {"fcmax": 1801}}), "PASS", "-",
         rep=("R2", "R4"))
    case("I-FCL-HIGH", "fcl 200 a window (information)", F(st={t: {"fcl": 200 * (t // 5 - 1)} for t in range(5, END + 1, 5)}), "PASS", "-")
    case("I-LAG-YES", "lag_noticed yes", F(), "PASS", "-", rep=("R3", "R4"), stmt=stmt_text({"lag_noticed": "yes"}))
    # precedence (CC-17.3, B-2, N-1, N-2)
    case("I-STREAKS+FAIL-L", "streaks yes and rule L violated at t=10", F(st=lead(10, -6000)), "STOP-CONTRACT", "STREAKS", also=RL,
         stmt=stmt_text({"streaks_seen": "yes"}))
    case("I-TEAR+FAIL-L", "tearing yes and rule L violated at t=10", F(st=lead(10, -6000)), "STOP-CONTRACT", "TEAR", also=RL, stmt=stmt_text({"tearing_seen": "yes"}))
    case("I-FCMAX-1801+FAIL-L", "fcmax 1801 and a violation at t=10", F(st={10: {"lead": -6000, "late": 44}, 100: {"fcmax": 1801}}), "FAIL RULE-L", L10,
         rep=("R2", "R4"))
    case("I-LAG+FAIL-L", "lag yes and a violation at t=10", F(st=lead(10, -6000, 44)), "FAIL RULE-L", L10, rep=("R3", "R4"), stmt=stmt_text({"lag_noticed": "yes"}))
    case("I-FCMAX-0+FAIL-L", "fcmax 0 with fl grown and a violation at t=10", F(st={10: {"lead": -6000}, 200: {"fcmax": 0}}), "STOP-NOCLEAN", "FCMAX-0", also=RL)
    case("I-STREAKS+NOTDRAINED", "streaks yes on an undrained capture: INVALID with the contract under it", FE(lambda L: L + ["[USBH] note t=999999 what=players #99"]),
         "INVALID", "LOG-NOT-DRAINED", also=("6 STOP-CONTRACT",), stmt=stmt_text({"streaks_seen": "yes"}))
    case("I-STREAKS+STUTTER", "streaks and stutter", F(), "STOP-CONTRACT", "STREAKS", also=("9 STOP",), stmt=stmt_text({"streaks_seen": "yes", "stutter_or_flashing_seen": "yes"}))
    case("I-SPAN+FAIL-L", "WARNING flip-span and a violation", FE(ins_after("[R0546] flip core: anchored", "WARNING flip-span: a published buffer index outside the grant, "
         "no clean run, nothing posted"), st=lead(10, -6000)), "STOP", "SPAN", also=RL)
    case("I-NOSTMT+FAIL-L", "no statement and a violation: rule L first", F(st=lead(10, -6000, 44)), "FAIL RULE-L", L10, also=("8 NO-STATEMENT",), stmt=None)
    case("I-WRONG+STREAKS", "a wrong image with streaks: the image first, the contract under it", FE(retag("r0581-f2")), "INVALID", "WRONG-IMAGE",
         also=("6 STOP-CONTRACT",), stmt=stmt_text({"streaks_seen": "yes"}))
    case("I-NOKEYS+STREAKS", "keys absent and streaks yes: MALFORMED first, the contract under it", F(st={200: {"nokeys": True}}), "MALFORMED", "KEYS-ABSENT",
         also=("6 STOP-CONTRACT",), stmt=stmt_text({"streaks_seen": "yes"}))
    case("I-NOKEYS+FAIL-L", "keys absent and a violation: MALFORMED first", F(st={10: {"lead": -6000, "nokeys": True}}), "MALFORMED", "KEYS-ABSENT", also=RL)
    return C


def structural(d):
    """the two readers share no function: neither names nor imports the other; each imports only its own R0581 reader (by path) and the standard modules"""
    bad = []
    a = open(os.path.join(d, "read_s1_r0582.py"), encoding="utf-8").read()
    b = open(os.path.join(d, "read_s1b_r0582.py"), encoding="utf-8").read()
    ca, cb = a.split('"""', 2)[2], b.split('"""', 2)[2]
    if re.search(r"read_s1b_r058[12]", ca):
        bad.append("read_s1_r0582.py names a second reader")
    if re.search(r"\bread_s1_r058[12]\b", cb):
        bad.append("read_s1b_r0582.py names a first reader")
    for me, src, ok in (("read_s1_r0582.py", ca, r"^import (importlib\.util|os|re|sys)$"), ("read_s1b_r0582.py", cb, r"^import (importlib\.util|sys)$")):
        for ln in src.split("\n"):
            s = ln.strip()
            if re.match(r"^(import|from)\s", s) and not re.match(ok, s):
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
    A = load(os.path.join(d, "read_s1_r0582.py"), "r0582_read_s1")
    Bm = load(os.path.join(d, "read_s1b_r0582.py"), "r0582_read_s1b")
    consts = [(A.TAG, Bm.WANT), (A.RULE, Bm.WANT_RULE), (A.CAPTURE_END, Bm.END_T), (A.LEG_END, Bm.LEG_T), (A.LEG_NEED, Bm.NEED_T), (A.LEAD_MIN, Bm.LIMIT),
              (A.FCMAX_MODEL_US, Bm.MODEL_C_US), (A.NOCLEAN_FL, Bm.FL_STEP), (list(A.KEYS), Bm.ASK), (list(A.ORDER), Bm.LADDER), (list(A.KEYS), list(GOOD_STMT))]
    const_bad = [c for c in consts if c[0] != c[1]]
    fails = len(const_bad)
    if const_bad:
        print("[FAIL] the two readers' sheet constants differ: %s (the cases still run)" % const_bad)
    for bmsg in structural(d):
        print("[FAIL] structure: " + bmsg)
        fails += 1
    R80 = load(R0580_INJECT, "r0580_inject_s1_for_r0582")
    X = R80.Fixtures()
    BL = boot_lines()
    lits = clean_literals()
    tmp = tempfile.mkdtemp(prefix="r0582_inj.", dir=os.environ.get("TMPDIR"))
    try:
        C = cases(X, BL, tmp, lits, R80.BANNER_F)
        for cid, what, build, ev, ec, dg, also, rep, stmt, second, opts in C:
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
            try:
                la, _ = A.read(cp, sp, second, cck, base)
                va = verdict_lines(la)
            except BaseException as e:      # noqa: BLE001 - a crash proves nothing about the rule
                va = ["CRASH A %s: %s" % (type(e).__name__, e)]
            try:
                lb, _ = Bm.read(cp, sp, second, cck, base)
                vb = verdict_lines(lb)
            except BaseException as e:      # noqa: BLE001
                vb = ["CRASH B %s: %s" % (type(e).__name__, e)]
            m = re.match(r"^VERDICT: (.*) \| CAUSE: (.*) \| DIGITS: (.*)$", va[0]) if va and len([x for x in va if x.startswith("VERDICT: ")]) == 1 else None
            why = []
            if va != vb:
                why.append("the readers differ")
            if m is None:
                why.append("no single VERDICT line")
            else:
                if m.group(1) != ev:
                    why.append("verdict %s" % m.group(1))
                if (ec.endswith("*") and not m.group(2).startswith(ec[:-1])) or (not ec.endswith("*") and m.group(2) != ec):
                    why.append("cause %s" % m.group(2))
                have = dict(x.split("=", 1) for x in m.group(3).split(" ") if "=" in x)
                bd = [k for k, v in dg.items() if have.get(k) != v]
                if bd:
                    why.append("digits %s" % " ".join("%s=%s" % (k, have.get(k)) for k in bd))
                al = {re.sub(r"^ALSO APPLIES: rank (\S+) (.*) \| CAUSE: .*$", r"\1 \2", x) for x in va if x.startswith("ALSO APPLIES: ")}
                if al != also:
                    why.append("also %s" % sorted(al))
                rp = {x.split(" ")[1] for x in va if x.startswith("REPORTED: ")}
                if rep is not None and rp != rep:
                    why.append("reported %s" % sorted(rp))
            ok = not why
            if ok and cid in ("I-GOOD", "I-LEAD-6000", "I-SECOND", "I-DIFFERS", "I-BASEMISSING", "I-STREAKS+FAIL-L", "I-FCMAX-1801"):
                args = [cp] + ([sp] if sp else []) + (["--second"] if second else []) + ["--cck", cck, "--base", base]
                for rd in ("read_s1_r0582.py", "read_s1b_r0582.py"):
                    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(d, rd)] + args, capture_output=True, text=True)
                    if verdict_lines(r.stdout.split("\n")) != va:
                        ok = False
                        why.append("the command line of %s differs" % rd)
            if not ok or not quiet:
                print("  [%s] %s: %s -> %s%s" % ("PASS" if ok else "FAIL", cid, what, " / ".join(va) if va == vb else "A %r / B %r" % (va, vb),
                                               "" if ok else "   (declared: %s | %s %s also=%s rep=%s; %s)" % (ev, ec, dg, sorted(also), rep and sorted(rep), "; ".join(why))))
            fails += 0 if ok else 1
        print("inject_s1_r0582: %d cases; %s" % (len(C), "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
    finally:
        shutil.rmtree(tmp)          # the one directory mkdtemp made above
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
