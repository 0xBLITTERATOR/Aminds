#!/usr/bin/env python3
"""inject_s1.py - THE OWNER'S RULE 3 (2026-11-25), R0579's own (specs/visible_area.txt 7.5, 7.6; R0577's inject_s3.py shape): every foreseen failure of the sitting S1 that a
capture can show is INJECTED on the PC into a good log of the sitting, and BOTH readers (read_s1.py, read_s1b.py) must classify it as declared and agree to the digit.
Model in force: Opus 5.5. Written at Gate 3, before any capture of r0579-f exists.

THE GOOD LOG (spec 7.5: "fixtures are real committed captures with the boot line produced by the real geom_print and the status lines edited"):
  BASE   the REAL committed capture releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log (an F flip-core image, Spooky Town, 2026-11-14): its
         head (the boot stages) and its 76 status lines, which are the status-line GRAMMAR of a flip-core image (flip: on n=, fstall=, fmis=, mix=, lead_min_us= late=,
         throttled=). No capture of an R0577-era F image (USB host, the F12 menu) is committed (the sittings' logs stay outside the repository), so the sitting's own event
         lines are INSERTED in the real grammar read from main.c and the earlier readers (R0577 read_s3.py, R0576 read_s4.py): "[R0564] menu opened at field N",
         "[R0479] disk change requested: <name>", "[R0529] eject ...", "[R0463] storage: loaded <name> bytes=...", "[R0479] inserted: <name> - DSKCHANGE ...", the REWOUND line,
         and a few "[USBH]" ring records (drained: two quiet status lines at the end). That part is synthetic; it is declared here and in gate3_implementation_notes.txt.
  EDITS  the banner is r0579-f's (R0577's tokens); the "[R0550] presented area:" line is replaced by the line the REAL am_fb_rpi4_geom_print prints for the form
         (tests/host/print_boot_lines_va.sh: geom_lines_va.c built flip, the F image's build); the flip core's "grant ok (virt_h=2560)" reads 3072; every status line is
         a base status line (cyclically) with t= and frame= renumbered and its values edited to a good sitting: ratio=100, lead_min_us >= -4,000 (the base's value when it
         is, else -1234) and the aw block's late=0, throttled=0x00000000, flip: on n=5, fstall=fmis=mix=0; EXCEPT the status line closing each swap window, which
         carries the real dip (ratio 87, 86, 87: R0578's capture read 87 and 86 there; D-16, added at Gate 3 when a dry run of both readers on that capture read
         STOP RATIO - the first good log had ratio=100 there, a fixture that hid the reader's defect).
  TIMELINE  Spooky Town t = 5..150 (the leg: 30 windows), F12 -> the Workbench, its reset, t = 5..60; F12 -> Capricorn One, its reset, t = 5..300; F12 -> State of the Art,
         its reset, t = 5..(SOTA_STOP_S + 130) (the last scene, then step e's two untouched minutes).
  THE STATEMENT  every key as expected (spec 7.3) and a note.
  [Gate 4, 2026-12-04, D-17, his answer G4-1 a: twelve cases on the order of "loaded", "inserted" and the reset (I-ORDER-RESET-IN-EMPTY ... I-ORDER-SOTA-SECOND-RESET),
   built by re-laying one swap block in the order the real capture r0579_s1_f.log showed (the reset inside the 100 empty fields) or in a foreseen wrong order.]

Usage: python3 -I -B inject_s1.py [--readers DIR] [--quiet] [--table]      exit 0 iff every case reads as declared in both readers and they agree to the digit;
       --readers DIR reads read_s1.py / read_s1b.py from DIR (mutate_read_s1.sh)
"""
import importlib.util
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
BASE = os.path.join(ROOT, "releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_f_spooky.log")
BANNER = ("=== Aminds IMAGE: r0579-f [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on "
          "usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf] ===")   # [R0579's merge of main, 2026-12-04: R0578's usb-pad2=on added (the merged F banner); the readers check only the image name]
REWOUND_LINE = "[R0449 KS] MACHINE TIME REWOUND (reset): t= and the status window restart from here; the governor re-anchors on its next field"
GOOD_STMT = {"wb_bands_as_told": "yes", "wb_right_blue": "yes", "capricorn_as_told": "yes", "sota_left_frame_whole": "yes", "right_strip_wrong": "no",
             "tearing_seen": "no", "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no", "firmware_same": "yes"}


