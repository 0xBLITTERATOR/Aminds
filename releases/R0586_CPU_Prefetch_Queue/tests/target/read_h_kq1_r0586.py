#!/usr/bin/env python3
"""
read_h_kq1_r0586.py - R0586's reader of the sitting's second row: the board Oracle on King's Quest I (Kq.adf) with NO input (spec section 9; his Gate 0
"a: Spooky + King's Quest I (Recommended)"; docs/gate3/run_sheet_it.txt). R0585's read_h_rainbow_r0585.py, read, not edited: the same rules without the click.
It reads the H capture (r0586_h_kq1.log) and the comparison output (r0586_h_kq1.cmp.out, produced by tools/board_compare_exit.sh, with its EXIT line) and says
PASS, FAIL or INVALID. It judges ONLY what the row is for: the board does what the PC does where the new rule changes the machine (King's Quest I's decryptor
executes a held word in its boot, with no input).

  python3 -I -B read_h_kq1_r0586.py <capture.log> <cmp.out>
  python3 -I -B read_h_kq1_r0586.py --selftest [<a committed H capture>]

THE RULES (each its own name; the first that applies wins, in this order):
  INVALID REFUSED        the comparison output says REFUSED (the build id, the ROM or the diskette is not the capture's: board_compare.sh's own checks);
  INVALID NOT-ADMISSIBLE the PASS line carries "NOT ADMISSIBLE (dirty build)";
  INVALID DAMAGED        the comparison says DAMAGED (a transport event, never a divergence): the row is repeated once;
  FAIL ORACLE-FAIL       the comparison says "FAIL at field k" (EXIT 1): the first field where the board and the host differ is k (a k at or near FIRST_DIFF_FIELD
                         is the new rule's: the failure the plan foresaw);
  INVALID NO-EXIT        the comparison output has no EXIT line (a hand-made file is never trusted);
  INVALID INPUT          before the capture's last [BH] line (the span board_compare.sh compares), an input record other than an idle mouse button
                         ("mouse btn 0"), an idle switch ("joy sw 0") or a device status ("pad status N": attached/detached, pointing/switch, ADR-0069 D9;
                         a USB mouse or pad left plugged in posts it, with no user action), or any [BK] line: the row is defined with NO input (a key, a click,
                         a mouse move or a pad direction changes what King's Quest I does). [Gate 3, 2026-12-12: the first text admitted only "pad status 0"
                         and read the whole file; the selftest on R0558's committed H capture (periodic "pad status 1", a truncated record after the last
                         [BH]) failed - a test-authoring bug, recorded (docs/gate3_record.txt section 23). With those records as the replay's script the
                         rule-absent machine still first differs at field 869 (evidence/kq1_first_difference.txt).] [2026-12-13, after the sitting: the
                         keyboard attach/detach status ("key status N", AM_KBD_EV_STATUS) is a device status too and is admitted; the sat capture posts it
                         at field 0 line 14 (docs/gate4/reading.txt); a key make or break is still INPUT.]
  INVALID SHORT          the comparison passed over n fields with n < MIN_FIELDS (see FIRST_DIFF_FIELD);
  PASS                   EXIT 0, "PASS over n fields", no input, n >= MIN_FIELDS.
Exit: 0 PASS, 1 FAIL, 3 INVALID, 2 unreadable, 4 usage.
"""
import math, re, sys

# WHY MIN_FIELDS (measured on the PC, docs/gate3/evidence/kq1_first_difference.txt): with NO input, THIS release with the rule disabled (filled, never consumed:
# patch_count_r0586.py absent) differs from the corrected machine in what tools/board_compare.sh step 5 compares per field (frame, serial, barriers, fold) first at
# field FIRST_DIFF_FIELD. The minimum is that plus at least 50 %, rounded up; the injection run shows the rule-absent machine's capture FAILs at exactly MIN_FIELDS.
FIRST_DIFF_FIELD = 869     # measured 2026-12-12 (Gate 3): the fold's first differing field, rule-absent build vs the corrected build, Kq.adf, no input, 2000 fields
MARGIN = 1.5
MIN_FIELDS = 1304          # math.ceil(869 * 1.5) = ceil(1303.5)

# [2026-12-13, Gate 4 -> Gate 3: "key status N" added - the keyboard attach/detach status (AM_KBD_EV_STATUS), a device status like "pad status N";
#  the sitting's capture posts "[BI] 0:14 key status 1" at boot and the first text called it input (docs/gate4/reading.txt). Was without it.]
IDLE = re.compile(r"^\S+ (mouse btn 0|joy sw (0|0x0+)|pad status \d+|key status \d+)\s*$")


