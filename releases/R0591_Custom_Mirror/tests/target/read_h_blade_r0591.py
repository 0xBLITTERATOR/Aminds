#!/usr/bin/env python3
"""
read_h_blade_r0591.py - R0591's reader of the sitting's second row: the board Oracle on Blade Warrior (Blade Warrior (1989)(ImageWorks)[cr FLT][t Goonies].adf) with ONE joystick
direction pressed on player 1's joystick after at least 110 s, then about 600 frames (ADR-0016 A3, CC-52; his Gate 1 Q4 "a"; docs/gate2/review.txt C7;
docs/gate3/run_sheet_it.txt). R0586's read_h_kq1_r0586.py, read, not edited: the same rule names, an input rule that admits the game's two key presses, and the PRESS-FELT rule.
It reads the H capture (r0591_h_blade.log), the comparison output (r0591_h_blade.cmp.out, tools/board_compare_exit.sh, with its EXIT line) and the felt output
(r0591_h_blade.felt.out, felt_blade_r0591.sh) and says PASS, FAIL or INVALID. It judges ONLY what the row is for: the board does what the PC does where the custom-register
mirror changes the machine, which is only where the game READS its joystick through the mirror (the write half is not exercised, his Q4).

  python3 -I -B read_h_blade_r0591.py <capture.log> <cmp.out> <felt.out>
  python3 -I -B read_h_blade_r0591.py --selftest [<a committed H capture>]

WHY THE GAME'S TWO KEYS ARE ADMITTED (measured on the PC, Gate 3, docs/gate3_record.txt): Blade Warrior does not read the joystick from the first screen. With no key a direction
press at field 5500, 8000 or 12000 changes NO F line between the machine without the rule and the machine with it. The cracktro waits for SPACE ($40) and the menu
"F1 New game / F2 Load game" for F1 ($50, not before field ~4400; F1 at 3000 or 4000 is ignored); then the silhouette scene reads JOY1DAT every field from field ~4973. A
press felt: SPACE@2250, F1@4750, joy sw 0x08@5500 changes the F line at field 5503 and 697 lines in 6200 fields. So the input of this row is SPACE, F1, then ONE direction: the
Gate 2 text "no input other than that one press" is read as "no input but what the game needs to reach the scene where that press can be felt".

THE RULES (each its own name; the first that applies wins, in this order):
  INVALID REFUSED        the comparison output says REFUSED (the build id, the ROM or the diskette is not the capture's);
  INVALID NOT-ADMISSIBLE the PASS line carries "NOT ADMISSIBLE (dirty build)";
  INVALID DAMAGED        the comparison says DAMAGED (a transport event, never a divergence): the row is repeated once;
  FAIL ORACLE-FAIL       the comparison says "FAIL at field k" (EXIT 1);
  INVALID NO-EXIT        the comparison output has no EXIT line (a hand-made file is never trusted);
  INVALID INPUT          before the capture's last [BH] line, an input record other than: a device status ("pad status N", "key status N"), an idle mouse button ("mouse btn 0"),
                         an idle switch ("joy sw 0"), a key make or break of SPACE (40) or F1 (50) BEFORE the press, or the press itself: the first non-zero "joy sw", exactly ONE
                         single direction on player 1 (0x01 up, 0x02 down, 0x04 left, 0x08 right; no fire 0x10, no second button 0x20, no player 2 0x40, no diagonal), and its
                         release "joy sw 0". A mouse move or click, any other key, a key after the press, a second direction or a second press, any [BK] line: INVALID INPUT;
  INVALID NO-PRESS       no joystick direction in the compared span;
  INVALID PRESS-EARLY    the press is at a field before MIN_PRESS_FIELD (5,500 = 110 s at 50 Hz: the row's own bound, his Q4);
  INVALID SHORT          the comparison passed over n fields with n - press < MIN_AFTER (600: "then about 600 frames");
  INVALID NO-FELT        the felt output is missing, unreadable or has no "FELT" line (a hand-made file is never trusted);
  INVALID NOT-FELT       the press was NOT felt: the machine without the rule and the machine with it, both replaying THIS capture's input to the compared span, show no
                         different F line in [press, press + FELT_WINDOW], or the first differing F line is before the press (then something else differs, the row proves nothing
                         about the press), or fewer than MIN_DIFFERING F lines differ after it: the row is refused and repeated (his Q4: "a row without a felt press is refused");
  PASS                   EXIT 0, "PASS over n fields", the input as above, the press at or after MIN_PRESS_FIELD, n - press >= MIN_AFTER, the press felt.
Exit: 0 PASS, 1 FAIL, 3 INVALID, 2 unreadable, 4 usage.
"""
import re, sys

