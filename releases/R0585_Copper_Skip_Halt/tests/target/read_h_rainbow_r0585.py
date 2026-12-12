#!/usr/bin/env python3
"""
read_h_rainbow_r0585.py - R0585's reader of the sitting's second row: the board Oracle on Rainbow Islands with ONE left click (docs/gate0/sitting_plan.txt item 6;
docs/gate3/run_sheet_it.txt). It reads the H capture (r0585_h_rainbow.log) and the comparison output (r0585_h_rainbow.cmp.out, produced by tools/board_compare_exit.sh, with its
EXIT line) and says PASS, FAIL or INVALID. It judges ONLY what the plan says this row is for: the board does what the PC does at the point where the new rule fires.

  python3 -I -B read_h_rainbow_r0585.py <capture.log> <cmp.out>
  python3 -I -B read_h_rainbow_r0585.py --selftest <a committed H capture, e.g. releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/r0558_h_wb13.log>

THE RULES (each its own name; the first that applies wins, in this order):
  INVALID REFUSED       the comparison output says REFUSED (the build id, the ROM or the diskette is not the capture's: board_compare.sh's own checks);
  INVALID NOT-ADMISSIBLE the PASS line carries "NOT ADMISSIBLE (dirty build)";
  INVALID DAMAGED       the comparison says DAMAGED (a transport event, never a divergence): the row is repeated once;
  FAIL ORACLE-FAIL      the comparison says "FAIL at field k" (EXIT 1): the first field where the board and the host differ is k (a k near the first field of the click's
                        span + about 15 is the new rule's: the compiler error the plan foresaw);
  INVALID NO-EXIT       the comparison output has no EXIT line (a hand-made file is never trusted);
  INVALID NO-CLICK      the capture holds no [BI] "mouse btn N" with N != 0 (the cracktro waits for the click; without it the rule does not fire and a PASS shows nothing);
  INVALID CLICK-EARLY   the first click's span is before field 750 (15 s): the plan asks for a click after 15 s;
  INVALID SHORT         the comparison passed over n fields with n < click field + 600 (the plan: 600 fields, 12 s, after the click; see FIRST_DIFF_AFTER_CLICK);
  PASS                  EXIT 0, "PASS over n fields", a click at field c >= 750, n >= c + 600.
c, the click field, is the index of the first [BH] line after the first non-zero "mouse btn" [BI] line (the field in whose span the record was made).
Exit: 0 PASS, 1 FAIL, 3 INVALID, 2 unreadable, 4 usage.
"""
import re, sys

CLICK_MIN_FIELD = 750      # 15 s at 50 fields per second
AFTER_CLICK = 600          # 12 s
# WHY 600 AFTER THE CLICK (measured on the PC, docs/gate3/evidence/click_first_difference.txt): with ONE left click and no other input, the machine WITHOUT the rule differs from the corrected
# machine in what tools/board_compare.sh step 5 compares per field (frame, serial, barriers, fold) first at FIRST_DIFF_AFTER_CLICK = 14 fields after the click, for a click at 10, 15, 20 and 30 s alike.
# The reader's minimum must be at least that plus 50 % (21): 600 is 42 times it. (The Oracle's frames verdict, the picture, differs only 1642 fields after the click; the board row does NOT rely on it.)
FIRST_DIFF_AFTER_CLICK = 14
MARGIN = 1.5


def read_capture(path):
    L = open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    click = None
    n_bh = 0
    pending = None
    for ln in L:
        if ln.startswith("[BI] "):
            m = re.search(r"mouse btn (\d+)", ln)
            if m and int(m.group(1)) != 0 and pending is None and click is None:
                pending = ln
        elif ln.startswith("[BH] "):
            n_bh += 1
            f = ln.split()
            if pending is not None and click is None:
                click = int(f[1])
    return click, n_bh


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