def read_capture(path):
    return read_capture_text(open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"))


def read_capture_text(L):
    n_bh = 0
    inputs = []
    last_bh = max([i for i, ln in enumerate(L) if ln.startswith("[BH] ")] or [-1])
    for ln in L[:last_bh + 1]:
        if ln.startswith("[BH] "):
            n_bh += 1
        elif ln.startswith("[BK]"):
            inputs.append(ln.strip())
        elif ln.startswith("[BI] "):
            body = ln[5:].strip()
            if not IDLE.match(body):
                inputs.append(ln.strip())
    return inputs, n_bh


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


def judge(inputs, cmp, min_fields):
    if cmp["refused"]:
        return 3, "INVALID REFUSED", cmp["refused"].group(0)[:160]
    if cmp["dirty"]:
        return 3, "INVALID NOT-ADMISSIBLE", "the comparison ran on a dirty build"
    if cmp["damaged"]:
        return 3, "INVALID DAMAGED", cmp["damaged"].group(0)[:160]
    if cmp["fail"]:
        return 1, "FAIL ORACLE-FAIL", "the board and the host first differ at field %s (the rule-absent machine first differs at field %s)" % (cmp["fail"].group(1), FIRST_DIFF_FIELD)
    if cmp["exit"] is None:
        return 3, "INVALID NO-EXIT", "the comparison output has no EXIT line"
    if cmp["exit"] != 0 or cmp["pass_n"] is None:
        return 3, "INVALID EXIT-%s" % cmp["exit"], "EXIT %s without 'PASS over n fields'" % cmp["exit"]
    if inputs:
        return 3, "INVALID INPUT", "%d input record(s), the first: %s" % (len(inputs), inputs[0][:100])
    if cmp["pass_n"] < min_fields:
        return 3, "INVALID SHORT", "PASS over %d fields, %d required" % (cmp["pass_n"], min_fields)
    return 0, "PASS", "PASS over %d fields (>= %d), no input" % (cmp["pass_n"], min_fields)


def selftest(real):
    ok = True
    def check(name, got, want):
        nonlocal ok
        good = got == want
        ok &= good
        print("  [%s] %s: %s" % ("PASS" if good else "FAIL", name, got))
    m = MIN_FIELDS
    c = lambda **k: dict({"text": "", "exit": 0, "pass_n": m + 100, "refused": None, "damaged": None, "fail": None, "dirty": False}, **k)
    check("the constants are set and the minimum covers the measured first difference with the 50 percent margin",
          FIRST_DIFF_FIELD is not None and m is not None and m >= FIRST_DIFF_FIELD * MARGIN and m == math.ceil(FIRST_DIFF_FIELD * MARGIN), True)
    check("good: PASS over MIN + 100, no input", judge([], c(), m)[1], "PASS")
    check("boundary: PASS over exactly MIN", judge([], c(pass_n=m), m)[1], "PASS")
    check("PASS over MIN - 1 -> SHORT", judge([], c(pass_n=m - 1), m)[1], "INVALID SHORT")
    check("a key -> INPUT", judge(["[BI] 3:1 key make 69"], c(), m)[1], "INVALID INPUT")
    check("idle records and device statuses are not input", IDLE.match("0:1 mouse btn 0") is not None and IDLE.match("1:14 pad status 0") is not None
          and IDLE.match("30:285 pad status 1") is not None and IDLE.match("5:0 joy sw 0") is not None, True)
    check("a click, a move, a direction, a key are input", [IDLE.match(x) is None for x in ("0:1 mouse btn 1", "0:1 mouse dx 3", "0:1 joy sw 0x10", "0:1 key make 40")], [True] * 4)
    # [Gate 4 -> Gate 3, 2026-12-13: the sat capture logs/r0586_h_kq1.log carries "[BI] 0:14 key status 1" (field 0, line 14: the keyboard attach
    #  status, AM_KBD_EV_STATUS, include/aminds/am_kbd_model.h:106 "code = 1 attached"; am_input_record.h:27), a device status like "pad status N",
    #  posted at boot with no user action; the IDLE rule omitted it (docs/gate4/reading.txt). Fail-first: these two checks FAILED on the old rule.]
    check("the keyboard attach/detach status is a device status, not input", [IDLE.match(x) is not None for x in ("0:14 key status 1", "0:14 key status 0")], [True] * 2)
    check("a key make and a key break are still input", [IDLE.match(x) is None for x in ("0:14 key make 69", "0:15 key break 69", "0:14 key status")], [True] * 3)
    check("the sat capture's own record, field 0 line 14, is not input", read_capture_text(["[BI] 0:14 key status 1", "[BH] 0 x"]), ([], 1))
    check("a record after the last [BH] line (a truncated tail) is outside the compared span", read_capture_text(["[BH] 0 x", "[BI] 0:1 mouse btn 0", "[BH] 1 x", "[BI] 1:5 mouse"]), ([], 2))
    check("no EXIT line -> NO-EXIT", judge([], c(exit=None), m)[1], "INVALID NO-EXIT")
    check("FAIL at field k -> ORACLE-FAIL", judge([], c(exit=1, fail=re.search(r"FAIL at field (\d+)", "FAIL at field %d" % (FIRST_DIFF_FIELD or 1))), m)[1], "FAIL ORACLE-FAIL")
    check("REFUSED -> INVALID REFUSED", judge([], c(exit=2, refused=re.search(r"REFUSED.*", "REFUSED: build id")), m)[1], "INVALID REFUSED")
    check("DAMAGED -> INVALID DAMAGED", judge([], c(exit=3, damaged=re.search(r"DAMAGED.*", "DAMAGED at field 5: x")), m)[1], "INVALID DAMAGED")
    check("dirty build -> NOT-ADMISSIBLE", judge([], c(dirty=True), m)[1], "INVALID NOT-ADMISSIBLE")
    if real:
        inputs, n_bh = read_capture(real)
        check("the committed capture %s (%d [BH] lines): its input records are idle ones" % (real.rsplit("/", 1)[-1], n_bh), inputs, [])
    print("read_h_kq1_r0586 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(a):
    if a[:1] == ["--selftest"]:
        return selftest(a[1] if len(a) > 1 else None)
    if len(a) != 2:
        print(__doc__); return 4
    if MIN_FIELDS is None:
        print("the reader's minimum is not set (FIRST_DIFF_FIELD unmeasured)"); return 2
    try:
        inputs, n_bh = read_capture(a[0]); cmp = read_cmp(a[1])
    except OSError as e:
        print("unreadable: %s" % e); return 2
    code, name, why = judge(inputs, cmp, MIN_FIELDS)
    print("capture %s: %d [BH] lines, %d input record(s); comparison EXIT %s" % (a[0].rsplit("/", 1)[-1], n_bh, len(inputs), cmp["exit"]))
    print("%s: %s" % (name, why))
    return code


sys.exit(main(sys.argv[1:]))
