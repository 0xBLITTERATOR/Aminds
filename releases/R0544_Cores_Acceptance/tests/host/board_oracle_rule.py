#!/usr/bin/env python3
"""R0544 (ADR-0083 D2, RATIFIED by Francesco 2026-10-15, "R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."; specs/cores_acceptance.md section 4)
THE VERDICT OF THE BOARD ORACLE on the two titles R0542 did not sit: boot 1 Capricorn One, boot 2 Workbench 1.3, each one cold boot of the hash image H
(r0544-bench-h by default; --image-name), made on R0546's final image under A-Q2 (b) (ADR-0083, A4 b). It computes the rule of D2.2; it makes no comparison of its own
(tools/board_compare_exit.sh does, and writes the EXIT line); it judges nothing beyond the rule.

    python3 -I -B board_oracle_rule.py --id COMMIT [--image-name NAME] [--firmware-note TEXT] CAP1 CMP1 GRAM1 CAP2 CMP2 GRAM2
    python3 -I -B board_oracle_rule.py --selftest

CAPn the capture; CMPn the output of `bash tools/board_compare_exit.sh CAPn ROM ADF` (its last line is `EXIT n`, written by the tool); GRAMn the output of
tests/check_cores_log_grammar.sh on the raw capture. COMMIT is the exporter's id (`refexport_new --version` prints `refexport id=<commit>`), which the banner must carry.

Per boot (role from the banner's disk=: boot 1 Capricorn One, boot 2 Workbench 1.3):
  banner  the image name; ' smp-cores=on'; ' board-hash=on id=<COMMIT>' with no '-dirty'; none of cores-k=on, cores-fw=on, cores-depth=, smp-bar=on, smp-fault-test=on,
          line-profile=on; exactly one banner; the diskette of the boot's place.                                                                      [else DAMAGED: a wrong image]
  stop    at least 3,100 `[BH]` lines or a status line at t >= 205 (the stop rule).                                                               [else DAMAGED: stopped early]
  stop-the-line   a FATAL, a WARNING or a [FAIL] in the capture; an empty capture or one with no [BOOT] 4 line (a hang); the comparison's EXIT 1 (a hash difference) or 2
          (refused).                                                                                                        [STOP: never repeated, a finding]
  damage  the comparison's EXIT 3 (a lost byte).                                                                                   [DAMAGED: the boot is repeated]
  rule    EXIT 0 and `PASS over n fields` with n >= 3,000; `BF: k lines equal, u not compared` with k >= 1 and u <= 2; the grammar output holds no [FAIL] line except the one
          on a cut `[BF]` tail that the comparison's output names ('cut tail (power-off), not compared: ... first characters ...'), set aside (his "R0542 riga tagliata: a.",
          his "D1 a": picocom's own text is not board output).                                                           [else FAIL: not repaired]
Verdict `BOARD ORACLE: PASS | FAIL | DAMAGED | STOP`; exit 0, 1, 3, 4 (STOP outranks FAIL, which outranks DAMAGED; every reason is printed); 2 usage. Fewer than 3,000 fields at
205 s is a FAIL, not repaired. No pair rule (one boot per title). The declared limit: the first minute of each title, "board: first minute", not the heavy phase.
Francesco's firmware statement (V5) is printed when given, never checked. The session never makes the boots: they are his alone.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
SECOND = os.environ.get("R0544_SECOND_BO") or os.path.join(HERE, "board_oracle_rule_2.sh")
MIN_FIELDS = 3000
MIN_BH = 3100
STOP_T = 205
MAX_U = 2
EXIT = {"PASS": 0, "FAIL": 1, "DAMAGED": 3, "STOP": 4}
PLACE = (("Capricorn One", "Capricorn One"), ("Workbench 1.3", "Wb13_1"))
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
RESEARCH = ("cores-k=on", "cores-fw=on", "smp-bar=on", "smp-fault-test=on", "line-profile=on")
RANK = {"PASS": 0, "DAMAGED": 1, "FAIL": 2, "STOP": 3}


def read(path):
    return open(path, "rb").read().decode("utf-8", errors="replace").replace("\r", "").replace("\0", "")


def boot_of(i, cap, cmp_, gram, want_id, image):
    """-> (class PASS|FAIL|DAMAGED|STOP, [reasons], facts)"""
    stop_r, fail_r, dmg_r = [], [], []
    txt = read(cap)
    L = txt.split("\n")
    banners = [m for m in (BANNER.match(l) for l in L) if m]
    f = {"n": None, "k": None, "u": None, "bh": sum(1 for l in L if l.startswith("[BH] ")), "tmax": max([int(m.group(1)) for m in (STATUS.match(l) for l in L) if m], default=0), "disk": None}
    if txt.strip() == "" or not banners:
        stop_r.append("an empty capture or one with no banner (a hang before the first line)")
    else:
        name, cfg = banners[0].group(1), banners[0].group(2)
        md = re.search(r"(?:^| )disk=(.*?)(?= board-hash=| smp-| cores-|$)", cfg)
        f["disk"] = md.group(1) if md else None
        toks = cfg.split()
        if len(banners) != 1:
            stop_r.append("%d banners (a reboot inside the capture)" % len(banners))
        if name != image:
            dmg_r.append("the image name is %r, want %r (a wrong image)" % (name, image))
        if "smp-cores=on" not in toks:
            dmg_r.append("the banner lacks smp-cores=on (a wrong image)")
        mi = re.search(r"(?:^| )board-hash=on id=(\S+)", cfg)
        if not mi:
            dmg_r.append("the banner lacks board-hash=on id=<commit> (a wrong image)")
        elif mi.group(1) != want_id:
            dmg_r.append("the banner's id=%s is not the exporter's %s%s (the build is not the commit the comparison used)" % (mi.group(1), want_id, " (a -dirty build)" if mi.group(1).endswith("-dirty") else ""))
        bad = [t for t in toks if t in RESEARCH or t.startswith("cores-depth=")]
        if bad:
            dmg_r.append("the banner holds %s (a research image, not H)" % bad)
        want_title, want_disk = PLACE[i - 1]
        if f["disk"] is None or want_disk not in f["disk"]:
            dmg_r.append("disk=%r, boot %d is %s (the order is 1 Capricorn One, 2 Workbench 1.3)" % (f["disk"], i, want_title))
        if not any(l.startswith("[BOOT] 4 ") for l in L):
            stop_r.append("no '[BOOT] 4' line: a hang before the machine started")
    bad = [l for l in L if "FATAL" in l or "WARNING" in l or "[FAIL]" in l]
    if bad:
        stop_r.append("a FATAL, WARNING or [FAIL] in the capture: %s" % bad[0][:90])
    if f["bh"] < MIN_BH and f["tmax"] < STOP_T and not stop_r:
        dmg_r.append("the capture stopped early: %d [BH] lines (at least %d) and last status t=%d (stop rule: t >= %d)" % (f["bh"], MIN_BH, f["tmax"], STOP_T))
    out = read(cmp_)
    m = re.search(r"^EXIT ([0-9]+)\s*$", out, re.M)
    ex = int(m.group(1)) if m else None
    m = re.search(r"^PASS over ([0-9]+) fields", out, re.M)
    f["n"] = int(m.group(1)) if m else None
    m = re.search(r"^BF: ([0-9]+) lines equal, ([0-9]+) not compared$", out, re.M)
    if m:
        f["k"], f["u"] = int(m.group(1)), int(m.group(2))
    f["exit"] = ex
    if ex is None:
        fail_r.append("the comparison's output has no EXIT line (the tool writes it; a hand-made line is not read)")
    elif ex == 1:
        stop_r.append("board_compare.sh exit 1: a hash difference or a blocking defect - a STOP with a finding, never repeated (%s)" % next((l for l in out.split("\n") if l.startswith("FAIL")), "FAIL")[:100])
    elif ex == 2:
        stop_r.append("board_compare.sh exit 2: refused (%s)" % next((l for l in out.split("\n") if l.startswith("REFUSED")), "REFUSED")[:100])
    elif ex == 3:
        dmg_r.append("board_compare.sh exit 3: DAMAGED, a lost byte - the boot is repeated (%s)" % next((l for l in out.split("\n") if l.startswith("DAMAGED")), "DAMAGED")[:100])
    elif ex != 0:
        fail_r.append("board_compare.sh exit %d" % ex)
    if ex == 0:
        if f["n"] is None or f["n"] < MIN_FIELDS:
            fail_r.append("PASS over %s fields (at least %d; a time-out below %d fields is a FAIL, not repaired)" % (f["n"], MIN_FIELDS, MIN_FIELDS))
        if f["k"] is None:
            fail_r.append("no 'BF: k lines equal, u not compared' line")
        else:
            if f["k"] < 1:
                fail_r.append("BF: %d lines equal (at least 1)" % f["k"])
            if f["u"] > MAX_U:
                fail_r.append("BF: %d not compared (at most %d)" % (f["u"], MAX_U))
    if ex in (0, None):
        g = read(gram)
        fl = [l for l in g.split("\n") if "[FAIL]" in l]
        note = re.search(r"^cut tail \(power-off\), not compared: [0-9]+ bytes, first characters '(.*)'$", out, re.M)
        if fl:
            qm = re.search(r"a \[BF\] line not in the grammar: '(.*)'$", fl[0]) if len(fl) == 1 else None
            if not (qm and note and note.group(1) and qm.group(1).startswith(note.group(1))):
                fail_r.append("the grammar output holds %d [FAIL] line(s) not set aside by a cut tail named in the comparison's output: %s" % (len(fl), fl[0].strip()[:100]))
    cls = "STOP" if stop_r else "FAIL" if fail_r else "DAMAGED" if dmg_r else "PASS"
    return cls, [("STOP: " + r) for r in stop_r] + [("FAIL: " + r) for r in fail_r] + [("DAMAGED: " + r) for r in dmg_r], f


def evaluate(args, want_id, image="r0544-bench-h", firmware=None, out=print):
    classes, lines = [], []
    out("=== R0544 board Oracle (ADR-0083 D2): two cold boots of %s, id=%s ===" % (image, want_id))
    for i in (1, 2):
        cap, cmp_, gram = args[3 * (i - 1):3 * i]
        cls, why, f = boot_of(i, cap, cmp_, gram, want_id, image)
        classes.append(cls)
        out("boot %d (%s): %s; PASS over %s fields; BF %s; [BH] lines %d; last status t=%d; exit %s" % (
            i, PLACE[i - 1][0], cls, f["n"], ("%d equal, %d not compared" % (f["k"], f["u"])) if f["k"] is not None else "-", f["bh"], f["tmax"], f["exit"]))
        for r in why:
            out("  " + r)
    v = max(classes, key=lambda c: RANK[c])
    out("BOARD ORACLE: %s" % v)
    out("limit (declared, ADR-0083 D2.3): board: first minute - the first minute of each title on H, not the heavy phase; the UART's pace (R-UART-RX-DAMAGE)")
    out("firmware (V5): %s" % (("Francesco's statement: \"%s\" (printed, not checked)" % firmware) if firmware else "NOT STATED (start4.elf and no armstub*.bin: Francesco's statement is missing)"))
    out("[canonical] " + " ".join("%d=%s" % (i, c) for i, c in enumerate(classes, 1)) + " " + v)
    return EXIT[v], classes, v


# ---------------------------------------------------------------------------------------------------------------- the selftest
GOOD_BH = 3120


def synth(d, tag, title, disk, nbh=GOOD_BH, ident="abc1234", name="r0544-bench-h", tail="", extra=(), n=3155, k=3155, u=1, exitc=0, bf=True, gram_fail=None,
          cut_note=True, noexit=False, tmax=60, boot4=True, cmp_extra=(), pass_line=True):
    cfg = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk=%s board-hash=on id=%s" % (disk, ident)
    L = ["=== Aminds IMAGE: %s [%s] ===" % (name, cfg), "[BOOT] 3 tables"] + (["[BOOT] 4 MMU"] if boot4 else [])
    L += ["[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=1/2/3"]
    for j in range(nbh):
        L.append("[BF] %d %016x 312 %016x" % (j, 0x1000 + j, 0x2000 + j))
        L.append("[BH] %d %d 0 312 0 cbf29ce484222325 0 0 %016x %016x" % (j, j, 0xabc0 + j, 0x77 + j))
    for t in range(5, tmax + 1, 5):
        L.append("[R0449 KS] t=%ds frame=%d smp=3/3" % (t, 50 * t))
    L += list(extra)
    cap = os.path.join(d, tag + ".log")
    open(cap, "w").write("\n".join(L) + "\n" + tail)
    c = ["picocom header removed (not board output): 26 lines"]
    if tail and cut_note:
        c.append("cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(tail), tail[:40]))
    c += list(cmp_extra)
    if bf:
        c.append("BF: %d lines equal, %d not compared" % (k, u))
    if exitc == 0 and pass_line:
        c.append("PASS over %d fields (script 0 events, host %d fields)" % (n, n + 2))
    elif exitc == 1:
        c.append("FAIL at field 1204: board c1 host c2")
    elif exitc == 2:
        c.append("REFUSED: build id differs")
    elif exitc == 3:
        c.append("DAMAGED at [BF] 17: its check x - [BF] 0..16 valid")
    if not noexit:
        c.append("EXIT %d" % exitc)
    cmp_ = os.path.join(d, tag + ".cmp")
    open(cmp_, "w").write("\n".join(c) + "\n")
    g = ["=== R0542 check_cores_log_grammar.sh: %s ===" % cap]
    if gram_fail is None and tail.startswith("[BF]"):
        gram_fail = "line 6405: a [BF] line not in the grammar: '%s'" % tail
    if gram_fail:
        g.append("  [FAIL] " + gram_fail)
    g.append("  [NOTE] line 6102: the cores: block of the status line at line 6096 - rejoined")
    gram = os.path.join(d, tag + ".gram")
    open(gram, "w").write("\n".join(g) + "\n")
    return cap, cmp_, gram


def selftest():
    tmp = tempfile.mkdtemp(prefix="r0544_bo.")
    try:
        return _selftest(tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _selftest(tmp):
    fails, n = [], [0]

    def case(name, cond, detail=""):
        n[0] += 1
        print("  [%s] %s%s" % ("PASS" if cond else "FAIL", name, (": " + detail) if (detail and not cond) else ""))
        if not cond:
            fails.append(name)

    def sitting(o1=None, o2=None, swap=False, **kw):
        a = synth(tmp, "b1", "Capricorn One", "Capricorn One (Cydonia).adf", tail="[BF] 3155 dc63845d19ab33a7 312 15125", **(o1 or {}))
        b = synth(tmp, "b2", "Workbench 1.3", "Wb13_1.adf", tail="[BH] 3120 12", **(o2 or {}))
        args = list(b + a) if swap else list(a + b)
        o = []
        rc, cl, v = evaluate(args, kw.get("ident", "abc1234"), out=o.append, firmware=kw.get("firmware"))
        sec = subprocess.run(["bash", SECOND, "--id", kw.get("ident", "abc1234"), "--image-name", "r0544-bench-h"] + args, capture_output=True, text=True).stdout.strip()
        mine = [l for l in o if l.startswith("[canonical] ")][0][len("[canonical] "):]
        return rc, o, v, mine, sec

    def agree(mine, sec):
        return "canonical: " + mine == sec

    rc, o, v, mine, sec = sitting(firmware="start4.elf del 18/06/2026, nessun armstub")
    case("C1 a golden pair (cut [BF] tail on boot 1, cut [BH] tail on boot 2): PASS, exit 0", rc == 0 and v == "PASS", "%s %s" % (rc, [l for l in o if "boot" in l or "  " in l][:4]))
    case("C1 both readers agree", agree(mine, sec), "%r vs %r" % (mine, sec))
    case("C1 'board: first minute' and the firmware statement are printed", any("board: first minute" in l for l in o) and any("start4.elf del 18/06/2026" in l for l in o))
    rc, o, v, mine, sec = sitting(o1={"n": 2999, "k": 2999})
    case("C2 n = 2,999: FAIL, exit 1 (a time-out below 3,000 fields is not repaired)", rc == 1 and v == "FAIL" and any("2999" in l for l in o), "%s %s" % (rc, v))
    case("C2 both readers agree", agree(mine, sec), "%r vs %r" % (mine, sec))
    rc, o, v, mine, sec = sitting(o2={"n": 3000, "k": 3000})
    case("C2 n = 3,000 exactly passes", v == "PASS" and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"bf": False})
    case("C3 a missing 'BF:' line: FAIL, exit 1", rc == 1 and any("no 'BF: k lines equal" in l for l in o), "%s" % rc)
    case("C3 both readers agree", agree(mine, sec))
    rc, o, v, mine, sec = sitting(o2={"u": 3})
    case("C3 u = 3 not compared: FAIL (at most 2); u = 2 passes", rc == 1 and any("not compared (at most 2)" in l for l in o) and sitting(o2={"u": 2})[2] == "PASS", "%s" % rc)
    rc, o, v, mine, sec = sitting(o1={"extra": ["FATAL cores-stall wait=fq awaited=1"]})
    case("C4 a FATAL: STOP, exit 4", rc == 4 and v == "STOP", "%s %s" % (rc, v))
    case("C4 both readers agree", agree(mine, sec))
    rc, o, v, mine, sec = sitting(o2={"extra": ["[R0449 KS] WARNING something"]})
    case("C4 a WARNING: STOP, exit 4", rc == 4 and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"exitc": 1, "pass_line": False})
    case("C5 a [BH] digit that differs (board_compare.sh exit 1): STOP, exit 4, never repeated", rc == 4 and any("never repeated" in l for l in o), "%s" % rc)
    case("C5 both readers agree", agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"exitc": 3, "pass_line": False})
    case("C5 board_compare.sh exit 3 (a lost byte): DAMAGED, exit 3, the boot repeated", rc == 3 and v == "DAMAGED" and agree(mine, sec), "%s" % rc)
    rc, o, v, mine, sec = sitting(swap=True)
    case("C6 the roles swapped (boot 1 Workbench 1.3, boot 2 Capricorn One): DAMAGED, exit 3", rc == 3 and any("the order is 1 Capricorn One" in l for l in o) and agree(mine, sec), "%s" % rc)
    rc, o, v, mine, sec = sitting(o2={"name": "r0544-bench-h"}, o1=None)
    a = synth(tmp, "w1", "Capricorn One", "Wb13_1.adf", tail="[BF] 3155 dc63845d19ab33a7 312 15125")
    b = synth(tmp, "w2", "Workbench 1.3", "Wb13_1.adf", tail="[BH] 3120 12")
    o = []
    rc, cl, v = evaluate(list(a + b), "abc1234", out=o.append)
    sec = subprocess.run(["bash", SECOND, "--id", "abc1234", "--image-name", "r0544-bench-h"] + list(a + b), capture_output=True, text=True).stdout.strip()
    case("C6 the wrong disk on boot 1: DAMAGED, exit 3", rc == 3 and cl == ["DAMAGED", "PASS"] and "canonical: " + " ".join("%d=%s" % (i, c) for i, c in enumerate(cl, 1)) + " " + v == sec, "%s %s %s" % (rc, cl, sec))
    rc, o, v, mine, sec = sitting(o1={"name": "r0543-bench-f"})
    case("C7 the wrong image name: DAMAGED, exit 3", rc == 3 and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"ident": "abc1234-dirty"})
    case("C7 a -dirty build id: DAMAGED, exit 3", rc == 3 and any("-dirty" in l for l in o) and agree(mine, sec))
    rc, o, v, mine, sec = sitting(ident="deadbee")
    case("C7 an id other than the exporter's: DAMAGED (both boots), exit 3", rc == 3 and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o2={"nbh": 3000, "tmax": 60})
    case("C8 the stop rule: 3,000 [BH] lines and last status t=60 (neither 3,100 lines nor t >= 205): DAMAGED, exit 3", rc == 3 and any("stopped early" in l for l in o) and agree(mine, sec), "%s" % rc)
    rc, o, v, mine, sec = sitting(o2={"nbh": 3000, "tmax": 205})
    case("C8 ... the same with a status line at t=205 (the 205 s stop): not early; PASS", v == "PASS" and agree(mine, sec), "%s" % v)
    rc, o, v, mine, sec = sitting(o1={"noexit": True})
    case("C9 a comparison output with no EXIT line: FAIL, exit 1 (a hand-made line is not read)", rc == 1 and any("no EXIT line" in l for l in o) and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"gram_fail": "line 77: a status line not in the grammar: 'x'"})
    case("C9 a grammar [FAIL] that is not the cut tail: FAIL, exit 1", rc == 1 and any("not set aside" in l for l in o) and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"cut_note": False})
    case("C9 the cut-tail [FAIL] without the comparison's 'cut tail' note: FAIL, exit 1", rc == 1 and agree(mine, sec))
    rc, o, v, mine, sec = sitting(o1={"boot4": False})
    case("C10 no '[BOOT] 4' line (a hang): STOP, exit 4", rc == 4 and agree(mine, sec))
    open(os.path.join(tmp, "empty.log"), "w").write("")
    a = (os.path.join(tmp, "empty.log"), os.path.join(tmp, "empty.log"), os.path.join(tmp, "empty.log"))
    b = synth(tmp, "e2", "Workbench 1.3", "Wb13_1.adf", tail="[BH] 3120 12")
    o = []
    rc, cl, v = evaluate(list(a + b), "abc1234", out=o.append)
    sec = subprocess.run(["bash", SECOND, "--id", "abc1234", "--image-name", "r0544-bench-h"] + list(a + b), capture_output=True, text=True).stdout.strip()
    case("C10 an empty capture: STOP, exit 4, both readers agree", rc == 4 and cl[0] == "STOP" and sec == "canonical: 1=STOP 2=PASS STOP", "%s %s" % (cl, sec))
    rc, o, v, mine, sec = sitting(o1={"exitc": 1, "pass_line": False}, o2={"n": 2999})
    case("C11 STOP outranks FAIL, FAIL outranks DAMAGED (boot 1 STOP, boot 2 FAIL: STOP)", v == "STOP" and rc == 4 and agree(mine, sec))
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), "--id", "x", "a", "b"], capture_output=True, text=True)
    case("usage: too few files is exit 2", r.returncode == 2, "rc %d" % r.returncode)
    print("%d case(s), %d failed" % (n[0], len(fails)))
    return 1 if fails else 0


def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    want_id, image, fw, files, i = None, "r0544-bench-h", None, [], 0
    while i < len(argv):
        a = argv[i]
        if a in ("--id", "--image-name", "--firmware-note") and i + 1 < len(argv):
            if a == "--id":
                want_id = argv[i + 1]
            elif a == "--image-name":
                image = argv[i + 1]
            else:
                fw = argv[i + 1]
            i += 2
        else:
            files.append(a)
            i += 1
    if want_id is None or len(files) != 6 or not all(os.path.isfile(p) for p in files):
        print(__doc__.split("Per boot")[0].strip())
        print("usage: board_oracle_rule.py --id COMMIT [--image-name NAME] [--firmware-note TEXT] CAP1 CMP1 GRAM1 CAP2 CMP2 GRAM2 | --selftest")
        return 2
    rc, _, _ = evaluate(files, want_id, image, fw)
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