def judge(click, cmp):
    if cmp["refused"]:
        return 3, "INVALID REFUSED", cmp["refused"].group(0)[:160]
    if cmp["dirty"]:
        return 3, "INVALID NOT-ADMISSIBLE", "the comparison ran on a dirty build"
    if cmp["damaged"]:
        return 3, "INVALID DAMAGED", cmp["damaged"].group(0)[:160]
    if cmp["fail"]:
        return 1, "FAIL ORACLE-FAIL", "the board and the host first differ at field %s (the click's span is field %s)" % (cmp["fail"].group(1), click)
    if cmp["exit"] is None:
        return 3, "INVALID NO-EXIT", "the comparison output has no EXIT line"
    if cmp["exit"] != 0 or cmp["pass_n"] is None:
        return 3, "INVALID EXIT-%s" % cmp["exit"], "EXIT %s without 'PASS over n fields'" % cmp["exit"]
    if click is None:
        return 3, "INVALID NO-CLICK", "PASS over %d fields, but the capture holds no non-zero 'mouse btn' record: the rule did not fire" % cmp["pass_n"]
    if click < CLICK_MIN_FIELD:
        return 3, "INVALID CLICK-EARLY", "the click's span is field %d, before %d (15 s)" % (click, CLICK_MIN_FIELD)
    if cmp["pass_n"] < click + AFTER_CLICK:
        return 3, "INVALID SHORT", "PASS over %d fields, click at field %d: %d after it, %d required" % (cmp["pass_n"], click, cmp["pass_n"] - click, AFTER_CLICK)
    return 0, "PASS", "PASS over %d fields, click at field %d, %d fields after it (>= %d)" % (cmp["pass_n"], click, cmp["pass_n"] - click, AFTER_CLICK)


def selftest(real):
    ok = True
    def check(name, got, want):
        nonlocal ok
        good = got == want
        ok &= good
        print("  [%s] %s: %s" % ("PASS" if good else "FAIL", name, got))
    c = lambda **k: dict({"text": "", "exit": 0, "pass_n": 2000, "refused": None, "damaged": None, "fail": None, "dirty": False}, **k)
    check("good: click 1000, PASS over 2000", judge(1000, c())[1], "PASS")
    check("boundary: click 750, PASS over 1350", judge(750, c(pass_n=1350))[1], "PASS")
    check("click 749 -> CLICK-EARLY", judge(749, c())[1], "INVALID CLICK-EARLY")
    check("PASS over 1349 with click 750 -> SHORT", judge(750, c(pass_n=1349))[1], "INVALID SHORT")
    check("the minimum after the click covers the measured first difference with the 50 percent margin", AFTER_CLICK >= FIRST_DIFF_AFTER_CLICK * MARGIN, True)
    check("no click -> NO-CLICK", judge(None, c())[1], "INVALID NO-CLICK")
    check("no EXIT line -> NO-EXIT", judge(1000, c(exit=None))[1], "INVALID NO-EXIT")
    check("FAIL at field 1785 -> ORACLE-FAIL", judge(1000, c(exit=1, fail=re.search(r"FAIL at field (\d+)", "FAIL at field 1785")))[1], "FAIL ORACLE-FAIL")
    check("REFUSED -> INVALID REFUSED", judge(1000, c(exit=2, refused=re.search(r"REFUSED.*", "REFUSED: build id")))[1], "INVALID REFUSED")
    check("DAMAGED -> INVALID DAMAGED", judge(1000, c(exit=3, damaged=re.search(r"DAMAGED.*", "DAMAGED at field 5: x")))[1], "INVALID DAMAGED")
    check("dirty build -> NOT-ADMISSIBLE", judge(1000, c(dirty=True))[1], "INVALID NOT-ADMISSIBLE")
    if real:
        click, n_bh = read_capture(real)
        check("the committed capture %s (no click, %d [BH] lines): click None" % (real.rsplit("/", 1)[-1], n_bh), click, None)
    print("read_h_rainbow_r0585 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(a):
    if a[:1] == ["--selftest"]:
        return selftest(a[1] if len(a) > 1 else None)
    if len(a) != 2:
        print(__doc__); return 4
    try:
        click, n_bh = read_capture(a[0]); cmp = read_cmp(a[1])
    except OSError as e:
        print("unreadable: %s" % e); return 2
    code, name, why = judge(click, cmp)
    print("capture %s: %d [BH] lines, click field %s; comparison EXIT %s" % (a[0].rsplit("/", 1)[-1], n_bh, click, cmp["exit"]))
    print("%s: %s" % (name, why))
    return code


sys.exit(main(sys.argv[1:]))