def load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def boot_lines():
    # R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; R0581
    # gate3_implementation_notes.txt F-16): the live driver now prints R0581's boot line ("[R0581] presented area: ...", the granted triple, the tall rung first),
    # which no R0579 or R0580 capture carries. These readers read the captures of the driver they were written for, so the fixture's lines come from THAT driver:
    # the frozen view's twenty-third layer (tests/r0542_frozen_view.py, undo_r0581: R0581's declared patches reverse-applied with zero fuzz) gives the pre-R0581
    # am_fb_rpi4.c and am_fb_rpi4.h, laid over a scratch copy of src/hal/rpi4 (the headers they include) that print_boot_lines_va.sh builds through common.sh's
    # R0579_SRC (its declared "another tree"). A refusal of the layer (a moved pin, a patch that does not reverse-apply) is a FAILURE, never a fall-back to the
    # live driver. Was: print_boot_lines_va.sh run on the live tree.
    import shutil
    V = load(os.path.join(ROOT, "tests/r0542_frozen_view.py"), "r0542_frozen_view_r0579_inject")
    tmp = tempfile.mkdtemp(prefix="r0579_frozen_src.")
    src = os.path.join(tmp, "rpi4")
    try:
        shutil.copytree(os.path.join(ROOT, "src/hal/rpi4"), src)
        for f in ("am_fb_rpi4.c", "am_fb_rpi4.h"):
            rel = "src/hal/rpi4/" + f
            # AMENDED BY NAME (R0582, ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; specs/clean_core2.md CC-15.12 row 10;
            # R0582 gate3_implementation_notes.txt F-6): R0582's declared patch, the twenty-fourth layer, edits both files and comes off FIRST, then R0581's.
            # Was: undo_r0581 on the live file. A refusal of either layer is a FAILURE.
            # AMENDED BY NAME (R0592, ADR-0097, RATIFIED by Francesco 2026-12-15; found by its verify): the twenty-ninth layer, R0592's declared patch of both files, comes off before R0582's.
            data = V.undo_r0592(ROOT, rel, open(os.path.join(ROOT, rel), "rb").read())
            if data is None:
                sys.exit("[FAIL] the frozen view's R0592 layer refused " + rel)
            data = V.undo_r0582(ROOT, rel, data)
            if data is None:
                sys.exit("[FAIL] the frozen view's R0582 layer refused " + rel + " (R0582's declared patch moved or does not reverse-apply)")
            data = V.undo_r0581(ROOT, rel, data)
            if data is None:
                sys.exit("[FAIL] the frozen view's R0581 layer refused " + rel + " (R0581's declared patch moved or does not reverse-apply)")
            open(os.path.join(src, f), "wb").write(data)
        r = subprocess.run(["bash", os.path.join(ROOT, "releases/R0579_Visible_Area/tests/host/print_boot_lines_va.sh")], capture_output=True, text=True,
                           env=dict(os.environ, R0579_SRC=src))
    finally:
        subprocess.run(["rm", "-rf", tmp])
    if r.returncode != 0:
        sys.exit("[FAIL] the real function's boot lines could not be built: " + r.stderr[-400:])
    out = {}
    for l in r.stdout.splitlines():
        k, _, v = l.partition("\t")
        out[k] = v
    return out


