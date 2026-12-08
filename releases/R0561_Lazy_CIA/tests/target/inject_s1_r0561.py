#!/usr/bin/env python3
"""inject_s1_r0561.py - THE OWNER'S RULE (2026-11-25: every foreseen failure of a sitting is injected on the PC and shown distinguishable before an image is
delivered), R0561's own (ADR-0022 Amendment A1, RATIFIED 2026-11-15; his "a: la porto avanti", 2026-12-08; docs/gate4/run_sheet_s1.txt). Every foreseen
failure of the sitting S1 that a capture can show is INJECTED into a good log, and BOTH readers (read_s1_r0561.py, read_s1b_r0561.py) must give the declared
VERDICT and CAUSE (and the declared digits, ALSO APPLIES ranks, REPORTED rows and the exact REPORTED lines a case names) and agree to the digit on every line that
carries a reading (VERDICT, ALSO APPLIES, REPORTED). Model in force: Opus 5.5. Written before any capture of an R0561 image exists.

THE GOOD LOG: R0582's fixture machinery, imported unedited (releases/R0582_Clean_Core2/tests/target/inject_s1_r0582.py: boot_lines - the REAL
am_fb_rpi4_geom_print's lines through R0581's print_boot_lines_fh.sh -, clean_literals - main.c's real [R0582] literals -, geometry, flip_edit) and through it
R0580's Fixtures (the REAL committed capture releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log, its head and status lines,
Spooky Town only), with the banner r0561-f (R0580's F banner retagged: the image's banner tokens are the shipped F's, R0561 adds no token), status lines
t = 5..400. The base for rule L is R0582's sat capture r0582_s1_f2.log, beside the readers (its sha256 pinned in them). THE STATEMENT: the four keys as
expected. The REPORTED R2/R3 digits a case names are computed HERE from the base by a third parse (a regex, independent of both readers), so a reading shared by
both readers but wrong (a sign, a window) is still caught.
Usage: python3 -I -B inject_s1_r0561.py [--readers DIR] [--quiet] [--table FILE]   exit 0 iff every case reads as declared in both readers and they agree;
       --readers DIR reads read_s1_r0561.py / read_s1b_r0561.py from DIR (mutate_read_s1_r0561.sh); --table writes one line per case (the record)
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
R0582_INJECT = os.path.join(ROOT, "releases/R0582_Clean_Core2/tests/target/inject_s1_r0582.py")
BASE_LOG = os.path.join(HERE, "r0582_s1_f2.log")
GOOD_STMT = {"tearing_seen": "no", "stutter_or_flashing_seen": "no", "picture_sound_usual": "yes", "firmware_same": "yes"}
END = 400
LEG = range(5, 366, 5)          # the leg's windows t = 5..365 (73)


def load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def base_third_parse():
    """the base's leg windows {t: (lead, late)}, by a regex of its own (not the readers')"""
    txt = open(BASE_LOG, "rb").read().decode("latin-1").replace("\x00", "").replace("\r", "")
    w = {}
    for m in re.finditer(r"^\[R0449 KS\] t=(\d+)s .*? lead_min_us=(-?\d+) late=(\d+)", txt, re.M):
        w.setdefault(int(m.group(1)), (int(m.group(2)), int(m.group(3))))
    assert "[R0564] menu opened" not in txt
    return w


def stmt_text(over=None, drop=(), extra=()):
    d = dict(GOOD_STMT)
    d.update(over or {})
    return "\n".join(["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]) + "\n"


def verdict_lines(lines):
    return [l for l in lines if l.startswith(("VERDICT: ", "ALSO APPLIES: ", "REPORTED: "))]


def cases(X, I82, BL, tmp, lits, banner, BW):
    T = BL["TALL"]
    C = []

    def case(cid, what, build, ev, ec, dg=None, also=(), rep=("R2", "R3"), stmt="good", second=False, opts=None, lines=(), r2n=None):
        C.append((cid, what, build, ev, ec, dg or {}, set(also), set(rep) if rep is not None else None, stmt, second, opts or {}, list(lines), r2n))

    def fx(boot=None, st=None, cl=None, end=END, menu_at=None, n=5):
        boot = boot or T
        st = st or {}
        L = X.p(boot, end=end, menu_at=menu_at, st=st, n=n, banner=banner)
        L = [l.replace("IMAGE: r0580-f [", "IMAGE: r0561-f [") for l in L]
        out, k = [], 0
        for l in L:
            m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
            if m:
                k += 1
                l = I82.flip_edit(l, k, {})
            out.append(l)
            if l.startswith("[R0546] flip core: started"):
                ln = I82.geometry(boot) if cl is None else cl
                out.append(lits[0] + "%016X" % I82.FB_BASE + lits[1] + str(ln) + lits[2] + str(I82.STRIDE))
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
        return lambda L: [l.replace("IMAGE: r0561-f [", "IMAGE: %s [" % new) for l in L]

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

    def drop_status(t):
        return lambda L: [l for l in L if not l.startswith("[R0449 KS] t=%ds " % t)]

    base_bad = os.path.join(tmp, "r0582_s1_f2.one-byte-changed.log")
    raw = bytearray(open(BASE_LOG, "rb").read())
    raw[-2] = (raw[-2] + 1) % 256
    open(base_bad, "wb").write(bytes(raw))
    absent = os.path.join(tmp, "absent.log")
    lead = lambda t, v, late=0: {t: {"lead": v, "late": late}}   # noqa: E731

    def r2(t, v, late):
        bl, bt = BW[t]
        return "REPORTED: R2 t=%d lead=%d base=%d diff=%d late=%d base_late=%d" % (t, v, bl, v - bl, late, bt)

    def bw(t):
        return "window t=%d; base lead=%d late=%d; structure NOT-GIVEN" % ((t,) + BW[t])

    RL = ("6 FAIL RULE-L",)
    # the R3 line of a leg whose every window reads lead=100 late=0, computed here from the base
    flat = {t: {"lead": 100, "late": 0} for t in LEG}
    ds = [100 - BW[t][0] for t in LEG]
    bwt = min(LEG, key=lambda t: (BW[t][0], t))
    R3_FLAT = ("REPORTED: R3 windows=73 compared=73 better=%d equal=%d worse=%d sum_diff=%d mean_diff_floor=%d worst=100@t=5 base_worst=%d@t=%d structure=DIFFERS "
               "(recorded, not judged)" % (sum(d > 0 for d in ds), sum(d == 0 for d in ds), sum(d < 0 for d in ds), sum(ds), sum(ds) // 73, BW[bwt][0], bwt))

    # the good sittings
    case("I-GOOD", "TALL 784 x 572, n=5, the [R0582] line, rule L held to t=365, the four keys as expected", F(), "PASS", "-", r2n=73)
    case("I-GOOD-DIFFERS", "the good sitting with check_cck_structure.sh's DIFFERS (the expected verdict): still a PASS", F(), "PASS", "-", opts={"cck": "DIFFERS"})
    case("I-SI", "'si' and 'Si'' read yes", F(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "picture_sound_usual": "Si'"}))
    case("I-R3-FLAT", "every leg window lead=100: R2 per window and R3's digits as computed here from the base", F(st=flat), "PASS", "-", opts={"cck": "DIFFERS"},
         lines=(r2(10, 100, 0), r2(110, 100, 0), r2(365, 100, 0), R3_FLAT), r2n=73)
    # rank 1
    case("I-TRUNC", "the capture cut inside a status line", FN(trunc), "INVALID", "TRUNCATED")
    case("I-NOTDRAINED", "a USB record after the last status line (no two-minute wait)",
         FE(lambda L: L + ["[USBH] note t=999999 what=players n=1 m=1 d0=4 d1=0 p2=0 #99"]), "INVALID", "LOG-NOT-DRAINED")
    case("I-SHORT-CAPTURE", "the capture ends at t=385", F(end=385), "INVALID", "SHORT-CAPTURE", {"last_t": "385"})
    case("I-NOID", "no identity line", FE(lambda L: [l for l in L if not l.startswith("=== Aminds IMAGE: ")]), "INVALID", "NO-ID")
    case("I-TWOID", "the identity line twice (two boots in one capture)", FE(lambda L: L[:1] + L), "INVALID", "TWO-ID", {"count": "2"})
    case("I-NOT-SPOOKY", "another diskette loaded first", FE(lambda L: [re.sub(r"sha256=[0-9a-f]{64}", "sha256=" + "ab" * 32, l)
                                                                      if l.startswith("[R0463] storage: loaded ") else l for l in L]), "INVALID", "NOT-SPOOKY")
    case("I-SECOND", "a second invalid capture (--second)", FN(trunc), "STOP", "SECOND-INVALID TRUNCATED", second=True)
    # rank 2
    case("I-BASE-IMAGE", "banner r0582-f (the base image, R0582's shipped one, not R0561's)", FE(retag("r0582-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0582-f"})
    case("I-OLD-IMAGE", "banner r0580-f", FE(retag("r0580-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-f"})
    case("I-P-IMAGE", "banner r0580-p (the last Pico image)", FE(retag("r0580-p")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-p"})
    case("I-G3-IMAGE", "banner r0561-g3-k (R0561's Gate 3 evidence image, never a sitting image)", FE(retag("r0561-g3-k")), "INVALID", "WRONG-IMAGE",
         {"tag": "r0561-g3-k"})
    case("I-OLDTAG", "'[R0580] presented area:'", FE(lambda L: [("[R0580]" + l[7:]) if l.startswith("[R0581] presented area:") else l for l in L]),
         "INVALID", "WRONG-IMAGE", {"tag": "R0580-line"})
    case("I-NOLINE", "no [R0581] line", FE(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "INVALID", "BOOT-LINE-MISSING")
    case("I-TWOLINES", "the [R0581] line twice", FE(ins_after("[R0581] presented area:", T)), "INVALID", "BOOT-LINE-TWICE", {"count": "2"})
    case("I-MALFORMED", "in force 4 buffers on 3000 rows", FE(lambda L: [l.replace("in force: virt_h=3000, 5 buffers", "in force: virt_h=3000, 4 buffers")
                                                                  if l.startswith("[R0581] presented area:") else l for l in L]), "INVALID", "MALFORMED", {"nbuf": "4"})
    case("I-NOCLEANLINE", "no [R0582] line", FE(lambda L: [l for l in L if not l.startswith("[R0582] picture clean:")]), "INVALID", "CLEAN-LINE-MISSING")
    case("I-TWOCLEANLINES", "the [R0582] line twice", FE(lambda L: [x for l in L for x in ([l, l] if l.startswith("[R0582] picture clean:") else [l])]),
         "INVALID", "CLEAN-LINE-TWICE", {"count": "2"})
    case("I-CLEANLINE-GRAMMAR", "the base in lower-case hex", FE(sub_clean("3E8FA000", "3e8fa000")), "INVALID", "CLEAN-LINE-GRAMMAR")
    case("I-CLEANLEN-WRONG", "len = 572 x 3136", F(cl=572 * 3136), "INVALID", "CLEAN-LEN", {"len": "1793792", "want": "1781248"})
    case("I-RULE-LETTER", "the clean's rule L2", FE(sub_clean("rule L1,", "rule L2,")), "INVALID", "CLEAN-RULE", {"rule": "L2"})
    case("I-CLEAN-NOSTART", "the [R0582] line without the flip core's started line", FE(lambda L: [l for l in L if not l.startswith("[R0546] flip core: started")]),
         "INVALID", "CLEAN-LINE-WITHOUT-START")
    # rank 3
    case("I-INITFAIL", "the init failure text", FE(lambda L: L[:-3] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."] + L[-3:]), "STOP", "INIT-FAILED")
    case("I-STAGE-STOPPED", "the stage stopped (code 3) at t=60: the capture ends there", FE(stopped(3)), "INVALID", "SHORT-CAPTURE", {"last_t": "55"},
         also=("3 STOP", "6 INVALID"))
    case("I-RINGOVF", "Denise's ring overflow (code 5)", FE(stopped(5)), "INVALID", "SHORT-CAPTURE", {"last_t": "55"}, also=("3 STOP", "6 INVALID"))
    case("I-FATAL", "a FATAL line", FE(ins_after("[R0546] flip core: anchored", "FATAL cores-stall wait=1234")), "STOP", "FATAL")
    case("I-WARN", "a WARNING flip-stall line", FE(ins_after("[R0546] flip core: anchored", "WARNING flip-stall: 50 fields unconsumed")), "STOP", "WARNING")
    case("I-SPAN", "WARNING flip-span", FE(ins_after("[R0546] flip core: anchored", "WARNING flip-span: a published buffer index outside the grant, no clean run, "
                                                     "nothing posted")), "STOP", "SPAN")
    case("I-FMIS-1", "fmis=1 on the last status line", F(st={END: {"fmis": 1}}), "STOP", "ECHO", {"fmis": "1"})
    case("I-FSTALL", "fstall=1 on the last status line", F(st={END: {"fstall": 1}}), "STOP", "FSTALL")
    case("I-MIX", "mix=1 on the last status line", F(st={END: {"mix": 1}}), "STOP", "MIX")
    case("I-THROTTLE", "throttled at t=50", F(st={50: {"thr": 0x50005}}), "STOP", "THROTTLED", also=RL)
    case("I-THROTTLE-30", "throttled at t=30 (before t=35): neither STOP nor rule L", F(st={30: {"thr": 0x50005}}), "PASS", "-")
    case("I-RATIO", "ratio 99 at t=50", F(st={50: {"ratio": 99}}), "STOP", "RATIO", {"t": "50"}, also=RL)
    case("I-TORN", "' flip: torn' at t=50", F(st={50: {"flip": "torn"}}), "STOP", "FLIP-TORN")
    case("I-REFUSED", "' flip: refused' at t=5", F(st={5: {"flip": "refused"}}), "STOP", "FLIP-REFUSED")
    case("I-FLIP-OFF", "' flip: off' at t=5", F(st={5: {"flip": "off"}}), "STOP", "FLIP-OFF")
    case("I-FLIPOFF", "in force 0 buffers, as the board prints it (no started line, no [R0582] line): STOP, and not the shipped grant under it",
         FE(lambda L: [l for l in L if not l.startswith(("[R0546] flip core: started", "[R0582] picture clean:"))], boot=BL["FLIPOFF"]), "STOP", "FLIP-OFF",
         {"nbuf": "0"}, also=("4 INVALID",))
    # rank 4: the grant
    case("I-TALL-PADDED", "TALL, granted width 796: PASS, R1 beside", F(boot=BL["TALL-PADDED"]), "PASS", "-", rep=("R1", "R2", "R3"))
    case("I-TALL-PADDED-H", "TALL, granted height 580", F(boot=BL["TALL-PADDED-H"]), "PASS", "-", rep=("R1", "R2", "R3"))
    case("I-TALL-N4", "TALL with n=4", F(boot=BL["TALL-N4"], n=4), "STOP", "TALL-BUT-N4", {"n": "4"})
    case("I-FELL-CONFIG", "784 x 512 (config.txt without max_framebuffer_height)", F(boot=BL["FELL-CONFIG"]), "INVALID", "NOT-TALLER", {"height": "512"})
    case("I-FELL-REFUSED", "the tall request refused", F(boot=BL["FELL-REFUSED"]), "INVALID", "NOT-TALLER")
    case("I-FELL-MID", "672 x 512", F(boot=BL["FELL-MID"]), "INVALID", "NOT-TALLER", {"width": "672"})
    case("I-FELL-STD", "640 x 512", F(boot=BL["FELL-STD"]), "INVALID", "NOT-TALLER", {"width": "640"})
    case("I-TALL-SHORT-H", "granted height 540", F(boot=BL["TALL-SHORT-H"]), "INVALID", "NOT-TALLER")
    case("I-FELL-SECOND", "NOT TALLER on the repeat (--second)", F(boot=BL["FELL-CONFIG"]), "STOP", "SECOND-INVALID NOT-TALLER", second=True)
    case("I-FELL-LEAD", "NOT TALLER and rule L violated at t=120: INVALID first, the FAIL under it", F(boot=BL["FELL-REFUSED"], st=lead(120, -5100, 70)),
         "INVALID", "NOT-TALLER", also=RL)
    # rank 5: his answers
    case("I-TEAR-YES", "tearing_seen yes", F(), "STOP", "TEAR", stmt=stmt_text({"tearing_seen": "yes"}))
    case("I-STUTTER", "stutter_or_flashing_seen yes", F(), "STOP", "STUTTER", stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    case("I-SOUND-NO", "picture_sound_usual no", F(), "STOP", "SOUND-NOT-USUAL", stmt=stmt_text({"picture_sound_usual": "no"}))
    case("I-FW-NO", "firmware_same no", F(), "STOP", "FW-CHANGED", stmt=stmt_text({"firmware_same": "no"}))
    case("I-ALL-FOUR", "all four answers showing harm", F(), "STOP", "TEAR + STUTTER + SOUND-NOT-USUAL + FW-CHANGED",
         stmt=stmt_text({"tearing_seen": "si", "stutter_or_flashing_seen": "yes", "picture_sound_usual": "no", "firmware_same": "no"}))
    # rank 6: rule L
    case("I-LEAD-6000", "lead -6000 at t=10", F(st=lead(10, -6000, 44)), "FAIL RULE-L", bw(10), {"t": "10", "lead": "-6000", "base_lead": "78", "base_late": "0"},
         lines=(r2(10, -6000, 44),))
    case("I-LEAD-120", "lead -5100 at t=120", F(st=lead(120, -5100, 60)), "FAIL RULE-L", bw(120), {"t": "120", "base_lead": "-50"})
    case("I-LEAD-200", "lead -5100 at t=200", F(st=lead(200, -5100)), "FAIL RULE-L", bw(200), {"t": "200"})
    case("I-LEAD-350", "lead -5100 at t=350", F(st=lead(350, -5100)), "FAIL RULE-L", bw(350), {"t": "350"})
    case("I-LEAD-360", "lead -5100 at t=360", F(st=lead(360, -5100)), "FAIL RULE-L", bw(360), {"t": "360"})
    case("I-LEAD-365", "lead -5100 at t=365 (the leg's last window)", F(st=lead(365, -5100)), "FAIL RULE-L", bw(365), {"t": "365"})
    case("I-LEAD-370", "lead -5100 at t=370: after the leg, information", F(st=lead(370, -5100)), "PASS", "-")
    case("I-LEAD-5000", "lead -5000 at t=10: the boundary holds", F(st=lead(10, -5000, 9)), "PASS", "-", lines=(r2(10, -5000, 9),))
    case("I-LEAD-5001", "lead -5001 at t=10", F(st=lead(10, -5001)), "FAIL RULE-L", bw(10), {"lead": "-5001"})
    case("I-LEAD-BOTH", "violations at t=120 then t=10: the first decides", F(st={**lead(120, -7000), **lead(10, -5500)}), "FAIL RULE-L", bw(10),
         {"t": "10", "lead": "-5500"})
    case("I-AFTER-MENU", "the menu opens at t=370, lead -9000 at t=375", F(menu_at=370, st=lead(375, -9000)), "PASS", "-", r2n=73)
    case("I-SHORT-LEG", "the menu opens at t=200", F(menu_at=200), "INVALID", "RULE-L-SHORT", {"leg_last": "200"}, r2n=40)
    case("I-TWO-MENUS", "the menu opened at t=200 and again at t=370, lead -6000 at t=250: the FIRST opening ends the leg",
         FE(lambda L: [x for l in L for x in ([l, "[R0564] menu opened at field 10010", "[R0564] menu closed at field 10040"] if l.startswith("[R0449 KS] t=200s ") else [l])],
            menu_at=370, st=lead(250, -6000)), "INVALID", "RULE-L-SHORT", {"leg_last": "200"})
    case("I-SHORT-LEG-LEAD", "the menu at t=200 and lead -6000 at t=100", F(menu_at=200, st=lead(100, -6000)), "FAIL RULE-L", bw(100))
    case("I-SHORT-SECOND", "the menu at t=200 on the repeat (--second)", F(menu_at=200), "STOP", "SECOND-INVALID RULE-L-SHORT", second=True)
    case("I-NO-120", "the status line t=120 missing (a required window)", FE(drop_status(120)), "INVALID", "RULE-L-SHORT", {"leg_last": "365"}, r2n=72)
    case("I-BASEMISSING", "the base absent: never a PASS; R2 reads base=none", F(st=lead(10, -1000, 3)), "BASE-ABSENT", "absent", opts={"base": absent},
         lines=("REPORTED: R2 t=10 lead=-1000 base=none diff=none late=3 base_late=none",))
    case("I-BASE-HASH", "the base with one byte changed", F(), "BASE-ABSENT", "sha256-differs", opts={"base": base_bad})
    case("I-BASEMISSING-LEAD", "the base absent and a violation at t=10", F(st=lead(10, -6000)), "FAIL RULE-L", "window t=10; BASE-ABSENT; structure NOT-GIVEN",
         opts={"base": absent})
    case("I-DIFFERS", "a violation with check_cck_structure.sh DIFFERS", F(st=lead(10, -6000)), "FAIL RULE-L", bw(10).replace("NOT-GIVEN", "DIFFERS"),
         opts={"cck": "DIFFERS"})
    case("I-BASE-R0580", "R0581's copy of R0580's capture given as the base: its sha256 is not R0582's", F(), "BASE-ABSENT", "sha256-differs",
         opts={"base": os.path.join(ROOT, "releases/R0581_Full_Height/tests/target/r0580_s2_f.log")})
    # rank 7: the statement
    case("I-NOSTMT", "no statement", F(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-MISSINGKEY", "firmware_same missing", F(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("firmware_same",)))
    case("I-BADKEY", "tearing_seen: forse", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"tearing_seen": "forse"}))
    case("I-R0582-KEY", "R0582's streaks_seen: an unknown key here", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("streaks_seen: no",)))
    case("I-WORDS", "prose in place of a key", F(), "NEEDS-KEY", "stutter_or_flashing_seen", stmt=stmt_text({"stutter_or_flashing_seen": "forse un poco"}))
    # precedence
    case("I-STUTTER+FAIL-L", "stutter yes and rule L violated at t=10: his answer first, the FAIL under it", F(st=lead(10, -6000)), "STOP", "STUTTER", also=RL,
         stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    case("I-NOSTMT+FAIL-L", "no statement and a violation: rule L first", F(st=lead(10, -6000, 44)), "FAIL RULE-L", bw(10), also=("7 NO-STATEMENT",), stmt=None)
    case("I-WRONG+STUTTER", "a wrong image with stutter: the image first", FE(retag("r0582-f")), "INVALID", "WRONG-IMAGE", also=("5 STOP",),
         stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    case("I-TEAR+NOTDRAINED", "tearing on an undrained capture: INVALID with his answer under it", FE(lambda L: L + ["[USBH] note t=999999 what=players #99"]),
         "INVALID", "LOG-NOT-DRAINED", also=("5 STOP",), stmt=stmt_text({"tearing_seen": "yes"}))
    case("I-SPAN+FAIL-L", "WARNING flip-span and a violation", FE(ins_after("[R0546] flip core: anchored", "WARNING flip-span: a published buffer index outside the "
         "grant, no clean run, nothing posted"), st=lead(10, -6000)), "STOP", "SPAN", also=RL)
    case("I-FELL+STUTTER", "NOT TALLER and stutter: the grant first", F(boot=BL["FELL-CONFIG"]), "INVALID", "NOT-TALLER", also=("5 STOP",),
         stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    return C


def structural(d):
    """the two readers share no function: neither names the other; each imports only its own R0582 reader (by path) and the standard modules"""
    bad = []
    a = open(os.path.join(d, "read_s1_r0561.py"), encoding="utf-8").read()
    b = open(os.path.join(d, "read_s1b_r0561.py"), encoding="utf-8").read()
    ca, cb = a.split('"""', 2)[2], b.split('"""', 2)[2]
    if re.search(r"read_s1b_r05\d\d", ca):
        bad.append("read_s1_r0561.py names a second reader")
    if re.search(r"\bread_s1_r05\d\d\b", cb):
        bad.append("read_s1b_r0561.py names a first reader")
    for me, src, ok in (("read_s1_r0561.py", ca, r"^import (hashlib|importlib\.util|os|re|sys)$"), ("read_s1b_r0561.py", cb, r"^import (hashlib|importlib\.util|sys)$")):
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
    table = argv[argv.index("--table") + 1] if "--table" in argv else None
    quiet = "--quiet" in argv
    A = load(os.path.join(d, "read_s1_r0561.py"), "r0561_read_s1")
    Bm = load(os.path.join(d, "read_s1b_r0561.py"), "r0561_read_s1b")
    consts = [(A.TAG, Bm.WANT), (A.RULE, Bm.WANT_RULE), (A.CAPTURE_END, Bm.END_T), (A.LEG_END, Bm.LEG_T), (A.LEG_NEED, Bm.NEED_T), (A.LEAD_MIN, Bm.LIMIT),
              (A.THR_FROM, Bm.THROTTLE_FROM), (A.RATIO_FROM, Bm.RATIO_AFTER), (A.N_BUF, Bm.BUFFERS), (A.TALL_H, Bm.TALL), (A.TALL_W, Bm.WIDE),
              (A.BASE_SHA, Bm.BASE_SHA256), (list(A.KEYS), Bm.ASK), (list(A.ORDER), Bm.LADDER), (list(A.KEYS), list(GOOD_STMT))]
    const_bad = [c for c in consts if c[0] != c[1]]
    fails = len(const_bad)
    if const_bad:
        print("[FAIL] the two readers' sheet constants differ: %s (the cases still run)" % const_bad)
    for bmsg in structural(d):
        print("[FAIL] structure: " + bmsg)
        fails += 1
    I82 = load(R0582_INJECT, "r0582_inject_s1_for_r0561")
    R80 = load(I82.R0580_INJECT, "r0580_inject_s1_for_r0561")
    X = R80.Fixtures()
    BL = I82.boot_lines()
    lits = I82.clean_literals()
    BW = base_third_parse()
    tmp = tempfile.mkdtemp(prefix="r0561_inj.", dir=os.environ.get("TMPDIR"))
    rows = []
    try:
        C = cases(X, I82, BL, tmp, lits, R80.BANNER_F, BW)
        for cid, what, build, ev, ec, dg, also, rep, stmt, second, opts, need, r2n in C:
            L, eol = build()
            cp = os.path.join(tmp, cid + ".log")
            open(cp, "w", encoding="latin-1").write("\n".join(L) + ("\n" if eol else ""))
            sp = None
            s = stmt_text() if stmt == "good" else stmt
            if s is not None:
                sp = os.path.join(tmp, cid + ".stmt.txt")
                open(sp, "w", encoding="utf-8").write(s)
            cck = opts.get("cck", "NOT-GIVEN")
            base = opts.get("base", os.path.join(d, "r0582_s1_f2.log"))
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
                if m.group(2) != ec:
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
                miss = [x for x in need if x not in va]
                if miss:
                    why.append("REPORTED line(s) absent: %s" % " / ".join(miss))
                n2 = sum(1 for x in va if x.startswith("REPORTED: R2 "))
                if r2n is not None and n2 != r2n:
                    why.append("%d R2 lines, declared %d" % (n2, r2n))
            ok = not why
            if ok and cid in ("I-GOOD", "I-LEAD-6000", "I-SECOND", "I-DIFFERS", "I-BASEMISSING", "I-STUTTER+FAIL-L", "I-R3-FLAT"):
                args = [cp] + ([sp] if sp else []) + (["--second"] if second else []) + ["--cck", cck, "--base", base]
                for rd in ("read_s1_r0561.py", "read_s1b_r0561.py"):
                    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(d, rd)] + args, capture_output=True, text=True)
                    if verdict_lines(r.stdout.split("\n")) != va:
                        ok = False
                        why.append("the command line of %s differs" % rd)
            head = va[0] if va else "(none)"
            rows.append("%s\t%s\t%s\t%s" % ("PASS" if ok else "FAIL", cid, head, " | ".join(x for x in va[1:] if x.startswith("ALSO APPLIES: ")) or "-"))
            if not ok or not quiet:
                print("  [%s] %s: %s -> %s%s" % ("PASS" if ok else "FAIL", cid, what, head if va == vb else "A %r / B %r" % (va[:3], vb[:3]),
                                               "" if ok else "   (declared: %s | %s %s also=%s rep=%s; %s)" % (ev, ec, dg, sorted(also), rep and sorted(rep), "; ".join(why))))
            fails += 0 if ok else 1
        print("inject_s1_r0561: %d cases; %s" % (len(C), "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
        if table:
            open(table, "w", encoding="utf-8").write("# inject_s1_r0561.py: result, case, VERDICT line, ALSO APPLIES lines\n" + "\n".join(rows) + "\n")
    finally:
        shutil.rmtree(tmp)          # the one directory mkdtemp made above
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
