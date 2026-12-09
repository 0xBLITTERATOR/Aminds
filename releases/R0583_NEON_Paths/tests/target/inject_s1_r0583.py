#!/usr/bin/env python3
"""inject_s1_r0583.py - THE OWNER'S RULE 3 (2026-11-25), R0583's own (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; specs/neon_paths.md
revision 4, NP-14.4; docs/gate1/sitting_plan.txt revision 3, the foreseen failures g1..g7; inject_s1_r0582.py's shape). Model in force: Opus 5.5. Written at Gate 3,
before any capture of an R0583 image exists.

Every foreseen failure of the sitting S1 that a capture can show is INJECTED on the PC into a good log, and BOTH readers (read_s1_r0583.py, read_s1b_r0583.py) must
give the declared VERDICT and CAUSE (and the declared digits, ALSO APPLIES ranks and REPORTED rows) and agree to the digit on every line that carries a reading
(VERDICT, ALSO APPLIES, REPORTED).

THE GOOD LOG: R0582's REAL committed S1 capture (r0582_s1_f2.log, this release's byte-identical copy of logs/r0582_s1_f2.log, sha256 pinned in both readers; Spooky
Town as Wb13_1.adf, to t=1110, drained; every boot line and status line produced by the real printing code), with ONE edit: the banner retagged r0582-f -> r0583-f
and the token " simd=neon" inserted after " usb-pad2=on", where src/hal/rpi4/CMakeLists.txt appends it (NP-5.7: after usb-pad2=on, before ext-drives=on). The
machine is the same (NP-14.2), so R0582's status lines are what an R0583 image that held rule L would print; every failure is an edit of one or more of its lines.
The base for rule L is the same capture UNEDITED, read in place by the readers; so on the good log the change against R0582 is zero at every window.
THE FAULT LINES are the board's own grammar, read from src/hal/rpi4/smp_rpi4.c (smp_core0_fatal: "\\n[SMP] FATAL core 0 el=1 vec=D esr=0xH8 elr=0xH16 far=0xH16
spsr=0xH16 ec=<name> halted"; the W1 latched warning on a status line: " WARNING smp: core N fault esr=0xH8 elr=0xH16 far=0xH16 el=D vec=D benchmark=void";
smp_put_hex prints "0x" and upper-case digits) and board_cores.c (board_cores_fatal_line: "FATAL cores-stall wait=<name> awaited=D replayed=D pub=D bus=D paula=D
pending=D elapsed=D site=status|step|switch"). The ESR values: EC in bits 31..26, IL (bit 25) set, ISS 0 - EC 0x07 (the FP/SIMD access trap, ARM ARM D17.2.37,
"Access to SVE, Advanced SIMD or floating-point functionality trapped by CPACR_EL1.FPEN") gives 0x07 << 26 | 1 << 25 = 0x1E000000; EC 0x25 (data abort, same EL)
with ISS 0x45 (a translation fault, level 1, write) gives 0x96000045. The readers judge the EC and the name, not the ISS.
THE STATEMENT: the six keys of the plan as expected (sprites_wrong no, sound_wrong no, picture_sound_usual yes, stutter_or_flashing_seen no, streaks_or_tearing_seen
no, firmware_same yes) and a note line.
Usage: python3 -I -B inject_s1_r0583.py [--readers DIR] [--quiet]   exit 0 iff every case reads as declared in both readers and they agree to the digit;
       --readers DIR reads read_s1_r0583.py / read_s1b_r0583.py from DIR (mutate_read_s1_r0583.sh)
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
BASE_LOG = os.path.join(HERE, "r0582_s1_f2.log")
GOOD_STMT = {"sprites_wrong": "no", "sound_wrong": "no", "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no", "streaks_or_tearing_seen": "no",
             "firmware_same": "yes"}
ESR_FPSIMD = "0x1E000000"     # EC 0x07 << 26 | IL (see the docstring)
ESR_DABT = "0x96000045"       # EC 0x25 << 26 | IL | ISS 0x45
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
# the R0582 S1 figures of the leg t=5..365, read from the capture at Gate 3 and declared here BEFORE the readers ran on it (73 windows, 11 negative, the worst
# -1920 at t=110, the median 2784): the R2 line of the good log must carry exactly these, twice (R0583's and R0582's: the same capture)
R2_GOOD = ("REPORTED: R2 VS-R0582 windows=73 negative=11 worst=-1920@t=110 median=2784 | R0582 windows=73 negative=11 worst=-1920@t=110 median=2784 | change: "
           "largest fall 0@t=5, largest rise +0@t=5, 73 windows compared (a rise is not a gain of the kernel)")


def load(path, name):
    sp = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def base_lines():
    raw = open(BASE_LOG, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1")
    L = raw.split("\n")
    if L[-1] != "":
        raise SystemExit("[FAIL] %s does not end with a newline" % BASE_LOG)
    return L[:-1]


def good_lines():
    out, n = [], 0
    for l in base_lines():
        if l.startswith("=== Aminds IMAGE: r0582-f ["):
            if " usb-pad2=on ext-drives=on " not in l:
                raise SystemExit("[FAIL] R0582's banner has no ' usb-pad2=on ext-drives=on ': the token's place is not where the CMakeLists puts it")
            l = l.replace("=== Aminds IMAGE: r0582-f [", "=== Aminds IMAGE: r0583-f [").replace(" usb-pad2=on ext-drives=on ", " usb-pad2=on simd=neon ext-drives=on ")
            n += 1
        out.append(l)
    if n != 1:
        raise SystemExit("[FAIL] R0582's capture has %d banners" % n)
    return out


def stmt_text(over=None, drop=(), extra=()):
    d = dict(GOOD_STMT)
    d.update(over or {})
    return "\n".join(["%s: %s" % (k, v) for k, v in d.items() if k not in drop] + list(extra) + ["note: tutto come detto"]) + "\n"


def tof(l):
    m = STATUS.match(l)
    return int(m.group(1)) if m else None


def verdict_lines(lines):
    return [l for l in lines if l.startswith(("VERDICT: ", "ALSO APPLIES: ", "REPORTED: "))]


def fatal0(ec, esr):
    return "[SMP] FATAL core 0 el=1 vec=0 esr=%s elr=0x0000000000081F40 far=0x0000000000000000 spsr=0x00000000600003C5 ec=%s halted" % (esr, ec)


def latched(core, esr):
    return " WARNING smp: core %d fault esr=%s elr=0x0000000000082A10 far=0x0000000000000000 el=1 vec=0 benchmark=void" % (core, esr)


STALL = "FATAL cores-stall wait=merge awaited=1203 replayed=1202 pub=1203 bus=1203 paula=1203 pending=1 elapsed=40000 site=step"


def cases(tmp):
    C = []

    def case(cid, what, build, ev, ec, dg=None, also=(), rep=("R2", "R5"), stmt="good", second=False, opts=None, alsod=None):
        # alsod: {rank: "CAUSE | DIGITS"} - an ALSO APPLIES row's cause and digits, declared like the head's (Gate 3 TA-6: a halted capture reads INVALID
        # SHORT-CAPTURE at the head, and the STOP under it must still name NEON-NOT-EXECUTED with its core, or FATAL with its ec)
        o = dict(opts or {})
        if alsod:
            o["alsod"] = alsod
        C.append((cid, what, build, ev, ec, dg or {}, set(also), set(rep) if rep is not None else None, stmt, second, o))

    # the edits: each takes the good lines and returns (lines, ends with a newline)
    def G(*fns, eol=True):
        def b():
            L = good_lines()
            for f in fns:
                L = f(L)
            return L, eol
        return b

    def st(t, **kv):
        """edit status line t: lead/late together; any other key=value token in place (must exist)"""
        def f(L):
            out, hit = [], 0
            for l in L:
                if tof(l) == t:
                    hit += 1
                    for k, v in kv.items():
                        if k == "lead":
                            l, n = re.subn(r" lead_min_us=(-?\d+|none) late=(\d+)", " lead_min_us=%d late=%d" % (v[0], v[1]), l)
                        elif k == "drop":
                            l, n = re.subn(r" %s=\S+" % v, "", l)
                        elif k == "tail":
                            l, n = l + v, 1
                        else:
                            l, n = re.subn(r" %s=\S+" % k, " %s=%s" % (k, v), l, count=1)
                        if n != 1:
                            raise SystemExit("[FAIL] the fixture: %s not edited once on t=%d" % (k, t))
                out.append(l)
            if hit != 1:
                raise SystemExit("[FAIL] the fixture: t=%d is %d status lines" % (t, hit))
            return out
        return f

    def every_status(fn, frm=5):
        return lambda L: [fn(l) if tof(l) is not None and tof(l) >= frm else l for l in L]

    def ins_after_status(t, *new):
        def f(L):
            k = next(i for i, l in enumerate(L) if tof(l) == t)
            return L[:k + 1] + list(new) + L[k + 1:]
        return f

    def ins_after(prefix, *new):
        def f(L):
            k = next(i for i, l in enumerate(L) if l.startswith(prefix))
            return L[:k + 1] + list(new) + L[k + 1:]
        return f

    def cut_after_status(t, *tail):
        """the capture ends after status line t, then the tail lines (the board's halt)"""
        def f(L):
            k = next(i for i, l in enumerate(L) if tof(l) == t)
            return L[:k + 1] + list(tail)
        return f

    def banner(fn):
        return lambda L: [fn(l) if l.startswith("=== Aminds IMAGE: ") else l for l in L]

    def trunc(L):
        L = list(L)
        L[-1] = L[-1][:80]
        return L

    base_bad = os.path.join(tmp, "r0582_s1_f2.one-byte-changed.log")
    raw = bytearray(open(BASE_LOG, "rb").read())
    raw[-3] = (raw[-3] + 1) % 256
    open(base_bad, "wb").write(bytes(raw))
    absent = os.path.join(tmp, "absent.log")
    W10 = "window t=10; R0582 lead=78 late=0; structure NOT-GIVEN"
    RLF = ("5 FAIL RULE-L",)
    SHORT5 = ("5 INVALID",)
    HALT = ("3 STOP", "5 INVALID")   # a halted capture (R0582's ranking, his "lascia cosi'" on R0582's F-7; Gate 3 TA-6): INVALID SHORT-CAPTURE at the head

    # ---- the good sittings
    case("I-GOOD", "R0582's capture as an R0583 image: tag r0583-f, ' simd=neon' once, rule L held, the six keys as expected", G(), "PASS", "-")
    case("I-GOOD-SAME", "the good sitting read with check_cck_structure.sh's SAME", G(), "PASS", "-", opts={"cck": "SAME"})
    case("I-SI", "'si' and 'Si'' read yes", G(), "PASS", "-", stmt=stmt_text({"firmware_same": "si", "picture_sound_usual": "Si'"}))
    # ---- g1: the wrong image (rank 2)
    case("I-G1-NOSIMD", "g1: the banner without ' simd=neon' (an image built with the kernels off)", G(banner(lambda l: l.replace(" simd=neon", ""))),
         "INVALID", "WRONG-IMAGE", {"simd": "absent"})
    case("I-G1-R0582", "g1: R0582's image itself (banner r0582-f, no token): the tag first", lambda: (base_lines(), True), "INVALID", "WRONG-IMAGE", {"tag": "r0582-f"})
    case("I-G1-TWICE", "the token twice in the banner", G(banner(lambda l: l.replace(" simd=neon", " simd=neon simd=neon"))), "INVALID", "WRONG-IMAGE",
         {"simd": "twice"})
    case("I-G1-LAST", "the token last inside the brackets (before ']'): read once", G(banner(lambda l: l.replace(" simd=neon", "").replace("] ===", " simd=neon] ==="))),
         "PASS", "-")
    case("I-G1-NEAR", "'simd=neon2' (not the token)", G(banner(lambda l: l.replace(" simd=neon", " simd=neon2"))), "INVALID", "WRONG-IMAGE", {"simd": "absent"})
    case("I-G1-OUTSIDE", "the token after the brackets, not inside them", G(banner(lambda l: l.replace(" simd=neon", "").replace("] ===", "] simd=neon ==="))),
         "INVALID", "WRONG-IMAGE", {"simd": "absent"})
    # ---- g2: NEON not executed (rank 3)
    case("I-G2-C0-HALT", "g2: core 0 traps on the Paula kernel after t=60: '[SMP] FATAL core 0 ... ec=fp-simd-trap halted', the capture ends there",
         G(cut_after_status(60, "", fatal0("fp-simd-trap", ESR_FPSIMD))), "INVALID", "SHORT-CAPTURE", {"last_t": "60"}, also=HALT,
         alsod={"3": "NEON-NOT-EXECUTED | core=0 line=*"})
    case("I-G2-C0-FULL", "g2: the core-0 line inside a full capture (the halt not reached: a reader that needs the end must still name it)",
         G(ins_after_status(60, "", fatal0("fp-simd-trap", ESR_FPSIMD))), "STOP", "NEON-NOT-EXECUTED", {"core": "0"})
    case("I-G2-C0-BOOT", "g2: core 0 traps at the first Paula block, before any status line", G(ins_after("[R0546] flip core: anchored", "", fatal0("fp-simd-trap", ESR_FPSIMD)),
         lambda L: L[:next(i for i, l in enumerate(L) if l.startswith("[SMP] FATAL core 0 ")) + 1]), "INVALID", "SHORT-CAPTURE", {"last_t": "0"}, also=HALT, rep=("R2",),
         alsod={"3": "NEON-NOT-EXECUTED | core=0 line=*"})
    case("I-G2-C1-LATCHED", "g2: core 1's trap latched, printed on every status line from t=60 (the W1 warning, EC 0x07 in esr)",
         G(every_status(lambda l: l + latched(1, ESR_FPSIMD), frm=60)), "STOP", "NEON-NOT-EXECUTED", {"core": "1"})
    case("I-G2-C3-AFTER-C1-DABT", "core 1 latched a data abort, core 3 an FP/SIMD trap, on the same line: the NEON one is found, core 3",
         G(every_status(lambda l: l + latched(1, ESR_DABT) + latched(3, ESR_FPSIMD), frm=60)), "STOP", "NEON-NOT-EXECUTED", {"core": "3"})
    case("I-G2-STALL-HALT", "g2 as the board prints a core-1 trap on the cores path (F-1): core 0's wait expires, 'FATAL cores-stall ... site=step', the capture ends",
         G(cut_after_status(60, STALL)), "INVALID", "SHORT-CAPTURE", {"last_t": "60"}, also=HALT, alsod={"3": "CORES-STALL | line=*"})
    case("I-G2-C1-DABT", "core 1 latched a data abort (EC 0x25): a WARNING, not NEON", G(every_status(lambda l: l + latched(1, ESR_DABT), frm=60)), "STOP", "WARNING")
    case("I-G2-LOWER-HEX", "a core-0 line with esr in lower case and no 0x (not the board's grammar): any FATAL, ec unread",
         G(cut_after_status(60, "", fatal0("fp-simd-trap", "1e000000"))), "INVALID", "SHORT-CAPTURE", {"last_t": "60"}, also=HALT, alsod={"3": "FATAL | ec=none line=*"})
    # ---- g7: a FATAL that is not NEON
    case("I-G7-DABT-HALT", "g7: core 0's data abort after t=60, the capture ends there", G(cut_after_status(60, "", fatal0("dabt-same", ESR_DABT))), "INVALID",
         "SHORT-CAPTURE", {"last_t": "60"}, also=HALT, alsod={"3": "FATAL | ec=dabt-same line=*"})
    case("I-G7-DABT-FULL", "g7: the data abort line inside a full capture", G(ins_after_status(60, "", fatal0("dabt-same", ESR_DABT))), "STOP", "FATAL", {"ec": "dabt-same"})
    case("I-G7-UNNAMED", "an EC without a name (smp_ec_name NULL: printed as 0x3F)", G(cut_after_status(60, "", fatal0("0x3F", "0xFE000000"))), "INVALID",
         "SHORT-CAPTURE", {"last_t": "60"}, also=HALT, alsod={"3": "FATAL | ec=0x3F line=*"})
    # ---- g3: the capture
    case("I-G3-SHORT", "g3: the capture ends at t=385", G(cut_after_status(385)), "INVALID", "SHORT-CAPTURE", {"last_t": "385"})
    case("I-G3-390", "the capture ends at t=390: long enough", G(cut_after_status(390)), "PASS", "-")
    case("I-G3-NOTDRAINED", "g3: a USB record after the last status line", G(lambda L: L + ["[USBH] note t=999999 what=players n=1 m=1 d0=4 d1=0 p2=0 #99"]),
         "INVALID", "LOG-NOT-DRAINED")
    case("I-G3-TORN-REC", "the capture cut inside a USB record", G(lambda L: L + ["[USBH] note t=99"], eol=False), "INVALID", "LOG-NOT-DRAINED")
    case("I-G3-TRUNC", "the capture cut inside a status line", G(trunc, eol=False), "INVALID", "TRUNCATED")
    case("I-G3-SECOND", "a second invalid capture (--second)", G(trunc, eol=False), "STOP", "SECOND-INVALID TRUNCATED", second=True)
    case("I-NOT-SPOOKY", "another diskette loaded", G(lambda L: [re.sub(r"sha256=[0-9a-f]{64}", "sha256=" + "ab" * 32, l) if l.startswith("[R0463] storage: loaded Wb13")
                                                             else l for l in L]), "INVALID", "NOT-SPOOKY")
    # ---- g6: two images
    case("I-G6-DOUBLE-BANNER", "g6: the banner printed twice", G(lambda L: [x for l in L for x in ([l, l] if l.startswith("=== Aminds IMAGE: ") else [l])]),
         "INVALID", "TWO-ID", {"count": "2"})
    case("I-G6-TWO-IMAGES", "g6: R0582's image booted first (its head to the area line), then R0583's", G(lambda L: base_lines()[:59] + L), "INVALID", "TWO-ID",
         {"count": "2"}, also=("2 INVALID",))
    # ---- g4: rule L (rank 5)
    case("I-G4-T10-5001", "g4: lead -5001 at t=10", G(st(10, lead=(-5001, 44))), "FAIL RULE-L", W10,
         {"t": "10", "lead": "-5001", "late": "44", "worst_t": "10", "worst_lead": "-5001", "r0582_lead": "78", "r0582_late": "0"})
    case("I-G4-T10-5000", "g4: lead -5000 at t=10: the boundary holds", G(st(10, lead=(-5000, 44))), "PASS", "-")
    case("I-G4-T200", "lead -5001 at t=200", G(st(200, lead=(-5001, 3))), "FAIL RULE-L", "window t=200; R0582 lead=-227 late=1; structure NOT-GIVEN", {"t": "200"})
    case("I-G4-T365", "lead -5001 at t=365 (the leg's last window)", G(st(365, lead=(-5001, 3))), "FAIL RULE-L", "window t=365; R0582 lead=*", {"t": "365"})
    case("I-G4-T370", "lead -9000 at t=370: after the leg", G(st(370, lead=(-9000, 80))), "PASS", "-")
    case("I-G4-WORST", "violations at t=10 (-5001) and t=200 (-9000): the first decides, the worst is in the digits", G(st(10, lead=(-5001, 44)), st(200, lead=(-9000, 70))),
         "FAIL RULE-L", W10, {"t": "10", "worst_t": "200", "worst_lead": "-9000"})
    case("I-G4-DIFFERS", "a violation with check_cck_structure.sh DIFFERS", G(st(10, lead=(-5001, 44))), "FAIL RULE-L", W10.replace("NOT-GIVEN", "DIFFERS"),
         opts={"cck": "DIFFERS"})
    case("I-RATIO", "ratio 99 at t=50: STOP, rule L under it", G(st(50, ratio=99)), "STOP", "RATIO", {"t": "50"}, also=RLF)
    case("I-THROTTLE", "throttled at t=50: STOP, rule L under it", G(st(50, throttled="0x00050005")), "STOP", "THROTTLED", also=RLF)
    case("I-THROTTLE-30", "throttled at t=30: before t=35, not read", G(st(30, throttled="0x00050005")), "PASS", "-")
    case("I-BASE-ABSENT", "R0582's capture absent", G(), "BASE-ABSENT", "absent", opts={"base": absent}, rep=None)
    case("I-BASE-HASH", "R0582's capture with one byte changed", G(), "BASE-ABSENT", "sha256-differs", opts={"base": base_bad}, rep=None)
    case("I-BASE-ABSENT-LEAD", "the base absent and a violation at t=10", G(st(10, lead=(-5001, 44))), "FAIL RULE-L", "window t=10; BASE-ABSENT; structure NOT-GIVEN",
         opts={"base": absent}, rep=None)
    case("I-MENU-200", "the menu opened at t=200: the leg too short", G(ins_after_status(200, "[R0564] menu opened at field 10010")), "INVALID", "RULE-L-SHORT",
         {"leg_last": "200"})
    case("I-MENU-370", "the menu at t=370 and lead -9000 at t=375", G(ins_after_status(370, "[R0564] menu opened at field 18510"), st(375, lead=(-9000, 80))), "PASS", "-")
    # ---- g5: his words (rank 4)
    case("I-G5-SPRITES", "g5: sprites_wrong yes", G(), "STOP-STATEMENT", "SPRITES", stmt=stmt_text({"sprites_wrong": "yes"}))
    case("I-G5-SOUND", "g5: sound_wrong si'", G(), "STOP-STATEMENT", "SOUND", stmt=stmt_text({"sound_wrong": "si'"}))
    case("I-G5-BOTH", "sprites and sound", G(), "STOP-STATEMENT", "SPRITES + SOUND", stmt=stmt_text({"sprites_wrong": "yes", "sound_wrong": "yes"}))
    case("I-G5-SPRITES+L", "g5: sprites yes AND rule L failed at t=10: the statement first, rule L printed under it", G(st(10, lead=(-5001, 44))), "STOP-STATEMENT",
         "SPRITES", also=RLF, stmt=stmt_text({"sprites_wrong": "yes"}))
    case("I-G5-STREAKS", "streaks_or_tearing_seen yes", G(), "STOP-STATEMENT", "STREAKS-TEAR", stmt=stmt_text({"streaks_or_tearing_seen": "yes"}))
    case("I-G5-NOT-USUAL", "picture_sound_usual no (Gate 3 D-R2: a STOP of his words)", G(), "STOP-STATEMENT", "NOT-USUAL", stmt=stmt_text({"picture_sound_usual": "no"}))
    # ---- the other hard faults (rank 3) and the image's lines
    case("I-WARN", "a WARNING flip-stall line", G(ins_after("[R0546] flip core: anchored", "WARNING flip-stall: 50 fields unconsumed")), "STOP", "WARNING")
    case("I-SPAN", "WARNING flip-span", G(ins_after("[R0546] flip core: anchored", "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted")),
         "STOP", "SPAN")
    case("I-FSTALL", "fstall=1 on the last status line", G(st(1110, fstall=1)), "STOP", "FSTALL")
    case("I-FMIS", "fmis=1 on the last status line", G(st(1110, fmis=1)), "STOP", "ECHO", {"fmis": "1"})
    case("I-MIX", "mix=1 on the last status line", G(st(1110, mix=1)), "STOP", "MIX")
    case("I-TORN", "' flip: torn' at t=50", G(lambda L: [l.replace(" flip: on ", " flip: torn ") if tof(l) == 50 else l for l in L]), "STOP", "FLIP-TORN")
    case("I-STOPPED", "the stage stopped (code 3) after t=55: a short capture with the STOP under it (as every halt)",
         G(cut_after_status(55, "", "*** R0449: the Kickstart stage STOPPED (code 3) - send the whole capture, do not interpret it. Halting. ***")), "INVALID", "SHORT-CAPTURE",
         {"last_t": "55"}, also=("3 STOP", "5 INVALID"))
    case("I-INITFAIL", "the init failure text", G(ins_after("[R0497] short path:", "[R0449] fb/audio init failed - no Kickstart stage. Halting.")), "STOP", "INIT-FAILED")
    case("I-KEYS-ABSENT", "fcl/fcmax absent at t=200", G(st(200, drop="fcl"), st(200, drop="fcmax")), "INVALID", "KEYS-ABSENT")
    case("I-NOCLEAN", "fcmax=0 at t=200 where fl grew", G(st(200, fcmax=0)), "STOP-NOCLEAN", "FCMAX-0", {"t": "200"})
    case("I-TALL-N4", "n=4 on every flip line of the tall grant", G(every_status(lambda l: l.replace(" flip: on n=5 ", " flip: on n=4 "))), "STOP", "TALL-BUT-N4", {"n": "4"})
    case("I-NOCLEANLINE", "no [R0582] line", G(lambda L: [l for l in L if not l.startswith("[R0582] picture clean:")]), "INVALID", "CLEAN-LINE-MISSING")
    case("I-NOAREA", "no [R0581] line", G(lambda L: [l for l in L if not l.startswith("[R0581] presented area:")]), "INVALID", "BOOT-LINE-MISSING", rep=None)
    # ---- the statement (rank 6) and REPORTED
    case("I-NOSTMT", "no statement", G(), "NO-STATEMENT", "MISSING", stmt=None)
    case("I-MISSINGKEY", "sound_wrong missing", G(), "NO-STATEMENT", "MISSING", stmt=stmt_text(drop=("sound_wrong",)))
    case("I-BADKEY", "sprites_wrong: forse", G(), "NO-STATEMENT", "BADKEY", stmt=stmt_text({"sprites_wrong": "forse"}))
    case("I-R0582-KEY", "R0582's streaks_seen: an unknown key here", G(), "NO-STATEMENT", "BADKEY", stmt=stmt_text(extra=("streaks_seen: no",)))
    case("I-WORDS", "prose in place of a key", G(), "NEEDS-KEY", "sound_wrong", stmt=stmt_text({"sound_wrong": "forse un poco"}))
    case("I-NOSTMT+L", "no statement and a violation: rule L first, the statement under it", G(st(10, lead=(-5001, 44))), "FAIL RULE-L", W10, also=("6 NO-STATEMENT",),
         stmt=None)
    case("I-STUTTER", "stutter_or_flashing_seen yes: reported", G(), "PASS", "-", rep=("R2", "R3", "R5"), stmt=stmt_text({"stutter_or_flashing_seen": "yes"}))
    case("I-FW-NO", "firmware_same no: reported", G(), "PASS", "-", rep=("R2", "R4", "R5"), stmt=stmt_text({"firmware_same": "no"}))
    # ---- precedence: no row masks another
    case("I-G2+SPRITES", "core 0's NEON trap and sprites yes: the fault first, his words under it", G(ins_after_status(60, "", fatal0("fp-simd-trap", ESR_FPSIMD))), "STOP",
         "NEON-NOT-EXECUTED", {"core": "0"}, also=("4 STOP-STATEMENT",), stmt=stmt_text({"sprites_wrong": "yes"}))
    case("I-G1+G2", "no token AND core 0's NEON trap: the image first, the fault under it", G(banner(lambda l: l.replace(" simd=neon", "")),
         ins_after_status(60, "", fatal0("fp-simd-trap", ESR_FPSIMD))), "INVALID", "WRONG-IMAGE", {"simd": "absent"}, also=("3 STOP",))
    case("I-NOTDRAINED+SPRITES", "undrained and sprites yes: INVALID with the words under it", G(lambda L: L + ["[USBH] note t=999999 what=players #99"]), "INVALID",
         "LOG-NOT-DRAINED", also=("4 STOP-STATEMENT",), stmt=stmt_text({"sprites_wrong": "yes"}))
    case("I-G7+L", "a data abort in a full capture and rule L failed: STOP FATAL, rule L under it", G(ins_after_status(60, "", fatal0("dabt-same", ESR_DABT)),
         st(10, lead=(-5001, 44))), "STOP", "FATAL", {"ec": "dabt-same"}, also=RLF)
    return C


def structural(d):
    """the two readers share no function: neither names nor imports the other; each imports only its own earlier readers (by path) and the standard modules"""
    bad = []
    a = open(os.path.join(d, "read_s1_r0583.py"), encoding="utf-8").read()
    b = open(os.path.join(d, "read_s1b_r0583.py"), encoding="utf-8").read()
    ca, cb = a.split('"""', 2)[2], b.split('"""', 2)[2]
    if re.search(r"read_s1b_r058[123]", ca):
        bad.append("read_s1_r0583.py names a second reader")
    if re.search(r"\bread_s1_r058[123]\b", cb):
        bad.append("read_s1b_r0583.py names a first reader")
    for me, src, ok in (("read_s1_r0583.py", ca, r"^import (hashlib|importlib\.util|os|re|statistics|sys)$"),
                        ("read_s1b_r0583.py", cb, r"^import (hashlib|importlib\.util|sys)$")):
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
    A = load(os.path.join(d, "read_s1_r0583.py"), "r0583_read_s1")
    Bm = load(os.path.join(d, "read_s1b_r0583.py"), "r0583_read_s1b")
    consts = [(A.TAG, Bm.WANT), (A.TOKEN.strip(), Bm.SIMD), (A.RULE, Bm.WANT_RULE), (A.CAPTURE_END, Bm.END_T), (A.LEG_END, Bm.LEG_T), (A.LEG_NEED, Bm.NEED_T),
              (A.LEAD_MIN, Bm.LIMIT), (A.THR_FROM, Bm.THROTTLE_FROM), (A.RATIO_FROM, Bm.RATIO_AFTER), (A.N_BUF, Bm.BUFFERS), (A.TALL_H, Bm.TALL),
              (A.NOCLEAN_FL, Bm.FL_STEP), (A.BASE_SHA, Bm.R0582_SHA256), (list(A.KEYS), Bm.ASK), (list(A.ORDER), Bm.LADDER), (list(A.KEYS), list(GOOD_STMT))]
    const_bad = [c for c in consts if c[0] != c[1]]
    fails = len(const_bad)
    if const_bad:
        print("[FAIL] the two readers' sheet constants differ: %s (the cases still run)" % const_bad)
    for bmsg in structural(d):
        print("[FAIL] structure: " + bmsg)
        fails += 1
    tmp = tempfile.mkdtemp(prefix="r0583_inj.", dir=os.environ.get("TMPDIR"))
    try:
        C = cases(tmp)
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
                if also is not None and al != also:
                    why.append("also %s" % sorted(al))
                for ar, want in sorted(opts.get("alsod", {}).items()):
                    got = [re.sub(r"^ALSO APPLIES: rank \S+ \S+ \| CAUSE: (.*) \| DIGITS: (.*)$", r"\1 | \2", x) for x in va if x.startswith("ALSO APPLIES: rank %s " % ar)]
                    if len(got) != 1 or not (got[0] == want or (want.endswith("*") and got[0].startswith(want[:-1]))):
                        why.append("also rank %s reads %r, declared %r" % (ar, got, want))
                rp = {x.split(" ")[1] for x in va if x.startswith("REPORTED: ")}
                if rep is not None and rp != rep:
                    why.append("reported %s" % sorted(rp))
                if cid in ("I-GOOD", "I-GOOD-SAME", "I-SI", "I-G3-390", "I-G1-LAST") and R2_GOOD not in va:
                    why.append("the R2 line is not the declared one: %r" % [x for x in va if x.startswith("REPORTED: R2")])
            ok = not why
            if ok and cid in ("I-GOOD", "I-G1-NOSIMD", "I-G2-C0-HALT", "I-G2-C1-LATCHED", "I-G7-DABT-HALT", "I-G4-T10-5001", "I-G3-SECOND", "I-G4-DIFFERS",
                              "I-BASE-ABSENT", "I-G5-SPRITES+L"):
                args = [cp] + ([sp] if sp else []) + (["--second"] if second else []) + ["--cck", cck, "--base", base]
                for rd in ("read_s1_r0583.py", "read_s1b_r0583.py"):
                    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(d, rd)] + args, capture_output=True, text=True)
                    if verdict_lines(r.stdout.split("\n")) != va:
                        ok = False
                        why.append("the command line of %s differs" % rd)
            if not ok or not quiet:
                print("  [%s] %s: %s -> %s%s" % ("PASS" if ok else "FAIL", cid, what, " / ".join(va) if va == vb else "A %r / B %r" % (va, vb),
                                               "" if ok else "   (declared: %s | %s %s also=%s rep=%s; %s)" % (ev, ec, dg, also and sorted(also), rep and sorted(rep),
                                                                                                     "; ".join(why))))
            fails += 0 if ok else 1
        print("inject_s1_r0583: %d cases; %s" % (len(C), "every case as declared, the readers agree to the digit" if not fails else "%d FAILED" % fails))
    finally:
        shutil.rmtree(tmp)          # the one directory mkdtemp made above
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
