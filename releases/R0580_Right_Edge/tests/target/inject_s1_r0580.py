#!/usr/bin/env python3
"""inject_s1_r0580.py - THE OWNER'S RULE 3 (2026-11-25), R0580's own (specs/right_edge.txt 9.3; R0579's inject_s1.py shape): every foreseen failure of the sitting S1
that a capture can show is INJECTED on the PC into a good log of each of its three boots, and BOTH readers (read_s1_r0580.py, read_s1b_r0580.py) must classify it as
declared and agree to the digit. Model in force: Opus 5.5. Written at Gate 3, before any capture of an R0580 image exists.

THE GOOD LOGS (spec 9.3: "fixtures are real committed captures with the lines produced by the real code and the status lines edited"):
  F, P   the REAL committed capture releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log (a flip-core image on Spooky Town, as R0579's
         inject_s1.py uses it): its head and its status lines (the grammar of a flip-core image's status line), edited to a good sitting (ratio 100, lead >= -4,000 or
         -1234, late 0, throttled 0, n=5, fstall=fmis=mix=0); its "[R0550] presented area:" line replaced by the line the REAL am_fb_rpi4_geom_print prints for the form
         (R0579's print_boot_lines_va.sh, through R0579's inject_s1.boot_lines(), imported); its loaded line's name made the card's Wb13_1.adf (the sha256, Spooky Town's,
         unchanged). F: the leg t = 5..150 with two [USBH] records, then State of the Art's swap block (the event lines in main.c's grammar, as R0579's fixture writes them;
         synthetic, declared), its window's status line at ratio 87 (D-16), the REWOUND line, State of the Art t = 5..310 (the last scene at 180, then the two minutes).
         P: the banner without USB tokens, the leg t = 5..280, no menu, no USB record.
  H      the REAL committed H capture releases/R0542_Denise_Core1_Board/tests/target/sitting_b1/01-h-sota.log (a board-hash cores image on State of the Art): its head
         and its 12 status lines (cycled, t and frame renumbered); its [BF] lines REGENERATED, one per field 0..NF-1, from the NEW golden's frame hash and line count with
         the FNV-1a 64 check word computed as board_hash.c computes it (the readers verify it); its [BH]/[BI] lines left out (the readers do not read them;
         tools/board_compare.sh does, on the real capture).
  THE STATEMENT  every key as expected (spec 9.2) and a note.
  S2     (Gate 3 round 2, sitting plan and spec revision 5.3) the I-S2-* cases: the same fixtures with the F leg to t = 365..380 and the P capture to t = 485..490, read
         with --s2 (opts s2); row 6S's boundaries (t = 30 / 35, 365, 485, -5,000 / -5,001, ratio 101 / 99) and S1's reading of an S2 capture.

Usage: python3 -I -B inject_s1_r0580.py [--readers DIR] [--quiet]      exit 0 iff every case reads as declared in both readers and they agree to the digit;
       --readers DIR reads read_s1_r0580.py / read_s1b_r0580.py from DIR (mutate_read_s1_r0580.sh)
"""
import importlib.util
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
BASE_F = os.path.join(ROOT, "releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log")
BASE_H = os.path.join(ROOT, "releases/R0542_Denise_Core1_Board/tests/target/sitting_b1/01-h-sota.log")
R0579_INJECT = os.path.join(ROOT, "releases/R0579_Visible_Area/tests/target/inject_s1.py")
GOLDEN = os.path.join(ROOT, "golden/state_of_the_art/manifest.txt")
HASHES = os.path.join(HERE, "sota_hashes_r0580.txt")
TOK = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on"
BANNER_F = "=== Aminds IMAGE: r0580-f [%s usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf] ===" % TOK
BANNER_P = "=== Aminds IMAGE: r0580-p [%s ext-drives=on disk=Wb13_1.adf] ===" % TOK
BANNER_H = ("=== Aminds IMAGE: r0580-h [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on ext-drives=on disk=State of the Art (Spaceballs).adf "
            "board-hash=on id=0000000000000000000000000000000000000000] ===")
XD_ABSENT = "[XD] drives.txt: absent - profile a500_pal"
REWOUND_LINE ="[R0449 KS] MACHINE TIME REWOUND (reset): t= and the status window restart from here; the governor re-anchors on its next field"
SOTA = "State of the Art (Spaceballs).adf"
GOOD_STMT = {"sota_right_strokes_shown": "yes", "right_strip_wrong": "no", "tearing_seen": "no", "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no",
             "firmware_same": "yes"}