class Good:
    def __init__(self, titles, sota_stop):
        L = open(BASE, encoding="latin-1").read().split("\n")
        k0 = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        self.head = [l.replace("grant ok (virt_h=2560)", "grant ok (virt_h=3072)") for l in L[1:k0]]
        self.r0550 = next(l for l in L if l.startswith("[R0550] presented area:"))
        self.tpl = [l for l in L if l.startswith("[R0449 KS] t=")]
        self.titles, self.sota_stop = titles, sota_stop
        self.k = 0

    def status(self, t, frame, **ed):
        l = self.tpl[self.k % len(self.tpl)]
        self.k += 1
        l = re.sub(r"^\[R0449 KS\] t=\d+s frame=\d+ ", "[R0449 KS] t=%ds frame=%d " % (t, frame), l)
        l = re.sub(r" ratio=\d+ ", " ratio=%d " % ed.get("ratio", 100), l, count=1)
        m = re.search(r" lead_min_us=(-?\d+|none) late=\d+", l)
        lead = int(m.group(1)) if m and m.group(1) != "none" else -1234
        lead = ed.get("lead", lead if lead >= -4000 else -1234)
        l = re.sub(r" lead_min_us=(-?\d+|none) late=\d+", " lead_min_us=%d late=%d" % (lead, ed.get("late", 0)), l, count=1)
        l = re.sub(r" throttled=0x[0-9A-Fa-f]+", " throttled=0x%08x" % ed.get("thr", 0), l, count=1)
        l = re.sub(r" flip: on n=\d+", " flip: on n=%d" % ed.get("n", 5), l, count=1)
        for nm in ("fstall", "fmis", "mix"):
            l = re.sub(r" %s=\d+" % nm, " %s=%d" % (nm, ed.get(nm, 0)), l, count=1)
        if ed.get("flip"):
            l = re.sub(r" flip: on n=\d+ .*? fstkhw=\d+", " flip: " + ed["flip"], l, count=1)
        return l

    def build(self, boot, sota_end=None, leg_end=150, menu_at=None, st=None, n=5, rec_end=False):
        """-> list of lines (no trailing newline added here); st: {(segment, t): edits}"""
        st = st or {}
        out = [BANNER] + [boot if l.startswith("[R0550] presented area:") else l for l in self.head]
        frame = 0
        segs = [("spooky", leg_end), ("wb", 60), ("capri", 300), ("sota", sota_end if sota_end is not None else self.sota_stop + 130)]
        fieldno = 0
        for si, (name, end) in enumerate(segs):
            t = 5
            frame = 0
            while t <= end:
                frame += 250
                ed = dict(st.get((si, t), {}))
                ed.setdefault("n", n)
                out.append(self.status(t, frame, **ed))
                if si == 0 and t in (5, 10):
                    out.append("[USBH] dev t=%d slot=%d id=%d addr=%d speed=fs root=1 route=0x00004 parent=0.4 vid=0x0079 pid=0x181c bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41 #%d"
                               % (t * 1000 + 21, t // 5 + 1, t // 5 + 1, t // 5 + 1, t // 5))
                if menu_at is not None and si == 0 and t == menu_at:
                    out.append("[R0564] menu opened at field %d" % (t * 50 + 10))
                    out.append("[R0564] menu closed at field %d" % (t * 50 + 40))
                t += 5
            fieldno += end * 50
            if si < 3:
                nm = self.titles[si]
                out += ["[R0564] menu opened at field %d" % (frame + 5), "[R0479] disk change requested: %s" % nm, "[R0529] eject at field %d" % (frame + 100),
                        "[R0463] storage: loaded %s bytes=901120 clusters=1760 sectors=1760 stop=699963us sha256=%s" % (nm, ("%02x" % (si + 0x5a)) * 32),
                        "[R0529] the drive stays empty for 100 fields: %s is inserted at field %d" % (nm, frame + 200), "[R0564] menu closed at field %d" % (frame + 101),
                        "[R0529] insert at field %d: %s (100 fields empty) insert_us=4817" % (frame + 200, nm),
                        "[R0479] inserted: %s - DSKCHANGE stays low until the guest steps the heads (Table 8-5)" % nm]
                # the swap window's REAL ratio (D-16): R0578's capture r0578_s5_f.log read ratio=87 and ratio=86 on the status lines closing its two swap windows
                # (the load's 0.71-0.82 s stop, ADR-0071 / ADR-0086); the good log carries the same dip on each of its three (an st edit overrides it)
                sw = {"ratio": (87, 86, 87)[si]}
                sw.update(st.get((si, end + 5), {}))
                out.append(self.status(end + 5, frame + 250, **sw))
                out.append(REWOUND_LINE)
        if rec_end:
            out.append("[USBH] note t=%d what=players n=1 m=1 d0=4 d1=0 p2=0 #99" % (fieldno * 20))
        return out


def stmt_text(over=None, drop=(), extra=()):
    d = dict(GOOD_STMT)
    d.update(over or {})
    rows = ["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]
    return "\n".join(rows) + "\n"


def cases(G, B):
    W = B["WIDE"]
    C = []

    def case(cid, what, build, exp_v, exp_c, digits=None, stmt="good", second=False):
        C.append((cid, what, build, exp_v, exp_c, digits or {}, stmt, second))

    def g(**kw):
        return lambda: (G.build(kw.pop("boot", W), **kw), True)

    def edit(fn, **kw):
        return lambda: (fn(G.build(kw.pop("boot", W), **kw)), True)

    def nl(fn, **kw):           # the capture's last line unterminated
        return lambda: (fn(G.build(kw.pop("boot", W), **kw)), False)

    def ins_after(prefix, new):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith(prefix))
            return L[:k + 1] + [new] + L[k + 1:]
        return f

    case("I-GOOD", "WIDE, width 784, n=5, rule L held, the statement as expected", g(), "PASS", "-", {"width": "784", "pitch": "3136", "leg_last": "150"})
    case("I-WIDE-PADDED", "WIDE with granted width=796 (C_W + 12)", g(boot=B["WIDE-PADDED"]), "REPORTED WIDE-PADDED; PASS", "-", {"width": "796", "offset": "6"})
    case("I-WIDE-PADDED-WB", "WIDE-PADDED and wb_bands_as_told no: read, not decisive under 4b", g(boot=B["WIDE-PADDED"]), "REPORTED WIDE-PADDED; PASS", "-",
         stmt=stmt_text({"wb_bands_as_told": "no", "wb_right_blue": "no"}))
    case("I-WIDE-PADDED-CAPRI", "WIDE-PADDED and capricorn_as_told no: decisive under 4b", g(boot=B["WIDE-PADDED"]), "REPORTED WIDE-PADDED; PARTIAL", "CAPRICORN",
         stmt=stmt_text({"capricorn_as_told": "no"}))
    case("I-NOLINE", "no boot line", edit(lambda L: [l for l in L if not l.startswith("[R0579] presented area:")]), "INVALID", "BOOT-LINE-MISSING")
    case("I-TWOLINES", "the boot line twice", edit(ins_after("[R0579] presented area:", W)), "INVALID", "BOOT-LINE-TWICE", {"count": "2"})
    case("I-NOGRANT", "the boot line without 'granted width='", g(boot=W.replace("granted width=784, ", "")), "INVALID", "BOOT-LINE-GRAMMAR")
    case("I-NOPITCH", "the boot line without the pitch", g(boot=W.replace(", pitch=3136", "")), "INVALID", "BOOT-LINE-GRAMMAR")
    case("I-PREFIX-ONLY", "the prefix and other text", g(boot="[R0579] presented area: 784 x 512 granted width=784, pitch=3136"), "INVALID", "BOOT-LINE-GRAMMAR")
    case("I-WIDE-NARROWER", "the WIDE form printing a width below C_W (contradicts the ladder)", g(boot=W.replace("width=784, pitch=3136", "width=700, pitch=2800")),
         "INVALID", "BOOT-LINE-GRAMMAR", {"width": "700"})
    case("I-OLDTAG", "'[R0550] presented area: 672 x 512 ...' in place of the line", g(boot=G.r0550), "INVALID", "WRONG-IMAGE", {"image": "R0550-line"})
    for form in ("MID-SHORT", "MID-REFUSED", "MID-NARROW", "STD-2", "STD-NARROW", "STD-NARROW-MID"):
        w = re.search(r"(?:granted width=|the firmware granted width=)(\d+)(?:,| for the)", B[form]).group(1)
        case("I-" + form, "the fall-back form %s with its digits" % form, g(boot=B[form]), "NOT WIDENED", form + "; then PASS", {"width": w})
    case("I-MID-SHORT-LEAD", "MID-SHORT and rule L violated at t=10: the regression reading carried", g(boot=B["MID-SHORT"], st={(0, 10): {"lead": -6000}}),
         "NOT WIDENED", "MID-SHORT; then FAIL RULE-L window t=10", {"t": "10", "lead": "-6000"})
    case("I-STD-2-REREQ", "STD after the re-request (1024 rows, no flip core): the status line says flip: refused",
         g(boot=B["STD-2-REREQ"], st={(s, t): {"flip": "refused"} for s in range(4) for t in range(5, 700, 5)}), "STOP", "FLIP-REFUSED")
    case("I-WIDE-N4", "WIDE with ' flip: on n=4'", g(boot=B["WIDE-N4"], n=4), "STOP", "WIDE-BUT-N4", {"n": "4", "width": "784"})
    case("I-WIDE-N4-LEAD", "WIDE with n=4 AND rule L violated at t=10: the grant (row 4) decides before rule L (row 5)", g(boot=B["WIDE-N4"], n=4, st={(0, 10): {"lead": -6000}}),
         "STOP", "WIDE-BUT-N4", {"n": "4"})
    case("I-WIDE-PADDED-N4", "WIDE-PADDED AND ' flip: on n=4'", g(boot=B["WIDE-PADDED"], n=4), "STOP", "WIDE-BUT-N4", {"n": "4", "width": "796"})
    case("I-MID-N4", "MID-SHORT with n=4: not 4d (WIDE only), read as NOT WIDENED", g(boot=B["MID-SHORT"], n=4), "NOT WIDENED", "MID-SHORT; then PASS")

    def initfail(L):
        k = next(i for i, l in enumerate(L) if l.startswith("[R0579] presented area:"))
        return L[:k] + ["[R0449] fb/audio init failed - no Kickstart stage. Halting."]
    case("I-INITFAIL", "the init failure text, no boot line, nothing after", edit(initfail), "STOP", "INIT-FAILED")

    def stopped(L):
        k = next(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t=60s"))
        return L[:k] + ["", "*** R0449: the Kickstart stage STOPPED (code 3) - send the whole capture, do not interpret it. Halting. ***"]
    case("I-STAGE-STOPPED", "the stage stopped at t=60", edit(stopped), "STOP", "STAGE-STOPPED")
    case("I-FATAL", "a FATAL line in Capricorn's segment", edit(ins_after("[R0479] inserted: Capricorn", "FATAL cores-stall wait=1234")), "STOP", "FATAL")
    case("I-WARN", "a WARNING line", edit(ins_after("[R0479] inserted: Wb13_mio", "WARNING flip-stall pending=3")), "STOP", "WARNING")
    case("I-THROTTLE", "throttled=0x00050005 at the WB's t=20", g(st={(1, 20): {"thr": 0x50005}}), "STOP", "THROTTLED")
    case("I-THROTTLE-LEG", "throttled in the leg (t=40): row 3 before rule L", g(st={(0, 40): {"thr": 0x4}}), "STOP", "THROTTLED")
    case("I-RATIO", "ratio=97 at Capricorn's t=100", g(st={(2, 100): {"ratio": 97}}), "STOP", "RATIO", {"t": "100"})
    case("I-SWAP-RATIO-100", "the three swap windows at ratio=100 (no dip): nothing to list", g(st={(0, 155): {"ratio": 100}, (1, 65): {"ratio": 100}, (2, 305): {"ratio": 100}}),
         "PASS", "-")
    case("I-RATIO-NEXT-TO-SWAP", "ratio=87 on the status line BEFORE Capricorn's swap window (t=300, no load in it): D-16 does not reach it",
         g(st={(2, 300): {"ratio": 87}}), "STOP", "RATIO", {"t": "300"})
    def swap_no_ratio(L):
        k = next(i for i, l in enumerate(L) if l.startswith("[R0479] inserted: State of the Art"))
        j = next(i for i in range(k + 1, len(L)) if L[i].startswith("[R0449 KS] t="))
        assert " ratio=87 " in L[j]
        return L[:j] + [L[j].replace(" ratio=87 ", " ", 1)] + L[j + 1:]
    case("I-SWAP-NO-RATIO", "the ratio field missing on the window of the swap to State of the Art (Capricorn's t=305): a missing ratio is never excused", edit(swap_no_ratio), "STOP", "RATIO", {"t": "305"})
    case("I-RATIO-EARLY", "ratio=98 at the leg's t=25 (before t=30): not row 3, rule L's", g(st={(0, 25): {"ratio": 98}}), "FAIL RULE-L", "window t=25", {"t": "25", "ratio": "98"})
    last = (3, G.sota_stop + 130 - ((G.sota_stop + 130) % 5))
    case("I-FSTALL", "fstall=2 on the last status line", g(st={last: {"fstall": 2}}), "STOP", "FSTALL")
    case("I-FMIS", "fmis=1 on the last status line", g(st={last: {"fmis": 1}}), "STOP", "FMIS")
    case("I-MIX", "mix=3 on the last status line", g(st={last: {"mix": 3}}), "STOP", "MIX")
    case("I-MIX-EARLY", "mix=3 on a status line that is not the last: the last line decides", g(st={(1, 30): {"mix": 3}}), "PASS", "-")
    case("I-TORN", "' flip: torn' at the SotA's t=50", g(st={(3, 50): {"flip": "torn"}}), "STOP", "FLIP-TORN")
    case("I-REFUSED", "' flip: refused' at the leg's t=5", g(st={(0, 5): {"flip": "refused"}}), "STOP", "FLIP-REFUSED")
    case("I-LEAD-6000", "lead_min_us -6000 at t=10", g(st={(0, 10): {"lead": -6000, "late": 2}}), "FAIL RULE-L", "window t=10", {"t": "10", "lead": "-6000", "late": "2"})
    case("I-LEAD-5001", "lead_min_us -5001 at t=10 (one below the floor)", g(st={(0, 10): {"lead": -5001}}), "FAIL RULE-L", "window t=10", {"lead": "-5001"})
    case("I-LEAD-5000", "lead_min_us -5000 at t=10 (the floor itself holds)", g(st={(0, 10): {"lead": -5000}}), "PASS", "-")
    case("I-LEAD-120", "lead_min_us -5100 at t=120, late 70", g(st={(0, 120): {"lead": -5100, "late": 70}}), "FAIL RULE-L, NOT ATTRIBUTED", "window t=120",
         {"t": "120", "lead": "-5100", "late": "70"})
    case("I-LEAD-55", "-5100 in the window ending at t=55", g(st={(0, 55): {"lead": -5100}}), "FAIL RULE-L", "window t=55", {"t": "55"})
    case("I-LEAD-60", "-5100 in the window ending at t=60", g(st={(0, 60): {"lead": -5100}}), "FAIL RULE-L, NOT ATTRIBUTED", "window t=60", {"t": "60"})
    case("I-LEAD-BOTH", "violated at t=10 and at t=120", g(st={(0, 10): {"lead": -6000}, (0, 120): {"lead": -5100}}), "FAIL RULE-L", "window t=10", {"t": "10"})
    case("I-LEAD-AFTER-MENU", "-60000 at the Capricorn segment's t=200, after the menu opened", g(st={(2, 200): {"lead": -60000}}), "PASS", "-")
    case("I-SHORT-LEG", "the menu opened at t=90", g(menu_at=90), "INVALID", "RULE-L-SHORT", {"leg_last": "90"})
    case("I-SHORT-LEG-120", "the menu opened at t=120 (the leg must reach 125)", g(menu_at=120), "INVALID", "RULE-L-SHORT", {"leg_last": "120"})
    case("I-LEG-125", "the menu opened at t=125: the leg reaches 125", g(menu_at=125), "PASS", "-", {"leg_last": "125"})
    case("I-LEAD-SHORT-AND-BAD", "a violated window (t=20) AND the leg short (menu at t=90)", g(menu_at=90, st={(0, 20): {"lead": -7000}}), "FAIL RULE-L", "window t=20")
    case("I-LEAD-SHORT-AND-BAD-120", "a violated window at t=80 AND the leg short", g(menu_at=90, st={(0, 80): {"lead": -7000}}), "FAIL RULE-L, NOT ATTRIBUTED", "window t=80")
    case("I-SHORT-PADDED", "WIDE-PADDED and the leg short: carried", g(boot=B["WIDE-PADDED"], menu_at=90), "REPORTED WIDE-PADDED; INVALID", "RULE-L-SHORT")

    def trunc(L):
        L = list(L)
        L[-1] = L[-1][:80]
        return L
    case("I-TRUNC", "the capture ends inside the last status line", nl(trunc), "INVALID", "TRUNCATED")
    case("I-NOTDRAINED", "a [USBH] ring record after the last status line (the USB records still queued)", g(rec_end=True), "INVALID", "LOG-NOT-DRAINED",
         {"status_after_last_record": "0"})

    def cut_rec(L):
        return L + ["[USBH] rdesc t=384057 slot=2 if=1 off=96 len=177 hex=0025011901"]
    case("I-NOTDRAINED-CUT", "the capture ends inside a ring record", nl(cut_rec), "INVALID", "LOG-NOT-DRAINED")

    def one_quiet(L):
        k = max(i for i, l in enumerate(L) if l.startswith("[R0449 KS] t="))
        out = []
        for i, l in enumerate(L):
            out.append(l)
            if l.startswith("[R0449 KS] t=") and i > k - 40 and i != k:
                out.append("[USBH] note t=%d what=players n=1 m=1 d0=4 d1=0 p2=0 #%d" % (i, i))
        return out
    case("I-NOTDRAINED-ONE", "a ring record after every status line but the last: no two quiet status lines", edit(one_quiet), "INVALID", "LOG-NOT-DRAINED",
         {"status_after_last_record": "1"})

    def swap_order(L):
        a = "Capricorn One (Cydonia).adf"
        b = "State of the Art (Spaceballs).adf"
        return [l.replace(a, "@@").replace(b, a).replace("@@", b) for l in L]
    case("I-ORDER", "State of the Art chosen before Capricorn One", edit(swap_order), "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-WRONG", "a wrong diskette chosen (TOKI.ADF in place of Capricorn One)", edit(lambda L: [l.replace("Capricorn One (Cydonia).adf", "TOKI.ADF") for l in L]),
         "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-NORESET", "Capricorn inserted but no Ctrl-Amiga-Amiga before the next choice",
         edit(lambda L: (lambda k: L[:k] + L[k + 1:])(next(i for i, l in enumerate(L) if l == REWOUND_LINE and any(x.startswith("[R0479] inserted: Capricorn") for x in L[i - 3:i])))),
         "INVALID", "ORDER")
    case("I-ORDER-MISSING", "State of the Art never chosen", edit(lambda L: [l for l in L if "State of the Art" not in l]), "INVALID", "ORDER", {"chosen": "2"})

    # D-17 (Gate 4, 2026-12-04, his answer G4-1 "a: Correggi il lettore (Recommended)"): the reset may come before or after "inserted", never before "loaded".
    # A swap block of the good log is, in order: req eject loaded empty closed insert inserted status reset (Good.build). reblock() lays one title's block out
    # again in the order given by these tags (a tag left out is dropped; "reset2" is a second reset line).
    TAGS = ("req", "eject", "loaded", "empty", "closed", "insert", "inserted", "status", "reset")

    def reblock(title, order):
        def f(L):
            k = next(i for i, l in enumerate(L) if l == "[R0479] disk change requested: " + title)
            blk = dict(zip(TAGS, L[k:k + len(TAGS)]))
            assert blk["loaded"].startswith("[R0463] storage: loaded " + title + " ") and blk["inserted"].startswith("[R0479] inserted: " + title + " - ")
            assert blk["status"].startswith("[R0449 KS] t=") and blk["reset"] == REWOUND_LINE and blk["closed"].startswith("[R0564] menu closed")
            blk["reset2"] = REWOUND_LINE
            return L[:k] + [blk[t] for t in order] + L[k + len(TAGS):]
        return f

    def chain(*fs):
        def f(L):
            for g_ in fs:
                L = g_(L)
            return L
        return f
    WB, CAP, SOTA = G.titles
    # the real capture's order (r0579_s1_f.log, the Workbench and State of the Art): the swap window's status line before the menu closes, then the reset, then
    # the 100 empty fields' end ("insert", "inserted")
    EMPTY = ("req", "eject", "loaded", "empty", "status", "closed", "reset", "insert", "inserted")
    case("I-ORDER-RESET-IN-EMPTY", "Ctrl-Amiga-Amiga inside the 100 empty fields at the Workbench and State of the Art (the real capture's order): reset before 'inserted'",
         edit(chain(reblock(WB, EMPTY), reblock(SOTA, EMPTY))), "PASS", "-", {"width": "784", "pitch": "3136", "leg_last": "150"})
    case("I-ORDER-RESET-IN-EMPTY-ALL", "the reset inside the empty fields at all three titles", edit(chain(reblock(WB, EMPTY), reblock(CAP, EMPTY), reblock(SOTA, EMPTY))),
         "PASS", "-", {"leg_last": "150"})
    case("I-ORDER-RESET-BEFORE-LOADED", "Capricorn One: the only reset between the request and 'loaded'",
         edit(reblock(CAP, ("req", "eject", "reset", "loaded", "empty", "closed", "insert", "inserted", "status"))), "INVALID", "ORDER", {"chosen": "3"})
    # a reset before the load followed by one after it: PASS in both, as Gate 3's two readers read it (they never looked before the load); D-17 changes only the
    # order of "inserted" and the reset, which is all his answer a covers (gate3_implementation_notes.txt D-17)
    case("I-ORDER-RESET-BEFORE-AND-AFTER", "Capricorn One: a reset before 'loaded' AND another after 'inserted': the later reset is the title's (as at Gate 3)",
         edit(reblock(CAP, ("req", "eject", "reset2", "loaded", "empty", "closed", "insert", "inserted", "status", "reset"))), "PASS", "-", {"leg_last": "150"})
    case("I-ORDER-RESET-BEFORE-AND-IN-EMPTY", "State of the Art: a reset before 'loaded' AND another inside the empty fields: the later reset is the title's",
         edit(reblock(SOTA, ("req", "eject", "reset2", "loaded", "empty", "status", "closed", "reset", "insert", "inserted"))), "PASS", "-", {"leg_last": "150"})
    case("I-ORDER-RESET-BEFORE-ONLY-SOTA", "State of the Art: its only reset between the request and 'loaded'",
         edit(reblock(SOTA, ("req", "eject", "reset", "loaded", "empty", "status", "closed", "insert", "inserted"))), "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-NO-INSERTED", "the Workbench reset inside the empty fields and its 'inserted' line missing",
         edit(reblock(WB, ("req", "eject", "loaded", "empty", "status", "closed", "reset", "insert"))), "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-NO-INSERTED-AFTER", "Capricorn One's 'inserted' line missing (the reset after the menu closed)",
         edit(reblock(CAP, ("req", "eject", "loaded", "empty", "closed", "insert", "status", "reset"))), "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-NO-LOADED", "State of the Art's 'loaded' line missing (the reset inside the empty fields)",
         edit(reblock(SOTA, ("req", "eject", "empty", "status", "closed", "reset", "insert", "inserted"))), "INVALID", "ORDER", {"chosen": "3"})
    case("I-ORDER-SWAPPED-IN-EMPTY", "State of the Art chosen before Capricorn One, the resets inside the empty fields",
         edit(chain(reblock(WB, EMPTY), reblock(SOTA, EMPTY), swap_order)), "INVALID", "ORDER", {"chosen": "3"})
    case("I-LAST-SCENE-IN-EMPTY", "State of the Art's reset inside the empty fields and the log ending at its t=100",
         lambda: (reblock(SOTA, EMPTY)(G.build(W, sota_end=100)), True), "INVALID", "LAST-SCENE", {"last_t": "100"})

    def sota_second_reset(L):       # the title's reset is the FIRST after its load: a second reset at State of the Art's t=200, then t restarts
        k = max(i for i, l in enumerate(L) if l.startswith("[R0479] inserted: " + SOTA))
        j = next(i for i in range(k, len(L)) if L[i].startswith("[R0449 KS] t=200s "))
        tail = [re.sub(r"^\[R0449 KS\] t=(\d+)s ", lambda m: "[R0449 KS] t=%ds " % (int(m.group(1)) - 200), l) for l in L[j + 1:]]
        assert max(int(re.match(r"^\[R0449 KS\] t=(\d+)s ", l).group(1)) for l in tail if l.startswith("[R0449 KS] t=")) < G.sota_stop
        return L[:j + 1] + [REWOUND_LINE] + tail
    case("I-ORDER-SOTA-SECOND-RESET", "a second reset at State of the Art's t=200 (t then runs to 110): the title's reset is the first after its load, LAST-SCENE met",
         edit(sota_second_reset), "PASS", "-")
    case("I-LAST-SCENE", "the log ends at State of the Art's t=100 (before the last scene's stop)", g(sota_end=100), "INVALID", "LAST-SCENE", {"last_t": "100"})
    case("I-CAPTURE-LATE", "the banner missing (the capture started after power-on)", edit(lambda L: L[1:]), "INVALID", "CAPTURE-LATE")
    case("I-WRONG-IMAGE", "the banner of r0577-f", edit(lambda L: [L[0].replace("r0579-f", "r0577-f")] + L[1:]), "INVALID", "WRONG-IMAGE", {"image": "r0577-f"})
    case("I-SECOND-INVALID", "a second invalid capture (I-NOLINE again, --second)", edit(lambda L: [l for l in L if not l.startswith("[R0579] presented area:")]),
         "STOP", "SECOND-INVALID BOOT-LINE-MISSING", second=True)
    # [the coordinator's note, 2026-12-04: the Pico unplugged for good, UART0 RX (GPIO15, no pull, uart0.c:134-136) floating] In r0579-f (usb-kbd=on) nothing reads RX: kbd_input_poll takes
    # the USB cells only (kbd_input.c, AM_CORES_USB_KBD), the PL011 is polled with every interrupt masked (uart0.c:157), so uart_rx_overruns (counted only on a read, uart0.c:252)
    # and the bridge's kbd_bad_sync / kbd_bad_frame / kbd_seq_gaps cannot move from RX noise, and no reader row reads them. The case shows that even if they did move, the
    # verdict would not.
    def rx_noise(L):
        out = []
        for l in L:
            if l.startswith("[R0449 KS] t="):
                l = re.sub(r" uart_rx_overruns=\d+", " uart_rx_overruns=37", l)
                l = re.sub(r" kbd_bad_sync=\d+", " kbd_bad_sync=12", l)
                l = re.sub(r" kbd_bad_frame=\d+", " kbd_bad_frame=5", l)
                l = re.sub(r" kbd_seq_gaps=\d+", " kbd_seq_gaps=3", l)
            out.append(l)
        assert any(" uart_rx_overruns=37" in l for l in out) and any(" kbd_bad_frame=5" in l for l in out)
        return out
    case("I-RX-NOISE", "floating RX (the Pico unplugged): uart_rx_overruns, kbd_bad_sync, kbd_bad_frame, kbd_seq_gaps non-zero on every status line", edit(rx_noise), "PASS", "-")
    case("I-NOSTMT", "no statement", g(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-STMT-MISSINGKEY", "the statement without firmware_same", g(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("firmware_same",)))
    case("I-BADKEY", "a key outside its words (tearing_seen: forse)", g(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"tearing_seen": "forse"}))
    case("I-BADKEY-NAME", "an unknown key", g(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("colours_ok: yes",)))
    for k, v, c in (("wb_bands_as_told", "no", "WB-BANDS"), ("wb_right_blue", "no", "WB-BLUE"), ("capricorn_as_told", "no", "CAPRICORN"), ("sota_left_frame_whole", "no", "SOTA-LEFT"),
                    ("right_strip_wrong", "yes", "RIGHT-STRIP")):
        case("I-%s" % c, "%s: %s" % (k, v), g(), "PARTIAL", c, stmt=stmt_text({k: v}))
    case("I-MID-WB-NO", "NOT WIDENED and wb_bands_as_told no: no width judgement", g(boot=B["MID-REFUSED"]), "NOT WIDENED", "MID-REFUSED; then PASS",
         stmt=stmt_text({"wb_bands_as_told": "no"}))
    case("I-MID-STRIP", "NOT WIDENED and right_strip_wrong yes: still decisive", g(boot=B["MID-REFUSED"]), "NOT WIDENED", "MID-REFUSED; then PARTIAL RIGHT-STRIP",
         stmt=stmt_text({"right_strip_wrong": "yes"}))
    for k, v, c in (("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"), ("firmware_same", "no", "FW-CHANGED"), ("picture_sound_usual", "no", "SOUND-NOT-USUAL")):
        case("I-%s" % c, "%s: %s" % (k, v), g(), "STOP", c, stmt=stmt_text({k: v}))
    case("I-PARTIAL-AND-STUTTER", "wb_right_blue no AND stutter yes: row 7 before row 8", g(), "PARTIAL", "WB-BLUE", stmt=stmt_text({"wb_right_blue": "no", "stutter_or_flashing_seen": "yes"}))
    case("I-WORDS", "his prose in place of a key", g(), "NEEDS-KEY", "capricorn_as_told", stmt=stmt_text({"capricorn_as_told": "si', mi sembra giusto"}))
    case("I-SI", "his Italian 'si' in place of yes (the plan asks si/no): reads yes", g(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "wb_right_blue": "S\u00ec"}))
    case("I-SI-NO", "his 'si' to stutter_or_flashing_seen reads yes: STOP", g(), "STOP", "STUTTER", stmt=stmt_text({"stutter_or_flashing_seen": "si"}))
    case("I-YES-CASE", "'Yes' capitalised reads yes", g(), "PASS", "-", stmt=stmt_text({"firmware_same": "Yes"}))
    return C


def verdict_line(lines):
    v = [l for l in lines if l.startswith("VERDICT: ")]
    return v[-1] if len(v) == 1 else "NO-SINGLE-VERDICT (%d)" % len(v)


def structural(d):
    """the two readers share no function: neither imports the other or loads code at run time"""
    bad = []
    for me, other in (("read_s1.py", "read_s1b"), ("read_s1b.py", "read_s1")):
        src = open(os.path.join(d, me), encoding="utf-8").read()
        for ln in src.split("\n"):
            s = ln.strip()
            if re.match(r"^(import|from)\s", s) and not re.match(r"^import (re|sys)$", s):
                bad.append("%s imports more than re/sys: %s" % (me, s))
        for w in ("importlib", "__import__", "exec(", "eval(", "sys.path", "spec_from_file_location", "runpy"):
            if w in src:
                bad.append("%s names %s" % (me, w))
        code = "\n".join(l for l in src.split('"""', 2)[2].split("\n") if not l.strip().startswith("#"))
        if re.search(r"\b%s\b" % other, code):
            bad.append("%s names %s outside its docstring" % (me, other))
    return bad


def main(argv):
    d = HERE
    if "--readers" in argv:
        d = argv[argv.index("--readers") + 1]
    quiet = "--quiet" in argv
    A = load(os.path.join(d, "read_s1.py"), "r0579_read_s1")
    Bm = load(os.path.join(d, "read_s1b.py"), "r0579_read_s1b")
    if A.TITLES != tuple(Bm.CHOICES) or A.SOTA_STOP_S != Bm.LAST_SCENE_T:
        print("[FAIL] the two readers' sheet constants differ (titles, the last scene's stop)")
        return 1
    G = Good(A.TITLES, A.SOTA_STOP_S)
    BL = boot_lines()
    need = {"WIDE", "WIDE-PADDED", "WIDE-N4", "MID-SHORT", "MID-REFUSED", "MID-NARROW", "STD-2", "STD-2-REREQ", "STD-NARROW", "STD-NARROW-MID"}
    if set(BL) != need:
        print("[FAIL] the real function printed the forms %s, not %s" % (sorted(BL), sorted(need)))
        return 1
    fails = 0
    for b in structural(d):
        print("[FAIL] structure: " + b)
        fails += 1
    # the grammar on every line the real function prints, in both readers (7.6: "the WIDE line is what the real function prints"; the fall-back lines for their structs)
    for form, line in sorted(BL.items()):
        pa = A.parse_boot(line)
        pb = Bm.cut_boot(line)
        fa = pa[0] if pa else None
        fb = pb["form"] if pb else None
        want = {"STD-2-REREQ": "STD-2", "WIDE-PADDED": "WIDE", "WIDE-N4": "WIDE"}.get(form, form)
        wa = (pa[1], pa[2]) if pa else None
        wb = (pb["width"], pb["pitch"]) if pb else None
        ok = fa == want and fb == want and wa == wb
        if not ok or not quiet:
            print("  [%s] grammar %s: read_s1 %s %s, read_s1b %s %s" % ("PASS" if ok else "FAIL", form, fa, wa, fb, wb))
        fails += 0 if ok else 1
    tmp = tempfile.mkdtemp(prefix="r0579_inj.", dir=os.environ.get("TMPDIR"))
    try:
        C = cases(G, BL)
        for cid, what, build, ev, ec, dg, stmt, second in C:
            L, eol = build()
            cp = os.path.join(tmp, cid + ".log")
            open(cp, "w", encoding="latin-1").write("\n".join(L) + ("\n" if eol else ""))
            sp = None
            s = stmt_text() if stmt == "good" else stmt
            if s is not None:
                sp = os.path.join(tmp, cid + ".stmt.txt")
                open(sp, "w", encoding="utf-8").write(s)
            try:
                oa, _ = A.read(cp, sp, second)
                va = verdict_line(oa.lines)
            except Exception as e:      # a crash proves nothing about the rule
                va = "CRASH %s: %s" % (type(e).__name__, e)
            try:
                ob, _ = Bm.read(cp, sp, second)
                vb = verdict_line(ob)
            except Exception as e:
                vb = "CRASH %s: %s" % (type(e).__name__, e)
            m = re.match(r"^VERDICT: (.*) \| CAUSE: (.*) \| DIGITS: (.*)$", va)
            ok = va == vb and m is not None and m.group(1) == ev and m.group(2) == ec
            if ok and dg:
                have = dict(x.split("=", 1) for x in m.group(3).split(" ") if "=" in x)
                ok = all(have.get(k) == v for k, v in dg.items())
            if not ok or not quiet:
                print("  [%s] %s: %s -> %s%s" % ("PASS" if ok else "FAIL", cid, what, va if va == vb else "read_s1 %r / read_s1b %r" % (va, vb),
                                                "" if ok else "   (declared: %s | %s %s)" % (ev, ec, dg)))
            fails += 0 if ok else 1
        print("inject_s1: %d cases, %d grammar lines, %s" % (len(C), len(BL), "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
    finally:
        subprocess.run(["rm", "-rf", tmp])
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