MIN_PRESS_FIELD = 5500     # 110 s at 50 Hz, his Gate 1 Q4
MIN_AFTER = 600            # "then about 600 frames"
FELT_WINDOW = 10           # measured: the first F difference is 3 fields after the press (SPACE@2250 F1@4750 joy@5500 -> 5503); 10 is the margin
MIN_DIFFERING = 100        # measured: 697 of the 697 fields after the first difference differ in the 6200-field run; 100 is far below it and far above a one-field accident
DIRS = (0x01, 0x02, 0x04, 0x08)
KEYS = ("40", "50")        # SPACE, F1 (Amiga raw key codes; [BI] writes them in hex without a prefix)
REC = re.compile(r"^(\d+):(\d+) (.*)$")
DEVSTATUS = re.compile(r"^(pad status \d+|key status \d+|mouse btn 0)\s*$")
KEYREC = re.compile(r"^key (make|break) ([0-9A-Fa-f]+)\s*$")
JOYREC = re.compile(r"^joy sw (0[xX][0-9A-Fa-f]+|\d+)\s*$")


def read_capture(path):
    return read_capture_text(open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"))


def read_capture_text(L):
    """Returns (problems, press_field, n_bh): problems are strings (the first is quoted), press_field the field of the first non-zero joy sw (or None)."""
    n_bh = 0
    probs = []
    press = None; released = False
    last_bh = max([i for i, ln in enumerate(L) if ln.startswith("[BH] ")] or [-1])
    for ln in L[:last_bh + 1]:
        if ln.startswith("[BH] "):
            n_bh += 1
        elif ln.startswith("[BK]"):
            probs.append(ln.strip())
        elif ln.startswith("[BI] "):
            m = REC.match(ln[5:].strip())
            if not m:
                probs.append(ln.strip()); continue
            field, body = int(m.group(1)), m.group(3)
            if DEVSTATUS.match(body):
                continue
            j = JOYREC.match(body)
            if j:
                v = int(j.group(1), 0)
                if v == 0:
                    if press is not None:
                        released = True
                    continue
                if press is None:
                    if v not in DIRS:
                        probs.append(ln.strip())   # fire, second button, player 2, a diagonal
                    press = field
                else:
                    probs.append(ln.strip())       # a second value or a second press (also after the release)
                continue
            k = KEYREC.match(body)
            if k and k.group(2).upper() in KEYS and press is None:
                continue
            probs.append(ln.strip())
    return probs, press, n_bh


def read_cmp(path):
    t = open(path, "r", errors="replace").read()
    exit_ = None
    m = re.findall(r"^EXIT (\d+)\s*$", t, re.M)
    if m:
        exit_ = int(m[-1])
    n = None
    mp = re.search(r"PASS over (\d+) fields", t)
    if mp:
        n = int(mp.group(1))
    return {"text": t, "exit": exit_, "pass_n": n,
            "refused": re.search(r"^REFUSED[^\n]*", t, re.M), "damaged": re.search(r"DAMAGED at[^\n]*", t),
            "fail": re.search(r"FAIL at (?:field|\[BF\]) (\d+)[^\n]*", t), "dirty": "NOT ADMISSIBLE (dirty build)" in t}


def read_felt(path):
    """The felt output: 'FELT first=K differing=D n=N' (K '-' when no F line differs). Returns (first or None, differing, n) or None when unreadable."""
    try:
        t = open(path, "r", errors="replace").read()
    except OSError:
        return None
    m = re.findall(r"^FELT first=(\d+|-) differing=(\d+) n=(\d+)\s*$", t, re.M)
    if not m:
        return None
    f, d, n = m[-1]
    return (None if f == "-" else int(f)), int(d), int(n)


def judge(probs, press, cmp, felt, min_press=MIN_PRESS_FIELD, min_after=MIN_AFTER):
    if cmp["refused"]:
        return 3, "INVALID REFUSED", cmp["refused"].group(0)[:160]
    if cmp["dirty"]:
        return 3, "INVALID NOT-ADMISSIBLE", "the comparison ran on a dirty build"
    if cmp["damaged"]:
        return 3, "INVALID DAMAGED", cmp["damaged"].group(0)[:160]
    if cmp["fail"]:
        return 1, "FAIL ORACLE-FAIL", "the board and the host first differ at field %s" % cmp["fail"].group(1)
    if cmp["exit"] is None:
        return 3, "INVALID NO-EXIT", "the comparison output has no EXIT line"
    if cmp["exit"] != 0 or cmp["pass_n"] is None:
        return 3, "INVALID EXIT-%s" % cmp["exit"], "EXIT %s without 'PASS over n fields'" % cmp["exit"]
    if probs:
        return 3, "INVALID INPUT", "%d input record(s) the row does not admit, the first: %s" % (len(probs), probs[0][:100])
    if press is None:
        return 3, "INVALID NO-PRESS", "no joystick direction in the compared span"
    if press < min_press:
        return 3, "INVALID PRESS-EARLY", "the press is at field %d, the row needs field %d or later (110 s)" % (press, min_press)
    if cmp["pass_n"] - press < min_after:
        return 3, "INVALID SHORT", "PASS over %d fields, press at %d: %d after it, %d required" % (cmp["pass_n"], press, cmp["pass_n"] - press, min_after)
    if felt is None:
        return 3, "INVALID NO-FELT", "the felt output is missing or has no FELT line"
    first, differing, nf = felt
    if first is None:
        return 3, "INVALID NOT-FELT", "the press at field %d was NOT felt: no F line differs between the machine without the rule and the machine with it over %d fields" % (press, nf)
    if first < press:
        return 3, "INVALID NOT-FELT", "the first differing F line is field %d, BEFORE the press at %d: something other than the press differs" % (first, press)
    if first > press + FELT_WINDOW:
        return 3, "INVALID NOT-FELT", "the first differing F line is field %d, %d after the press at %d (more than %d): not the press's effect" % (first, first - press, press, FELT_WINDOW)
    if differing < MIN_DIFFERING:
        return 3, "INVALID NOT-FELT", "only %d F line(s) differ (%d required): the response is not visible" % (differing, MIN_DIFFERING)
    return 0, "PASS", "PASS over %d fields; press at %d, %d fields after it; felt: first differing F line %d (%d after the press), %d F lines differ" % (
        cmp["pass_n"], press, cmp["pass_n"] - press, first, first - press, differing)


def selftest(real):
    ok = True
    def check(name, got, want):
        nonlocal ok
        good = got == want
        ok &= good
        print("  [%s] %s: %s" % ("PASS" if good else "FAIL", name, got))
    c = lambda **k: dict({"text": "", "exit": 0, "pass_n": 6700, "refused": None, "damaged": None, "fail": None, "dirty": False}, **k)
    felt_ok = (5603, 690, 6700)
    P = 5600
    check("good: press 5600, n 6700, felt at +3", judge([], P, c(), felt_ok)[1], "PASS")
    check("boundary: press exactly 5500", judge([], 5500, c(), (5503, 690, 6700))[1], "PASS")
    check("press 5499 -> PRESS-EARLY", judge([], 5499, c(), felt_ok)[1], "INVALID PRESS-EARLY")
    check("boundary: exactly 600 fields after the press", judge([], 5600, c(pass_n=6200), (5603, 590, 6200))[1], "PASS")
    check("599 fields after the press -> SHORT", judge([], 5600, c(pass_n=6199), (5603, 590, 6199))[1], "INVALID SHORT")
    check("no direction -> NO-PRESS", judge([], None, c(), felt_ok)[1], "INVALID NO-PRESS")
    check("felt boundary: first = press + 10", judge([], P, c(), (P + 10, 500, 6700))[1], "PASS")
    check("first = press + 11 -> NOT-FELT", judge([], P, c(), (P + 11, 500, 6700))[1], "INVALID NOT-FELT")
    check("first before the press -> NOT-FELT", judge([], P, c(), (P - 1, 500, 6700))[1], "INVALID NOT-FELT")
    check("no differing F line -> NOT-FELT", judge([], P, c(), (None, 0, 6700))[1], "INVALID NOT-FELT")
    check("differing 99 -> NOT-FELT, 100 -> PASS", (judge([], P, c(), (P + 3, 99, 6700))[1], judge([], P, c(), (P + 3, 100, 6700))[1]), ("INVALID NOT-FELT", "PASS"))
    check("no felt output -> NO-FELT", judge([], P, c(), None)[1], "INVALID NO-FELT")
    check("an input problem -> INPUT", judge(["[BI] 3:1 mouse btn 1"], P, c(), felt_ok)[1], "INVALID INPUT")
    check("no EXIT line -> NO-EXIT", judge([], P, c(exit=None), felt_ok)[1], "INVALID NO-EXIT")
    check("FAIL at field k -> ORACLE-FAIL", judge([], P, c(exit=1, fail=re.search(r"FAIL at field (\d+)", "FAIL at field 6001")), felt_ok)[1], "FAIL ORACLE-FAIL")
    check("REFUSED -> INVALID REFUSED", judge([], P, c(exit=2, refused=re.search(r"REFUSED.*", "REFUSED: build id")), felt_ok)[1], "INVALID REFUSED")
    check("DAMAGED -> INVALID DAMAGED", judge([], P, c(exit=3, damaged=re.search(r"DAMAGED.*", "DAMAGED at field 5: x")), felt_ok)[1], "INVALID DAMAGED")
    check("dirty build -> NOT-ADMISSIBLE", judge([], P, c(dirty=True), felt_ok)[1], "INVALID NOT-ADMISSIBLE")
    H = ["[BH] 0 x"]
    def rd(*recs, tail=("[BH] 9000 y",)):
        return read_capture_text(H + list(recs) + list(tail))[:2]
    good = ["[BI] 0:14 key status 1", "[BI] 2250:3 key make 40", "[BI] 2260:3 key break 40", "[BI] 4750:3 key make 50", "[BI] 4760:3 key break 50", "[BI] 5600:5 joy sw 0x08", "[BI] 5700:5 joy sw 0"]
    check("good input: status, SPACE, F1, one direction, its release", rd(*good), ([], 5600))
    check("pad status and idle records are not input", rd("[BI] 1:1 pad status 1", "[BI] 2:1 mouse btn 0", "[BI] 3:1 joy sw 0", "[BI] 4:1 pad status 0"), ([], None))
    check("the direction held to the end of the span (no release) is admitted", rd("[BI] 5600:5 joy sw 0x04"), ([], 5600))
    for nm, rec in (("a mouse click", "[BI] 3:1 mouse btn 1"), ("a mouse move", "[BI] 3:1 mouse dx 3"), ("another key (A, 20)", "[BI] 3:1 key make 20"), ("the break of another key", "[BI] 3:1 key break 21"),
                    ("fire alone", "[BI] 5600:1 joy sw 0x10"), ("a direction with fire", "[BI] 5600:1 joy sw 0x18"), ("a diagonal", "[BI] 5600:1 joy sw 0x09"),
                    ("the second button", "[BI] 5600:1 joy sw 0x20"), ("player 2", "[BI] 5600:1 joy sw 0x48")):
        check("%s -> a problem" % nm, len(rd(rec)[0]) >= 1, True)
    check("a key AFTER the press -> a problem", len(rd("[BI] 5600:5 joy sw 0x08", "[BI] 5800:3 key make 40")[0]), 1)
    check("a second direction while held -> a problem", len(rd("[BI] 5600:5 joy sw 0x08", "[BI] 5700:3 joy sw 0x04")[0]), 1)
    check("a second press after the release -> a problem", len(rd("[BI] 5600:5 joy sw 0x08", "[BI] 5700:3 joy sw 0", "[BI] 5800:3 joy sw 0x08")[0]), 1)
    check("a [BK] line -> a problem", len(rd("[BK] 5 rewind")[0]), 1)
    check("an unparsable [BI] line -> a problem", len(rd("[BI] garbage")[0]), 1)
    check("a record after the last [BH] (a truncated tail) is outside the compared span", read_capture_text(["[BH] 0 x", "[BI] 5:1 mouse btn 0", "[BH] 1 x", "[BI] 6:5 mouse btn 1", "[BI] 7:5 mou"])[:2], ([], None))
    if real:
        probs, press, n_bh = read_capture(real)
        check("the committed capture %s (%d [BH] lines): no input beyond statuses" % (real.rsplit("/", 1)[-1], n_bh), (probs, press), ([], None))
    print("read_h_blade_r0591 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(a):
    if a[:1] == ["--selftest"]:
        return selftest(a[1] if len(a) > 1 else None)
    if len(a) != 3:
        print(__doc__); return 4
    try:
        probs, press, n_bh = read_capture(a[0]); cmp = read_cmp(a[1])
    except OSError as e:
        print("unreadable: %s" % e); return 2
    felt = read_felt(a[2])
    code, name, why = judge(probs, press, cmp, felt)
    print("capture %s: %d [BH] lines, %d input record(s) not admitted, press at %s; comparison EXIT %s" % (a[0].rsplit("/", 1)[-1], n_bh, len(probs), press, cmp["exit"]))
    print("%s: %s" % (name, why))
    return code


sys.exit(main(sys.argv[1:]))