def load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def fnv(s):
    h = 0xcbf29ce484222325
    for b in s.encode("latin-1"):
        h = ((h ^ b) * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return "%016x" % h


def bf_line(n, h, lines):
    t = "[BF] %d %s %d" % (n, h, lines)
    return t + " " + fnv(t)


def hash_sets():
    new, lines = {}, {}
    for l in open(GOLDEN, encoding="latin-1"):
        if l.startswith("F "):
            p = l.split()
            new[int(p[1])] = p[2]
            lines[int(p[1])] = int(p[5])
    old, b30, meta = dict(new), dict(new), {}
    for l in open(HASHES, encoding="latin-1"):
        if l.startswith("#="):
            k, v = l[2:].strip().split(" ", 1)   # [TA-22: as read_s1_r0580.py's]
            meta[k] = v.strip()
        elif l.strip() and not l.startswith("#"):
            n, o, b = l.split()
            if o != "-":
                old[int(n)] = o
            if b != "-":
                b30[int(n)] = b
    return new, old, b30, lines, {k: (int(v) if v.isdigit() else v) for k, v in meta.items()}


def edit_status(l, t, frame, ed):
    l = re.sub(r"^\[R0449 KS\] t=\d+s frame=\d+ ", "[R0449 KS] t=%ds frame=%d " % (t, frame), l)
    l = re.sub(r" ratio=\d+ ", " ratio=%d " % ed.get("ratio", 100), l, count=1)
    m = re.search(r" lead_min_us=(-?\d+|none) late=\d+", l)
    lead = int(m.group(1)) if m and m.group(1) != "none" else -1234
    lead = ed.get("lead", lead if lead >= -4000 else -1234)
    l = re.sub(r" lead_min_us=(-?\d+|none) late=\d+", " lead_min_us=%d late=%d" % (lead, ed.get("late", 0)), l, count=1)
    l = re.sub(r" throttled=0x[0-9A-Fa-f]+", " throttled=0x%08x" % ed.get("thr", 0), l, count=1)
    if " flip: on n=" in l:
        l = re.sub(r" flip: on n=\d+", " flip: on n=%d" % ed.get("n", 5), l, count=1)
        for nm in ("fstall", "fmis", "mix"):
            l = re.sub(r" %s=\d+" % nm, " %s=%d" % (nm, ed.get(nm, 0)), l, count=1)
        if ed.get("flip"):
            l = re.sub(r" flip: on n=\d+ .*? fstkhw=\d+", " flip: " + ed["flip"], l, count=1)
    if "extra" in ed:
        l = l + ed["extra"]
    return l


class Fixtures:
    def __init__(self):
        L = open(BASE_F, encoding="latin-1").read().split("\n")
        k0 = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        self.head = [l.replace("grant ok (virt_h=2560)", "grant ok (virt_h=3072)").replace("loaded spooky_town_fixed.adf ", "loaded Wb13_1.adf ") for l in L[1:k0]]
        assert any(l.startswith("[R0463] storage: loaded Wb13_1.adf ") for l in self.head)
        self.r0550 = next(l for l in L if l.startswith("[R0550] presented area:"))
        self.tpl = [l for l in L if l.startswith("[R0449 KS] t=")]
        H = open(BASE_H, encoding="latin-1").read().split("\n")
        b = next(i for i, l in enumerate(H) if l.startswith("=== Aminds IMAGE: "))
        k1 = next(i for i, l in enumerate(H) if l.startswith("[R0449 KS] t="))
        # G3-F9 / TA-24: the R0542 capture predates the drives; an R0580 H capture prints ADR-0092 D2.7's line once before the first step (R0579's F capture:
        # after the banner). The run sheet removes drives.txt for boot 1, so the fixture carries the absent form.
        self.hhead = [l for l in H[b + 1:k1] if not l.startswith("[B")] + [XD_ABSENT]
        self.htpl = [l for l in H if l.startswith("[R0449 KS] t=")]
        self.k = 0
        self.new, self.old, self.b30, self.lines, self.meta = hash_sets()

    def st(self, tpl, t, frame, ed):
        l = tpl[self.k % len(tpl)]
        self.k += 1
        return edit_status(l, t, frame, ed)

    def f(self, boot, leg_end=150, sota_end=310, menu_at=None, st=None, n=5, rec_end=False, order="good"):
        st = st or {}
        out = [BANNER_F] + [boot if l.startswith("[R0550] presented area:") else l for l in self.head]
        frame = 0
        for t in range(5, leg_end + 1, 5):
            frame += 250
            ed = dict(st.get((0, t), {})); ed.setdefault("n", n)
            out.append(self.st(self.tpl, t, frame, ed))
            if t in (5, 10):
                out.append("[USBH] dev t=%d slot=%d id=%d addr=%d speed=fs root=1 route=0x00004 parent=0.4 vid=0x0079 pid=0x181c bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #%d"
                           % (t * 1000 + 21, t // 5 + 1, t // 5 + 1, t // 5 + 1, t // 5))
            if menu_at is not None and t == menu_at:
                out += ["[R0564] menu opened at field %d" % (t * 50 + 10), "[R0564] menu closed at field %d" % (t * 50 + 40)]
        blk = {"open": "[R0564] menu opened at field %d" % (frame + 5), "req": "[R0479] disk change requested: %s" % SOTA,
               "eject": "[R0529] eject at field %d" % (frame + 100),
               "loaded": "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=793626us sha256=%s" % (SOTA, "5c" * 32),
               "empty": "[R0529] the drive stays empty for 100 fields: %s is inserted at field %d" % (SOTA, frame + 200),
               "closed": "[R0564] menu closed at field %d" % (frame + 101),
               "insert": "[R0529] insert at field %d: %s (100 fields empty) insert_us=4817" % (frame + 200, SOTA),
               "inserted": "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % SOTA}
        sw = {"ratio": 87, "n": n}
        sw.update(st.get((0, leg_end + 5), {}))
        blk["status"] = self.st(self.tpl, leg_end + 5, frame + 250, sw)
        blk["reset"] = REWOUND_LINE
        blk["reset2"] = REWOUND_LINE
        orders = {"good": ("open", "req", "eject", "loaded", "empty", "closed", "insert", "inserted", "status", "reset"),
                  "empty": ("open", "req", "eject", "loaded", "empty", "status", "closed", "reset", "insert", "inserted"),
                  "before": ("open", "req", "eject", "reset", "loaded", "empty", "closed", "insert", "inserted", "status"),
                  "noinserted": ("open", "req", "eject", "loaded", "empty", "closed", "insert", "status", "reset"),
                  "noloaded": ("open", "req", "eject", "empty", "closed", "insert", "inserted", "status", "reset"),
                  "noreset": ("open", "req", "eject", "loaded", "empty", "closed", "insert", "inserted", "status"),
                  "beforeafter": ("open", "req", "eject", "reset2", "loaded", "empty", "closed", "insert", "inserted", "status", "reset")}
        out += [blk[x] for x in orders[order]]
        frame = 0
        for t in range(5, sota_end + 1, 5):
            frame += 250
            ed = dict(st.get((1, t), {})); ed.setdefault("n", n)
            out.append(self.st(self.tpl, t, frame, ed))
        if rec_end:
            out.append("[USBH] note t=%d what=players n=1 m=1 d0=4 d1=0 p2=0 #99" % 999999)
        return out

    def p(self, boot, end=280, menu_at=None, st=None, n=5, banner=BANNER_P):
        st = st or {}
        out = [banner] + [boot if l.startswith("[R0550] presented area:") else l for l in self.head]
        frame = 0
        for t in range(5, end + 1, 5):
            frame += 250
            ed = dict(st.get(t, {})); ed.setdefault("n", n)
            out.append(self.st(self.tpl, t, frame, ed))
            if menu_at is not None and t == menu_at:
                out += ["[R0564] menu opened at field %d" % (t * 50 + 10), "[R0564] menu closed at field %d" % (t * 50 + 40)]
        return out

    def h(self, nf=None, hashes=None, st=None, cut_at=None):
        st = st or {}
        nf = nf if nf is not None else self.meta["H_NEED"] + 250
        hs = hashes or self.new
        out = [BANNER_H] + self.hhead
        t = 0
        for n in range(nf):
            out.append(bf_line(n, hs[n], self.lines[n]))
            if n % 250 == 249:
                t += 5
                out.append(self.st(self.htpl, t, n + 1, st.get(t, {})))
        return out


def stmt_text(over=None, drop=(), extra=()):
    d = dict(GOOD_STMT)
    d.update(over or {})
    return "\n".join(["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]) + "\n"


def cases(X, B):
    W = B["WIDE"]
    C = []
    M = X.meta

    def case(cid, kind, what, build, ev, ec, digits=None, stmt="good", second=False, opts=None):
        C.append((cid, kind, what, build, ev, ec, digits or {}, stmt, second, opts or {}))

    def F(**kw):
        return lambda: (X.f(kw.pop("boot", W), **kw), True)

    def FE(fn, **kw):
        return lambda: (fn(X.f(kw.pop("boot", W), **kw)), True)

    def FN(fn, **kw):
        return lambda: (fn(X.f(kw.pop("boot", W), **kw)), False)

    def P(**kw):
        return lambda: (X.p(kw.pop("boot", W), **kw), True)

    def PE(fn, **kw):
        return lambda: (fn(X.p(kw.pop("boot", W), **kw)), True)

    def PN(fn, **kw):
        return lambda: (fn(X.p(kw.pop("boot", W), **kw)), False)

    def H(**kw):
        return lambda: (X.h(**kw), True)

    def HE(fn, **kw):
        return lambda: (fn(X.h(**kw)), True)

    def HN(fn, **kw):
        return lambda: (fn(X.h(**kw)), False)

    def ins_after(prefix, new):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith(prefix))
            return L[:k + 1] + [new] + L[k + 1:]
        return f

    def retag(old, new):
        return lambda L: [l.replace("IMAGE: %s [" % old, "IMAGE: %s [" % new) for l in L]

    def no_id(L):
        return [l for l in L if not l.startswith("=== Aminds IMAGE: ")]

    def two_id(L):
        return L[:1] + L[:1] + L[1:]

    def trunc(L):
        L = list(L)
        L[-1] = L[-1][:80]
        return L

    def stopped(code):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=60s"))
            return L[:k] + ["", "*** R0449: the Kickstart stage STOPPED (code %d) - send the whole capture, do not interpret it. Halting. ***" % code]
        return f

    def not_spooky(L):
        return [re.sub(r"(storage: loaded Wb13_1\.adf .*sha256=)[0-9a-f]{64}", lambda m: m.group(1) + "ab" * 32, l) for l in L]

    def no_leg(L):   # the menu opened before the first status line: no window in the leg
        k = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        return L[:k] + ["[R0564] menu opened at field 2", "[R0564] menu closed at field 9"] + L[k:]

    # ---------------- F (boot 2) ----------------
    case("I-GOOD", "f", "all as expected (WIDE 784, n=5, rule L held through 150, the swap window's ratio 87 listed)", F(), "PASS", "-", {"width": "784", "leg_last": "150"})
    case("I-NOID", "f", "no image identity line", FE(no_id), "INVALID", "NO-ID")
    case("I-TWOID", "f", "the identity line twice", FE(two_id), "INVALID", "TWO-ID", {"count": "2"})
    case("I-OLDTAG-R0577", "f", "the R0577 tag", FE(retag("r0580-f", "r0577-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0577-f"})
    case("I-OLDTAG-R0579", "f", "the R0579 tag (the base's)", FE(retag("r0580-f", "r0579-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0579-f"})
    case("I-OLDTAG-P", "f", "the P image's tag on the F capture", FE(retag("r0580-f", "r0580-p")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-p"})
    case("I-TRUNC", "f", "the capture ends inside the last status line", FN(trunc), "INVALID", "TRUNCATED")
    case("I-NOTDRAINED", "f", "a [USBH] ring record after the last status line", F(rec_end=True), "INVALID", "LOG-NOT-DRAINED", {"status_after_last_record": "0"})
    case("I-NOTDRAINED-CUT", "f", "the capture ends inside a ring record", FN(lambda L: L + ["[USBH] rdesc t=384057 slot=2 if=1 off=96 len=177 hex=00250119"]),
         "INVALID", "LOG-NOT-DRAINED")
    case("I-ORDER", "f", "a disk change out of order: another title chosen before State of the Art",
         FE(lambda L: (lambda k: L[:k] + ["[R0479] disk change requested: Wb13_mio.adf"] + L[k:])(next(i for i, l in enumerate(L) if l.startswith("[R0479] disk change requested: ")))),
         "INVALID", "ORDER", {"chosen": "2"})
    case("I-ORDER-WRONG", "f", "the wrong diskette chosen", FE(lambda L: [l.replace(SOTA, "TOKI.ADF") for l in L]), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NORESET", "f", "no Ctrl-Amiga-Amiga after the load", F(order="noreset"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NOLOADED", "f", "no loaded line", F(order="noloaded"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-NOINSERTED", "f", "no inserted line", F(order="noinserted"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-BEFORE", "f", "the only reset before the load", F(order="before"), "INVALID", "ORDER", {"chosen": "1"})
    case("I-ORDER-RESET-IN-EMPTY", "f", "the reset inside the 100 empty fields, before 'inserted' (R0579 D-17)", F(order="empty"), "PASS", "-", {"leg_last": "150"})
    case("I-ORDER-BEFORE-AND-AFTER", "f", "a reset before the load and one after 'inserted'", F(order="beforeafter"), "PASS", "-")
    case("I-LAST-SCENE", "f", "the log ends at State of the Art's t=100", F(sota_end=100), "INVALID", "LAST-SCENE", {"last_t": "100"})
    case("I-NOTSPOOKY-F", "f", "the boot diskette is not Spooky Town (another sha256)", FE(not_spooky), "INVALID", "NOT-SPOOKY")
    case("I-SECOND", "f", "a second invalid capture (I-NOID again, --second)", FE(no_id), "STOP", "SECOND-INVALID NO-ID", second=True)
    case("I-INITFAIL", "f", "the init failure, nothing after",
         FE(lambda L: L[:next(i for i, l in enumerate(L) if l.startswith("[R0579] presented area:"))] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."]),
         "STOP", "INIT-FAILED")
    case("I-STAGE-STOPPED", "f", "the stage stopped (code 3) at t=60", FE(stopped(3)), "STOP", "STAGE-STOPPED", {"code": "3"})
    case("I-RINGOVF", "f", "Denise's ring overflow: the step's capacity status stops the stage (code 5, the only form a board prints)", FE(stopped(5)), "STOP", "DENISE-RING",
         {"code": "5"})
    case("I-RINGOVF-ROWS", "f", "rows_dropped=3 on a status line (spec 9.3's form; no board line prints it today, G3-F4)", F(st={(0, 40): {"extra": " rows_dropped=3"}}),
         "STOP", "DENISE-RING", {"rows_dropped": "3"})
    case("I-FATAL", "f", "a FATAL line", FE(ins_after("[R0479] inserted: ", "FATAL cores-stall wait=1234")), "STOP", "FATAL")
    case("I-WARN", "f", "a WARNING line", FE(ins_after("[R0479] inserted: ", "WARNING flip-stall pending=3")), "STOP", "WARNING")
    case("I-THROTTLE", "f", "throttled=0x00050005 at SotA's t=20", F(st={(1, 20): {"thr": 0x50005}}), "STOP", "THROTTLED")
    case("I-RATIO", "f", "ratio=97 at SotA's t=100", F(st={(1, 100): {"ratio": 97}}), "STOP", "RATIO", {"t": "100"})
    case("I-FSTALL", "f", "fstall=2 on the last status line", F(st={(1, 310): {"fstall": 2}}), "STOP", "FSTALL")
    case("I-MIX", "f", "mix=3 on the last status line", F(st={(1, 310): {"mix": 3}}), "STOP", "MIX")
    case("I-FMIS", "f", "fmis=1 on the last status line", F(st={(1, 310): {"fmis": 1}}), "STOP", "FMIS")
    case("I-TORN", "f", "' flip: torn' at SotA's t=50", F(st={(1, 50): {"flip": "torn"}}), "STOP", "FLIP-TORN")
    case("I-REFUSED", "f", "' flip: refused' at the leg's t=5", F(st={(0, 5): {"flip": "refused"}}), "STOP", "FLIP-REFUSED")
    case("I-MID", "f", "the area line in MID form (R0579's MID-REFUSED)", F(boot=B["MID-REFUSED"]), "NOT WIDENED", "MID-REFUSED; then PASS")
    case("I-STD", "f", "the area line in STD form (R0579's STD-2)", F(boot=B["STD-2"]), "NOT WIDENED", "STD-2; then PASS")
    case("I-MID-STROKES-NO", "f", "NOT WIDENED and sota_right_strokes_shown no: not read (the strokes cannot show)", F(boot=B["MID-SHORT"]), "NOT WIDENED", "MID-SHORT; then PASS",
         stmt=stmt_text({"sota_right_strokes_shown": "no"}))
    case("I-MID-STRIP-YES", "f", "NOT WIDENED and right_strip_wrong yes: not read (G3-F5)", F(boot=B["MID-SHORT"]), "NOT WIDENED", "MID-SHORT; then PASS",
         stmt=stmt_text({"right_strip_wrong": "yes"}))
    case("I-MID-LEAD", "f", "MID and rule L violated at t=10: the reading carried", F(boot=B["MID-SHORT"], st={(0, 10): {"lead": -6000}}), "NOT WIDENED",
         "MID-SHORT; then FAIL RULE-L window t=10; structure SAME", {"t": "10"})
    case("I-PADDED", "f", "WIDE with granted width 796", F(boot=B["WIDE-PADDED"]), "REPORTED WIDE-PADDED; PASS", "-", {"width": "796", "offset": "6"})
    case("I-WIDE-N4", "f", "WIDE with n=4", F(boot=B["WIDE-N4"], n=4), "STOP", "WIDE-BUT-N4", {"n": "4", "width": "784"})
    case("I-NOLINE", "f", "no area line", FE(lambda L: [l for l in L if not l.startswith("[R0579] presented area:")]), "INVALID", "BOOT-LINE-MISSING")
    case("I-R0550-LINE", "f", "the R0550 area line in its place", F(boot=X.r0550), "INVALID", "WRONG-IMAGE", {"tag": "R0550-line"})
    case("I-LEAD-6000", "f", "lead_min_us -6,000 at t=10", F(st={(0, 10): {"lead": -6000, "late": 2}}), "FAIL RULE-L", "window t=10; structure SAME",
         {"t": "10", "lead": "-6000", "late": "2"})
    case("I-LEAD-5001", "f", "-5,001 at t=10 (the threshold)", F(st={(0, 10): {"lead": -5001}}), "FAIL RULE-L", "window t=10; structure SAME", {"lead": "-5001"})
    case("I-LEAD-5000", "f", "-5,000 at t=10 (the floor holds)", F(st={(0, 10): {"lead": -5000}}), "PASS", "-")
    case("I-LEAD-120", "f", "-5,100 at t=120, late 70, T_F = 55 in the fixture", F(st={(0, 120): {"lead": -5100, "late": 70}}), "FAIL RULE-L, NOT ATTRIBUTED",
         "window t=120; structure SAME", {"t": "120", "lead": "-5100", "late": "70"}, opts={"tf": 55})
    case("I-LEAD-120-READ", "f", "the same window with T_F = 125", F(st={(0, 120): {"lead": -5100, "late": 70}}), "FAIL RULE-L", "window t=120; structure SAME",
         {"t": "120"}, opts={"tf": 125})
    case("I-LEAD-125", "f", "-5,100 at t=125 with the default T_F (125): attributable", F(st={(0, 125): {"lead": -5100}}), "FAIL RULE-L", "window t=125; structure SAME")
    case("I-LEAD-130", "f", "-5,100 at t=130 with the default T_F (125): NOT ATTRIBUTED", F(st={(0, 130): {"lead": -5100}}), "FAIL RULE-L, NOT ATTRIBUTED",
         "window t=130; structure SAME", {"t": "130"})
    case("I-DIFFERS", "f", "check_cck_structure.sh DIFFERS and a violated window at t=10", F(st={(0, 10): {"lead": -6000}}), "FAIL RULE-L", "window t=10; structure DIFFERS",
         opts={"cck": "DIFFERS"})
    case("I-RATIO-LEG", "f", "ratio 98 at the leg's t=25 (before t=30: rule L's)", F(st={(0, 25): {"ratio": 98}}), "FAIL RULE-L", "window t=25; structure SAME", {"ratio": "98"})
    case("I-LEAD-AFTER-MENU", "f", "-60,000 at SotA's t=200, after the menu opened", F(st={(1, 200): {"lead": -60000}}), "PASS", "-")
    case("I-SHORT-LEG", "f", "the menu opened at t=90", F(menu_at=90), "INVALID", "RULE-L-SHORT", {"leg_last": "90"})
    case("I-LEG-125", "f", "the menu opened at t=125: the leg reaches 125", F(menu_at=125), "PASS", "-", {"leg_last": "125"})
    case("I-SHORT-LEG-120", "f", "the menu opened at t=120 (the leg must reach 125)", F(menu_at=120), "INVALID", "RULE-L-SHORT", {"leg_last": "120"})
    case("I-FATAL-AND-LEAD", "f", "a FATAL line AND rule L violated at t=10: row 3 before row 6", FE(ins_after("[R0479] inserted: ", "FATAL cores-stall wait=1"),
         st={(0, 10): {"lead": -6000}}), "STOP", "FATAL")
    case("I-THROTTLE-LEG", "f", "throttled in the leg (t=40): row 3 before rule L", F(st={(0, 40): {"thr": 0x4}}), "STOP", "THROTTLED")
    case("I-NOTDRAINED-AND-LEAD", "f", "the log not drained AND rule L violated: row 1 first", F(rec_end=True, st={(0, 10): {"lead": -6000}}), "INVALID", "LOG-NOT-DRAINED")
    case("I-NOLEG", "f", "no Spooky Town leg: the menu opened before the first window", FE(no_leg), "INVALID", "NO-LEG")
    case("I-NOSTMT", "f", "no statement", F(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-STMT-MISSINGKEY", "f", "firmware_same missing", F(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("firmware_same",)))
    case("I-BADKEY", "f", "a key outside its words (tearing_seen: forse)", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"tearing_seen": "forse"}))
    case("I-BADKEY-NAME", "f", "an unknown key", F(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("colours_ok: yes",)))
    case("I-WORDS", "f", "prose in place of a key", F(), "NEEDS-KEY", "sota_right_strokes_shown",
         stmt=stmt_text({"sota_right_strokes_shown": "si', mi sembra di si"}))
    case("I-STROKES-NO", "f", "sota_right_strokes_shown no", F(), "PARTIAL", "STROKES", stmt=stmt_text({"sota_right_strokes_shown": "no"}))
    case("I-STRIP-YES", "f", "right_strip_wrong yes", F(), "PARTIAL", "RIGHT-STRIP", stmt=stmt_text({"right_strip_wrong": "yes"}))
    case("I-STRIP-AND-STUTTER", "f", "right_strip_wrong yes AND stutter yes: row 8 before row 9", F(), "PARTIAL", "RIGHT-STRIP",
         stmt=stmt_text({"right_strip_wrong": "yes", "stutter_or_flashing_seen": "yes"}))
    for k, v, c in (("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"), ("firmware_same", "no", "FW-CHANGED"),
                    ("picture_sound_usual", "no", "SOUND-NOT-USUAL")):
        case("I-%s" % {"STUTTER": "STUTTER", "TEAR": "TEAR", "FW-CHANGED": "FW-NO", "SOUND-NOT-USUAL": "SOUND-NO"}[c], "f", "%s: %s" % (k, v), F(), "STOP", c,
             stmt=stmt_text({k: v}))
    case("I-SI", "f", "his 'si' reads yes", F(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "sota_right_strokes_shown": "Sì"}))

    # ---------------- P (boot 3) ----------------
    case("I-P-GOOD", "p", "banner r0580-p, area line, Spooky Town, no menu, 280 s, every window good", P(), "PASS (P)", "-", {"leg_last": "280", "width": "784"})
    case("I-P-NOID", "p", "no banner", PE(no_id), "INVALID", "NO-ID")
    case("I-P-TWOID", "p", "the banner twice", PE(two_id), "INVALID", "TWO-ID")
    case("I-P-OLDTAG-R0575", "p", "the r0575 tag", PE(retag("r0580-p", "r0575-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0575-f"})
    case("I-P-OLDTAG-R0577", "p", "the r0577 tag", PE(retag("r0580-p", "r0577-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0577-f"})
    case("I-P-OLDTAG-F", "p", "r0580-f on the P capture", PE(retag("r0580-p", "r0580-f")), "INVALID", "WRONG-IMAGE", {"tag": "r0580-f"})
    case("I-P-TRUNC", "p", "the capture cut before t=150 (last status t=140)", P(end=140), "INVALID", "TRUNCATED", {"last_t": "140"})
    case("I-P-TRUNC-LINE", "p", "the capture ends inside a status line", PN(trunc), "INVALID", "TRUNCATED")
    case("I-P-NOTDRAINED", "p", "the two-minute wait not done: the log ends at t=200", P(end=200), "INVALID", "LOG-NOT-DRAINED", {"last_t": "200"})
    case("I-P-NOTDRAINED-CUT", "p", "the capture ends inside a non-status line", PN(lambda L: L + ["[R0449 KS] LED: CIA-A PA1 pin 1->0 at fr"]), "INVALID", "LOG-NOT-DRAINED")
    case("I-P-FATAL", "p", "a FATAL line", PE(ins_after("[R0449 KS] t=100s", "FATAL cores-stall wait=99")), "STOP", "FATAL")
    case("I-P-WARN", "p", "a WARNING line", PE(ins_after("[R0449 KS] t=100s", "WARNING flip-stall pending=3")), "STOP", "WARNING")
    case("I-P-THROTTLE", "p", "throttled at t=200", P(st={200: {"thr": 0x4}}), "STOP", "THROTTLED")
    case("I-P-RATIO", "p", "ratio 95 at t=200", P(st={200: {"ratio": 95}}), "STOP", "RATIO", {"t": "200"})
    case("I-P-FSTALL", "p", "fstall=1 on the last status line", P(st={280: {"fstall": 1}}), "STOP", "FSTALL")
    case("I-P-MIX", "p", "mix=2 on the last status line", P(st={280: {"mix": 2}}), "STOP", "MIX")
    case("I-P-RINGOVF", "p", "the stage stopped with code 5", PE(stopped(5)), "STOP", "DENISE-RING", {"code": "5"})
    case("I-P-LEAD-6000", "p", "-6,000 at t=10", P(st={10: {"lead": -6000}}), "FAIL RULE-L-PICO", "window t=10; structure base SAME, r0579-arm SAME", {"t": "10"})
    case("I-P-LEAD-120", "p", "-5,100 at t=120, late 70", P(st={120: {"lead": -5100, "late": 70}}), "FAIL RULE-L-PICO, NOT ATTRIBUTED",
         "window t=120; structure base SAME, r0579-arm SAME", {"t": "120", "late": "70"})
    case("I-P-LEAD-45", "p", "-5,100 in the window ending at t=45", P(st={45: {"lead": -5100}}), "FAIL RULE-L-PICO", "window t=45; structure base SAME, r0579-arm SAME")
    case("I-P-LEAD-50", "p", "-5,100 in the window ending at t=50", P(st={50: {"lead": -5100}}), "FAIL RULE-L-PICO, NOT ATTRIBUTED",
         "window t=50; structure base SAME, r0579-arm SAME")
    case("I-P-SHORT", "p", "the menu opened at t=90: the last leg window before t=125", P(menu_at=90), "INVALID", "RULE-L-SHORT", {"leg_last": "90"})
    case("I-P-MID", "p", "the area line in MID form: reported, rule L read", P(boot=B["MID-REFUSED"]), "NOT WIDENED", "MID-REFUSED; then PASS (P)")
    case("I-P-STD", "p", "the area line in STD form, rule L violated at t=10: reported and read", P(boot=B["STD-2"], st={10: {"lead": -6000}}), "NOT WIDENED",
         "STD-2; then FAIL RULE-L-PICO window t=10; structure base SAME, r0579-arm SAME")
    case("I-P-NOTSPOOKY", "p", "the boot diskette is not Spooky Town", PE(not_spooky), "INVALID", "NOT-SPOOKY")
    case("I-P-DIFFERS", "p", "check_cck_structure.sh DIFFERS on the P image and a violated window", P(st={10: {"lead": -6000}}), "FAIL RULE-L-PICO",
         "window t=10; structure base DIFFERS, r0579-arm SAME", opts={"cck": "DIFFERS"})
    case("I-P-R0579-DIFFERS", "p", "the R0579-arm verdict DIFFERS and a violated window", P(st={10: {"lead": -6000}}), "FAIL RULE-L-PICO",
         "window t=10; structure base SAME, r0579-arm DIFFERS", opts={"cck79": "DIFFERS"})
    case("I-P-AFTER-MENU", "p", "a menu at t=200 and -60,000 after it: information", P(menu_at=200, st={205: {"lead": -60000}}), "PASS (P)", "-", {"leg_last": "200"})

    # ---------------- H (boot 1) ----------------
    nf = M["H_NEED"] + 250
    case("I-H-GOOD", "h", "every [BF] equal to the new golden through H_NEED + 250", H(), "PASS (H)", "-", {"fields": str(nf)})
    case("I-H-NOID", "h", "no banner", HE(no_id), "INVALID", "NO-ID")
    case("I-H-TWOID", "h", "the banner twice", HE(two_id), "INVALID", "TWO-ID")
    case("I-H-OLDTAG", "h", "the R0563 H tag", HE(retag("r0580-h", "r0563-bench-h")), "INVALID", "WRONG-IMAGE", {"tag": "r0563-bench-h"})
    case("I-H-NOHASH", "h", "r0580-h without board-hash", HE(lambda L: [L[0].replace(" board-hash=on id=", " id=")] + L[1:]), "INVALID", "WRONG-IMAGE")
    case("I-H-TRUNC", "h", "the capture ends inside a status line", HN(lambda L: L[:max(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))] + ["[R0449 KS] t=1"]),
         "INVALID", "TRUNCATED")
    case("I-ORACLE-SHORT", "h", "the H capture ends before H_NEED (the stage the sheet names)", H(nf=M["H_NEED"] - 10), "INVALID", "SHORT-CAPTURE",
         {"need": str(M["H_NEED"])})
    case("I-H-BADCHECK", "h", "a [BF] line with a wrong check word before H_NEED: the run ends there", HE(lambda L: [
        (l[:-16] + "0000000000000000") if l.startswith("[BF] %d " % (M["H_NEED"] // 2)) else l for l in L]), "INVALID", "SHORT-CAPTURE",
        {"fields": str(M["H_NEED"] // 2)})

    def mismatch(n):
        def f(L):
            return [bf_line(n, "0123456789abcdef", X.lines[n]) if l.startswith("[BF] %d " % n) else l for l in L]
        return f
    case("I-ORACLE-MISMATCH", "h", "one board field hash differing from the new golden's at field 3529", HE(mismatch(3529)), "FAIL ORACLE", "field 3529", {"field": "3529"})
    case("I-ORACLE-MISMATCH-0", "h", "field 0 differing", HE(mismatch(0)), "FAIL ORACLE", "field 0", {"field": "0"})
    case("I-ORACLE-OLD", "h", "the board hashes equal the OLD golden's (the pre-R0580 window)", H(hashes=X.old), "INVALID", "WRONG-BEHAVIOUR", {"field": str(M["FIRST_OLD"])})
    case("I-ORACLE-B30", "h", "the board hashes equal the B = 30 decomposition build's", H(hashes=X.b30), "FAIL ORACLE", "WRONG PICTURE-END CONSTANT", {"field": str(M["F_B30"])})
    case("I-ORACLE-SHORT-AND-MISMATCH", "h", "a mismatch at field 100 AND the capture short: row 1 before row 4", HE(mismatch(100), nf=M["H_NEED"] - 10), "INVALID",
         "SHORT-CAPTURE")
    case("I-ORACLE-MISMATCH-LAST", "h", "the last field before H_NEED differing", HE(mismatch(M["H_NEED"])), "FAIL ORACLE", "field %d" % M["H_NEED"])
    case("I-H-FATAL", "h", "a FATAL line", HE(ins_after("[R0449 KS] t=20s", "FATAL cores-stall wait=7")), "STOP", "FATAL")
    case("I-H-THROTTLE", "h", "throttled at t=20", H(st={20: {"thr": 0x50005}}), "STOP", "THROTTLED")
    case("I-H-RATIO", "h", "ratio 90 at t=40", H(st={40: {"ratio": 90}}), "STOP", "RATIO", {"t": "40"})
    case("I-H-RINGOVF", "h", "the stage stopped with code 5", HE(stopped(5)), "STOP", "DENISE-RING")
    case("I-H-NOFLIP-OK", "h", "the H status lines carry no flip block: fstall/fmis/mix not read on H", H(), "PASS (H)", "-")
    # G3-F9 / TA-24: the drives' line on the H capture
    def xd(new):
        return lambda L: [(new if l == XD_ABSENT else l) for l in L if new is not None or l != XD_ABSENT]
    case("I-H-DF1", "h", "drives.txt left on the card: DF1 connected (the card's ARKANOID.ADF)", HE(xd("[XD] drives.txt: external=1 profile=a500_pal_df1")),
         "INVALID", "DF1-CONNECTED", {"external": "1"})
    case("I-H-DF1-ORACLE", "h", "DF1 connected AND field 105 differing (what the board would print): row 1 before row 4",
         HE(lambda L: xd("[XD] drives.txt: external=1 profile=a500_pal_df1")(mismatch(105)(L))), "INVALID", "DF1-CONNECTED", {"external": "1"})
    case("I-H-DF1-SECOND", "h", "DF1 connected on the repeated capture (--second)", HE(xd("[XD] drives.txt: external=1 profile=a500_pal_df1")), "STOP",
         "SECOND-INVALID DF1-CONNECTED", second=True)
    case("I-H-DF3", "h", "three external drives", HE(xd("[XD] drives.txt: external=3 profile=a500_pal_df1_df3")), "INVALID", "DF1-CONNECTED", {"external": "3"})
    case("I-H-XD-EXT0", "h", "drives.txt saying external 0", HE(xd("[XD] drives.txt: external=0 profile=a500_pal")), "PASS (H)", "-")
    case("I-H-XD-REFUSED", "h", "drives.txt refused (the DF0-only profile)", HE(xd("[XD] drives.txt: line 2: unknown keyword - profile a500_pal")), "PASS (H)", "-")
    case("I-H-NOXD", "h", "no drives' line", HE(xd(None)), "INVALID", "XD-LINE", {"count": "0"})
    case("I-H-TWOXD", "h", "the drives' line twice", HE(lambda L: [x for l in L for x in ([l, l] if l == XD_ABSENT else [l])]), "INVALID", "XD-LINE", {"count": "2"})
    case("I-H-XD-GARBLED", "h", "the drives' line cut after its first word", HE(xd("[XD] drives.txt: external=1")), "INVALID", "XD-LINE", {"count": "1"})
    # TA-25: added after reader mutant Q27b SURVIVED the first run - I-H-XD-GARBLED's text is shorter than " - profile a500_pal", so it never reached the refused-form test
    case("I-H-XD-GARBLED-LONG", "h", "the drives' line in neither form, longer than the refused form's suffix",
         HE(xd("[XD] drives.txt: external=1 profile=a500_pal_df1 then a third word")), "INVALID", "XD-LINE", {"count": "1"})
    case("I-H-F-READ", "f", "the H capture read as F", H(), "INVALID", "WRONG-IMAGE", {"tag": "r0580-h"})

    # ---------------- the sitting S2 (--s2; sitting plan and spec revision 5.3, row 6S; Gate 3 round 2) ----------------
    S2 = {"s2": True}

    def s2o(**kw):
        d = dict(S2)
        d.update(kw)
        return d
    case("I-S2-GOOD", "f", "S2: the Spooky Town leg to t=380, every window good", F(leg_end=380), "PASS", "-", {"leg_last": "380", "width": "784"}, opts=S2)
    case("I-S2-LEG-365", "f", "S2: the leg ends at t=365 exactly", F(leg_end=365), "PASS", "-", {"leg_last": "365"}, opts=S2)
    case("I-S2-LEG-360", "f", "S2: the leg ends at t=360", F(leg_end=360), "INVALID", "SPOOKY-365-SHORT", {"leg_last": "360"}, opts=S2)
    case("I-S2-MENU-300", "f", "S2: the menu opened at t=300", F(leg_end=380, menu_at=300), "INVALID", "SPOOKY-365-SHORT", {"leg_last": "300"}, opts=S2)
    case("I-S2-SHORT-SECOND", "f", "S2: the menu at t=300 on the repeated capture", F(leg_end=380, menu_at=300), "STOP", "SECOND-INVALID SPOOKY-365-SHORT", second=True,
         opts=S2)
    case("I-S2-LEAD-310", "f", "S2: -5,100 at t=310, late 40", F(leg_end=380, st={(0, 310): {"lead": -5100, "late": 40}}), "FAIL SPOOKY-365", "window t=310; structure SAME",
         {"t": "310", "lead": "-5100", "late": "40", "ratio": "100"}, opts=S2)
    case("I-S2-LEAD-310-S1", "f", "the same capture read WITHOUT --s2 (S1's rule L: beyond T_F)", F(leg_end=380, st={(0, 310): {"lead": -5100, "late": 40}}),
         "FAIL RULE-L, NOT ATTRIBUTED", "window t=310; structure SAME", {"t": "310"})
    case("I-S2-LEAD-5000", "f", "S2: -5,000 at t=310 (the floor holds)", F(leg_end=380, st={(0, 310): {"lead": -5000}}), "PASS", "-", opts=S2)
    case("I-S2-LEAD-5001", "f", "S2: -5,001 at t=310", F(leg_end=380, st={(0, 310): {"lead": -5001}}), "FAIL SPOOKY-365", "window t=310; structure SAME", {"lead": "-5001"},
         opts=S2)
    case("I-S2-RATIO101", "f", "S2: ratio 101 at t=350 (a recovery: row 3 reads only below 100)", F(leg_end=380, st={(0, 350): {"ratio": 101}}), "FAIL SPOOKY-365",
         "window t=350; structure SAME", {"ratio": "101"}, opts=S2)
    case("I-S2-RATIO99", "f", "S2: ratio 99 at t=310: row 3 first", F(leg_end=380, st={(0, 310): {"ratio": 99}}), "STOP", "RATIO", {"t": "310"}, opts=S2)
    case("I-S2-THROTTLE", "f", "S2: throttled at t=340: row 3 first", F(leg_end=380, st={(0, 340): {"thr": 0x4}}), "STOP", "THROTTLED", opts=S2)
    case("I-S2-T30", "f", "S2: -6,000 at t=30 (before row 6S's 35: row 6's)", F(leg_end=380, st={(0, 30): {"lead": -6000}}), "FAIL RULE-L", "window t=30; structure SAME",
         {"t": "30"}, opts=S2)
    case("I-S2-T35", "f", "S2: -6,000 at t=35 (row 6S's first window)", F(leg_end=380, st={(0, 35): {"lead": -6000}}), "FAIL SPOOKY-365", "window t=35; structure SAME",
         {"t": "35"}, opts=S2)
    case("I-S2-T100", "f", "S2: -5,100 at t=100 (inside T_F: row 6S still, hard)", F(leg_end=380, st={(0, 100): {"lead": -5100}}), "FAIL SPOOKY-365",
         "window t=100; structure SAME", {"t": "100"}, opts=S2)
    case("I-S2-T375", "f", "S2: -5,100 at t=375 (past 365, still in the leg)", F(leg_end=380, st={(0, 375): {"lead": -5100}}), "FAIL SPOOKY-365",
         "window t=375; structure SAME", {"t": "375"}, opts=S2)
    case("I-S2-T30-AND-310", "f", "S2: violated at t=30 and at t=310: the FIRST decides", F(leg_end=380, st={(0, 30): {"lead": -6000}, (0, 310): {"lead": -6000}}),
         "FAIL RULE-L", "window t=30; structure SAME", {"t": "30"}, opts=S2)
    case("I-S2-DIFFERS", "f", "S2: check_cck_structure.sh DIFFERS and t=310 violated", F(leg_end=380, st={(0, 310): {"lead": -5100}}), "FAIL SPOOKY-365",
         "window t=310; structure DIFFERS", opts=s2o(cck="DIFFERS"))
    case("I-S2-AFTER-MENU", "f", "S2: -60,000 at SotA's t=200, after the menu", F(leg_end=380, st={(1, 200): {"lead": -60000}}), "PASS", "-", opts=S2)
    case("I-S2-MID", "f", "S2: MID and t=310 violated: carried", F(boot=B["MID-SHORT"], leg_end=380, st={(0, 310): {"lead": -5100}}), "NOT WIDENED",
         "MID-SHORT; then FAIL SPOOKY-365 window t=310; structure SAME", {"t": "310"}, opts=S2)
    case("I-S2-MID-SHORT", "f", "S2: MID and the menu at t=300", F(boot=B["MID-SHORT"], leg_end=380, menu_at=300), "NOT WIDENED", "MID-SHORT; then INVALID SPOOKY-365-SHORT",
         {"leg_last": "300"}, opts=S2)
    case("I-S2-STROKES-NO", "f", "S2: a good leg and sota_right_strokes_shown no", F(leg_end=380), "PARTIAL", "STROKES", stmt=stmt_text({"sota_right_strokes_shown": "no"}),
         opts=S2)
    case("I-S2-P-GOOD", "p", "S2: P to t=490, every window good", P(end=490), "PASS (P)", "-", {"leg_last": "490"}, opts=S2)
    case("I-S2-P-485", "p", "S2: P ends at t=485 exactly", P(end=485), "PASS (P)", "-", {"leg_last": "485"}, opts=S2)
    case("I-S2-P-TRUNC", "p", "S2: P cut at t=360 (before 365)", P(end=360), "INVALID", "TRUNCATED", {"last_t": "360"}, opts=S2)
    case("I-S2-P-365", "p", "S2: P ends at t=365 (the wait not done)", P(end=365), "INVALID", "LOG-NOT-DRAINED", {"last_t": "365"}, opts=S2)
    case("I-S2-P-480", "p", "S2: P ends at t=480", P(end=480), "INVALID", "LOG-NOT-DRAINED", {"last_t": "480"}, opts=S2)
    case("I-S2-P-280-S1", "p", "S1's good P capture (t=280) read with --s2", P(), "INVALID", "TRUNCATED", {"last_t": "280"}, opts=S2)
    case("I-S2-P-LEAD-310", "p", "S2: P -5,100 at t=310", P(end=490, st={310: {"lead": -5100, "late": 12}}), "FAIL SPOOKY-365",
         "window t=310; structure base SAME, r0579-arm SAME", {"t": "310", "lead": "-5100", "late": "12"}, opts=S2)
    case("I-S2-P-LEAD-450", "p", "S2: P -5,100 at t=450 (inside the wait: still the leg)", P(end=490, st={450: {"lead": -5100}}), "FAIL SPOOKY-365",
         "window t=450; structure base SAME, r0579-arm SAME", {"t": "450"}, opts=S2)
    case("I-S2-P-T30", "p", "S2: P -6,000 at t=30 (row 6's, inside T_P)", P(end=490, st={30: {"lead": -6000}}), "FAIL RULE-L-PICO",
         "window t=30; structure base SAME, r0579-arm SAME", {"t": "30"}, opts=S2)
    case("I-S2-P-T35", "p", "S2: P -6,000 at t=35", P(end=490, st={35: {"lead": -6000}}), "FAIL SPOOKY-365", "window t=35; structure base SAME, r0579-arm SAME",
         {"t": "35"}, opts=S2)
    case("I-S2-P-RATIO101", "p", "S2: P ratio 101 at t=400", P(end=490, st={400: {"ratio": 101}}), "FAIL SPOOKY-365", "window t=400; structure base SAME, r0579-arm SAME",
         {"ratio": "101"}, opts=S2)
    case("I-S2-P-MENU-300", "p", "S2: P with the menu opened at t=300", P(end=490, menu_at=300), "INVALID", "SPOOKY-365-SHORT", {"leg_last": "300"}, opts=S2)
    case("I-S2-P-R0579-DIFFERS", "p", "S2: P, the R0579-arm verdict DIFFERS, t=310 violated", P(end=490, st={310: {"lead": -5100}}), "FAIL SPOOKY-365",
         "window t=310; structure base SAME, r0579-arm DIFFERS", opts=s2o(cck79="DIFFERS"))
    return C


def verdict_line(lines):
    v = [l for l in lines if l.startswith("VERDICT: ")]
    return v[-1] if len(v) == 1 else "NO-SINGLE-VERDICT (%d)" % len(v)


def structural(d):
    """the two readers share no function: neither names the other; each loads a DIFFERENT R0579 reader (spec 9.1 row 5)"""
    bad = []
    a = open(os.path.join(d, "read_s1_r0580.py"), encoding="utf-8").read()
    b = open(os.path.join(d, "read_s1b_r0580.py"), encoding="utf-8").read()
    for me, src, other in (("read_s1_r0580.py", a, "read_s1b_r0580"), ("read_s1b_r0580.py", b, "read_s1_r0580")):
        code = src.split('"""', 2)[2]
        if re.search(r"\b%s\b" % other, code):
            bad.append("%s names %s outside its docstring" % (me, other))
        for ln in code.split("\n"):
            s = ln.strip()
            if re.match(r"^(import|from)\s", s) and not re.match(r"^import (re|sys|os|importlib\.util)$", s):
                bad.append("%s imports %s" % (me, s))
    if "tests/target/read_s1.py" not in a or '"read_s1b.py"' not in b:
        bad.append("each reader must import its own R0579 reader (A: read_s1.py, B: read_s1b.py)")
    return bad


def main(argv):
    d = HERE
    if "--readers" in argv:
        d = argv[argv.index("--readers") + 1]
    quiet = "--quiet" in argv
    A = load(os.path.join(d, "read_s1_r0580.py"), "r0580_read_s1")
    Bm = load(os.path.join(d, "read_s1b_r0580.py"), "r0580_read_s1b")
    consts = [(A.T_F, Bm.ATTRIB_F), (A.T_P, Bm.ATTRIB_P), (A.LEAD_MIN, Bm.FLOOR_US), (A.LEG_LAST, Bm.LEG_THROUGH), (A.SOTA_STOP_S, Bm.LAST_SCENE_T),
              (A.SPOOKY_SHA, Bm.SPOOKY), (A.P_MIN_S, Bm.P_LEG_S), (A.P_DRAIN_S, Bm.P_WAIT_END_S), (list(A.KEYS), Bm.ANSWER_KEYS),
              (A.S2_LEG_S, Bm.SPOOKY_LEG_S), (A.S2_FROM_S, Bm.SPOOKY_FROM_S), (A.S2_P_DRAIN_S, Bm.P_WAIT_END_S2)]
    const_bad = [c for c in consts if c[0] != c[1]]
    if const_bad:
        print("[FAIL] the two readers' sheet constants differ: %s (the cases still run)" % const_bad)
    R79 = load(R0579_INJECT, "r0579_inject_s1")
    BL = R79.boot_lines()
    X = Fixtures()
    fails = len(const_bad)
    for bmsg in structural(d):
        print("[FAIL] structure: " + bmsg)
        fails += 1
    tmp = tempfile.mkdtemp(prefix="r0580_inj.", dir=os.environ.get("TMPDIR"))
    try:
        C = cases(X, BL)
        for cid, kind, what, build, ev, ec, dg, stmt, second, opts in C:
            L, eol = build()
            cp = os.path.join(tmp, cid + ".log")
            open(cp, "w", encoding="latin-1").write("\n".join(L) + ("\n" if eol else ""))
            sp = None
            s = stmt_text() if stmt == "good" else stmt
            if s is not None:
                sp = os.path.join(tmp, cid + ".stmt.txt")
                open(sp, "w", encoding="utf-8").write(s)
            kw = dict(cck=opts.get("cck", "SAME"), cck79=opts.get("cck79", "SAME"))
            kw.update({k: opts[k] for k in ("tf", "tp", "s2") if k in opts})     # otherwise each reader's own T_F / T_P, and S1
            try:
                oa, _ = A.read(kind, cp, sp, second, **kw)
                va = verdict_line(oa.lines)
            except BaseException as e:      # noqa: BLE001 - a crash proves nothing about the rule
                va = "CRASH %s: %s" % (type(e).__name__, e)
            try:
                ob, _ = Bm.read(kind, cp, sp, second, **kw)
                vb = verdict_line(ob)
            except BaseException as e:      # noqa: BLE001
                vb = "CRASH %s: %s" % (type(e).__name__, e)
            m = re.match(r"^VERDICT: (.*) \| CAUSE: (.*) \| DIGITS: (.*)$", va)
            ok = va == vb and m is not None and m.group(1) == ev and m.group(2) == ec
            if ok and dg:
                have = dict(x.split("=", 1) for x in m.group(3).split(" ") if "=" in x)
                ok = all(have.get(k) == v for k, v in dg.items())
            if ok and opts.get("s2"):
                # round 2: the S2 sitting is read from the command line, so each S2 case is also read through each reader's main() with --s2
                argv = ["--kind", kind, cp] + ([sp] if sp else []) + (["--second"] if second else []) + ["--cck", kw["cck"], "--cck-r0579", kw["cck79"], "--s2"]
                argv += sum([["--" + k, str(opts[k])] for k in ("tf", "tp") if k in opts], [])
                for rd in ("read_s1_r0580.py", "read_s1b_r0580.py"):
                    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(d, rd)] + argv, capture_output=True, text=True)
                    vc = verdict_line(r.stdout.split("\n"))
                    if vc != va:
                        ok = False
                        va = "%s (CLI %s: %s)" % (va, rd, vc)
            if not ok or not quiet:
                print("  [%s] %s (%s): %s -> %s%s" % ("PASS" if ok else "FAIL", cid, kind, what, va if va == vb else "A %r / B %r" % (va, vb),
                                                     "" if ok else "   (declared: %s | %s %s)" % (ev, ec, dg)))
            fails += 0 if ok else 1
        print("inject_s1_r0580: %d cases (F %d, P %d, H %d), FIRST_OLD %s F_B30 %s H_NEED %s; %s" % (
            len(C), sum(1 for c in C if c[1] == "f"), sum(1 for c in C if c[1] == "p"), sum(1 for c in C if c[1] == "h"), X.meta["FIRST_OLD"], X.meta["F_B30"],
            X.meta["H_NEED"], "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
    finally:
        subprocess.run(["rm", "-rf", tmp])
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
