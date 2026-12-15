#!/usr/bin/env python3
"""
read_h_sota_r0590.py - R0590 Gate 3: COPY-ADAPTED from R0588's read_h_sota_r0588.py (read, not edited; only the build name r0588-h -> r0590-h, this file's own name and selftest label changed;
the rules, the coverage floor 3,100 and the tail-garble rule are R0588's, its tests H23-H25 carried by inject_sitting_r0590.sh). The original docstring follows.
read_h_sota_r0590.py - R0588 Gate 0's reader of the H row: the board Oracle on State of the Art (clause C: "the Oracle passes on the board's own hash stream",
epsilon = 0 against the Frozen Reference), over as much of the demo as the hash stream allows. R0586's read_h_kq1_r0586.py, read, not edited: the same capture and
comparison rules (the idle device records are not input), with the differences THIS row needs:
  - the row is judged on its OWN banner (name r0590-h, disk State of the Art, board-hash=on, no flip core) as well as board_compare's own checks;
  - COVERAGE is read and printed: the fields compared n against the demo's 12,770 (the dancer leaves, docs/research/r0547_sota_music_tempo/findings.md; about 255 s):
    FULL if n >= 12,770, else PARTIAL with the fraction. Coverage is NOT a pass condition here: how much he asks of the Oracle is his decision (domande_draft.txt);
    the floor of the reader is ADR-0083 D2's 3,100 (SHORT below it), and `--need N` lets the run sheet impose the number he chooses;
  - a DAMAGED line AFTER a PASS verdict is the receive path's damage (R-UART-RX-DAMAGE), a cut of the coverage and not a failure: R0563's boots 5 and 7 read exactly so
    ("PASS over 6,121 fields, then DAMAGED at [BH] 6121; exit 3"), accepted by his "a: valgono (Recommended)". Damage BEFORE any verdict is INVALID.

  python3 -I -B read_h_sota_r0590.py [--need N] <capture.log> <cmp.out>
  python3 -I -B read_h_sota_r0590.py --selftest [<a committed H capture>]

THE RULES (each its own name; the first that applies wins, in this order):
  INVALID NO-BANNER      the capture holds no "=== Aminds IMAGE:" line;
  INVALID WRONG-IMAGE    the banner is not name r0590-h with disk State of the Art (Spaceballs).adf, board-hash=on and smp-cores=on, or it holds flip-core=on;
  INVALID REFUSED        the comparison says REFUSED (the build id, the ROM or the diskette is not the capture's: board_compare.sh's own checks);
  INVALID NOT-ADMISSIBLE the PASS line carries "NOT ADMISSIBLE (dirty build)";
  FAIL ORACLE-FAIL       the comparison says "FAIL at field k" or "FAIL at [BF] k" (EXIT 1): the board and the host first differ at field k;
  INVALID NO-EXIT        the comparison output has no EXIT line (a hand-made file is never trusted);
  INVALID DAMAGED        the comparison says DAMAGED and holds no "PASS over n fields" before it (damage before any verdict: the row is repeated once);
  INVALID EXIT-k         EXIT k other than 0, or 3 with a DAMAGED line, or without "PASS over n fields";
  INVALID INPUT          before the capture's last [BH] line, an input record other than an idle mouse button ("mouse btn 0"), an idle switch ("joy sw 0"), or a
                         device status ("pad status N", "key status N"), or any [BK] line: the row is defined with NO input;
  INVALID DAMAGED        (second form) a [BI] line that is not a well-formed record (no "field:offset" and device word) INSIDE the compared range, i.e. at or before the
                         [BH] line of the last compared field (PASS over n fields: [BH] n-1): a garbled line there is the receive path's damage in the compared span;
  INVALID SHORT          PASS over n fields with n < the floor (3,100, or --need N);
  NOTE (not a rule, R0588's reading of 2026-12-14): a [BI] line that is not well-formed and lies AFTER the last compared field (inside or past the stretch the
                         comparison reports DAMAGED) is damage, not input: counted apart ("garbled [BI] line in the damaged tail, not counted as input"), it does not
                         change a PASS. A WELL-FORMED non-idle record in that tail is still input (INVALID INPUT). The first capture (r0588_h_sota.log) carries "[BI] 609136dcad"
                         between [BH] 14125 and [BI] 14130:173 (fields 14126-14129 lost); the first version of this reader called it input.
  PASS                   no input, n >= the floor; printed with its coverage (FULL or PARTIAL) and whether damage cut the run.
Exit: 0 PASS, 1 FAIL, 3 INVALID, 2 unreadable, 4 usage.
"""
import re, sys

FLOOR = 3100               # ADR-0083 D2.1: at least 3,100 [BH] lines
DEMO_FIELDS = 12770        # the dancer leaves (R0547 findings.md)
IDLE = re.compile(r"^\S+ (mouse btn 0|joy sw (0|0x0+)|pad status \d+|key status \d+)\s*$")
WELLFORMED = re.compile(r"^\d+:\d+ \S+")   # a [BI] record: "field:offset" then the device word (R0586's records "0:14 key status 1", "35769:... mouse btn 0")
BH_IDX = re.compile(r"^\[BH\] (\d+)\b")
BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[([^\]]*)\] ===")


def load(path):
    return open(path, "rb").read().replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")


def read_capture_text(L, last_compared=None):
    """-> (inputs, n_bh, garbled_tail, garbled_inside). last_compared = the index of the last compared field (PASS over n fields: n-1), or None (every line is inside).
    The span is the lines up to the capture's last [BH]; the TAIL is the part of it after the [BH] line numbered last_compared (the damaged stretch, if any)."""
    n_bh, inputs, g_tail, g_in = 0, [], [], []
    last_bh = max([i for i, ln in enumerate(L) if ln.startswith("[BH] ")] or [-1])
    edge = -1                  # position of the [BH] line of the last compared field; no such line -> the whole span is inside
    if last_compared is not None:
        for i, ln in enumerate(L):
            m = BH_IDX.match(ln)
            if m and int(m.group(1)) == last_compared: edge = i; break
    tail_from = edge if edge >= 0 else last_bh + 1
    for pos, ln in enumerate(L[:last_bh + 1]):
        if ln.startswith("[BH] "): n_bh += 1
        elif ln.startswith("[BK]"): inputs.append(ln.strip())
        elif ln.startswith("[BI] "):
            r = ln[5:].strip()
            if not WELLFORMED.match(r): (g_tail if pos > tail_from else g_in).append(ln.strip())
            elif not IDLE.match(r): inputs.append(ln.strip())
    return inputs, n_bh, g_tail, g_in


def banner_check(L):
    for l in L:
        m = BANNER.search(l)
        if m:
            name, o = m.group(1), m.group(2)
            bad = [x for x in ("disk=State of the Art (Spaceballs).adf", "board-hash=on", "smp-cores=on") if x not in o] + (["flip-core=on present"] if "flip-core=on" in o else [])
            if name != "r0590-h" or bad: return "WRONG-IMAGE", "banner name %s%s" % (name, (", " + ",".join(bad)) if bad else "")
            return None, "ok"
    return "NO-BANNER", "the capture holds no '=== Aminds IMAGE:' line"


def read_cmp_text(t):
    m = re.findall(r"^EXIT (\d+)\s*$", t, re.M)
    mp = re.search(r"PASS over (\d+) fields", t)
    return {"text": t, "exit": int(m[-1]) if m else None, "pass_n": int(mp.group(1)) if mp else None,
            "refused": re.search(r"^REFUSED[^\n]*", t, re.M), "damaged": re.search(r"DAMAGED at[^\n]*", t),
            "fail": re.search(r"FAIL at (?:field|\[BF\]) (\d+)[^\n]*", t), "dirty": "NOT ADMISSIBLE (dirty build)" in t}


def judge(banner, inputs, cmp, floor, g_tail=(), g_in=()):
    if banner[0]: return 3, "INVALID " + banner[0], banner[1]
    if cmp["refused"]: return 3, "INVALID REFUSED", cmp["refused"].group(0)[:160]
    if cmp["dirty"]: return 3, "INVALID NOT-ADMISSIBLE", "the comparison ran on a dirty build"
    if cmp["fail"]: return 1, "FAIL ORACLE-FAIL", "the board and the host first differ at field %s" % cmp["fail"].group(1)
    if cmp["exit"] is None: return 3, "INVALID NO-EXIT", "the comparison output has no EXIT line"
    if cmp["damaged"] and cmp["pass_n"] is None: return 3, "INVALID DAMAGED", cmp["damaged"].group(0)[:160]
    if cmp["pass_n"] is None or cmp["exit"] not in (0, 3) or (cmp["exit"] == 3) != bool(cmp["damaged"]):
        return 3, "INVALID EXIT-%s" % cmp["exit"], "EXIT %s, DAMAGED %s, PASS over n fields %s" % (cmp["exit"], "present" if cmp["damaged"] else "absent", "present" if cmp["pass_n"] is not None else "absent")
    if inputs: return 3, "INVALID INPUT", "%d input record(s), the first: %s" % (len(inputs), inputs[0][:100])
    if g_in: return 3, "INVALID DAMAGED", "%d garbled [BI] line(s) inside the compared range (fields 0..%d), the first: %s" % (len(g_in), cmp["pass_n"] - 1, g_in[0][:60])
    n = cmp["pass_n"]
    if n < floor: return 3, "INVALID SHORT", "PASS over %d fields, %d required" % (n, floor)
    cov = ("COVERAGE FULL: %d >= %d fields (the whole demo, to the dancer leaving)" % (n, DEMO_FIELDS)) if n >= DEMO_FIELDS else \
          ("COVERAGE PARTIAL: %d of %d fields (%.1f %% of the demo, about %.0f s of %.0f s)" % (n, DEMO_FIELDS, 100.0 * n / DEMO_FIELDS, n / 50.08, DEMO_FIELDS / 50.08))
    cut = ("; the run was cut by %s (the receive path, R-UART-RX-DAMAGE, as R0563 boots 5 and 7)" % cmp["damaged"].group(0)[:60]) if cmp["damaged"] else ""
    gt = ("; %d garbled [BI] line in the damaged tail, not counted as input (first: %s)" % (len(g_tail), g_tail[0][:40])) if g_tail else ""
    return 0, "PASS", "PASS over %d fields (>= %d), no input; %s%s%s" % (n, floor, cov, cut, gt)


def selftest(real):
    ok = True
    def check(name, got, want):
        nonlocal ok
        good = got == want; ok &= good
        print("  [%s] %s: %s" % ("PASS" if good else "FAIL", name, got))
    B = lambda: (None, "ok")
    c = lambda **k: dict({"text": "", "exit": 0, "pass_n": 13000, "refused": None, "damaged": None, "fail": None, "dirty": False}, **k)
    d = lambda s: re.search(r"DAMAGED.*", s)
    j = lambda **k: judge(k.pop("b", B()), k.pop("inputs", []), c(**k), k.pop("floor", FLOOR))[1]
    check("full run: PASS, coverage FULL", judge(B(), [], c(), FLOOR)[2].count("COVERAGE FULL"), 1)
    check("half run: PASS, coverage PARTIAL", judge(B(), [], c(pass_n=6121), FLOOR)[2].count("COVERAGE PARTIAL"), 1)
    check("R0563's shape (PASS then DAMAGED, EXIT 3) is a PASS with the cut said", judge(B(), [], c(pass_n=6121, exit=3, damaged=d("DAMAGED at [BH] 6121: lost")), FLOOR)[1], "PASS")
    check("damage with no PASS line is INVALID DAMAGED", j(pass_n=None, exit=3, damaged=d("DAMAGED at field 0: no valid [BH] line")), "INVALID DAMAGED")
    check("EXIT 3 without a DAMAGED line is INVALID EXIT-3", j(exit=3), "INVALID EXIT-3")
    check("boundary: exactly the floor passes", j(pass_n=FLOOR), "PASS")
    check("floor - 1 is SHORT", j(pass_n=FLOOR - 1), "INVALID SHORT")
    check("--need 12770: 12769 is SHORT, 12770 passes", (j(pass_n=12769, floor=12770), j(pass_n=12770, floor=12770)), ("INVALID SHORT", "PASS"))
    check("FAIL at field k", judge(B(), [], c(exit=1, fail=re.search(r"FAIL at field (\d+)", "FAIL at field 4123")), FLOOR)[:2], (1, "FAIL ORACLE-FAIL"))
    check("FAIL at [BF] k", j(exit=1, fail=re.search(r"FAIL at (?:field|\[BF\]) (\d+)", "FAIL at [BF] 9")), "FAIL ORACLE-FAIL")
    check("a FAIL after damage is still FAIL", j(exit=1, damaged=d("DAMAGED at [BH] 9"), fail=re.search(r"FAIL at field (\d+)", "FAIL at field 2")), "FAIL ORACLE-FAIL")
    check("a key -> INPUT", j(inputs=["[BI] 3:1 key make 69"]), "INVALID INPUT")
    check("idle records and statuses are not input", all(IDLE.match(x) for x in ("0:1 mouse btn 0", "1:14 pad status 0", "30:285 pad status 1", "5:0 joy sw 0", "0:14 key status 1")), True)
    check("a click, a move, a direction, a key make/break are input", [IDLE.match(x) is None for x in ("0:1 mouse btn 1", "0:1 mouse dx 3", "0:1 joy sw 0x10", "0:1 key make 40", "0:1 key break 40")], [True] * 5)
    check("no EXIT line", j(exit=None), "INVALID NO-EXIT")
    check("REFUSED", j(exit=2, refused=re.search(r"REFUSED.*", "REFUSED: build id")), "INVALID REFUSED")
    check("dirty build", j(dirty=True), "INVALID NOT-ADMISSIBLE")
    ban = lambda s: banner_check(["x", s])[0]
    H = "=== Aminds IMAGE: r0590-h [layout=default smp=on smp-cores=on disk-menu=on usb-host=on simd=neon disk=State of the Art (Spaceballs).adf board-hash=on id=abc] ==="
    check("the right banner", ban(H), None)
    check("an F banner (flip core)", ban(H.replace("r0590-h", "r0590-f").replace("board-hash=on", "flip-core=on")), "WRONG-IMAGE")
    check("another diskette", ban(H.replace("State of the Art (Spaceballs)", "Kq")), "WRONG-IMAGE")
    check("no banner", banner_check(["[BH] 0 x"])[0], "NO-BANNER")
    check("a record after the last [BH] (a truncated tail) is outside the compared span", read_capture_text(["[BH] 0 x", "[BI] 0:1 mouse btn 0", "[BH] 1 x", "[BI] 1:5 mouse"])[:2], ([], 2))
    # the garbled [BI] line of the first capture (2026-12-14): the damaged tail after the last compared field
    T = ["[BH] 0 x", "[BI] 0:1 mouse btn 0", "[BH] 1 x", "[BI] 609136dcad", "[BH] 5 x"]
    tj = lambda L, last, **k: (lambda r: judge(B(), r[0], c(**k), FLOOR, r[2], r[3]))(read_capture_text(L, last))
    check("T-a garbled [BI] in the damaged tail (after [BH] 1, the last compared): PASS, the note said", (tj(T, 1, pass_n=3100, exit=3, damaged=d("DAMAGED at field 2: x"))[1], "garbled [BI] line in the damaged tail, not counted as input" in tj(T, 1, pass_n=3100, exit=3, damaged=d("DAMAGED at field 2: x"))[2]), ("PASS", True))
    check("T-b the same garbled line INSIDE the compared range (last compared = 5): INVALID DAMAGED", tj(T, 5, pass_n=3100, exit=3, damaged=d("DAMAGED at field 6: x"))[1], "INVALID DAMAGED")
    check("T-b2 no compared range known (None): the whole span is inside, INVALID DAMAGED", tj(T, None)[1], "INVALID DAMAGED")
    check("T-c a well-formed key record in the tail: INVALID INPUT", tj(T[:3] + ["[BI] 3:1 key make 69"] + T[4:], 1, pass_n=3100, exit=3, damaged=d("DAMAGED at field 2: x"))[1], "INVALID INPUT")
    check("T-c2 a well-formed idle record in the tail is not input, not garbled", read_capture_text(T[:3] + ["[BI] 2:9 mouse btn 0"] + T[4:], 1)[0::2], ([], []))
    check("T-d a garbled line is not a [BH] and does not move the edge", read_capture_text(T, 1)[1:3], (3, ["[BI] 609136dcad"]))
    if real:
        inputs, n_bh = read_capture_text(load(real))[:2]
        check("the committed capture %s (%d [BH] lines): its input records are idle ones" % (real.rsplit("/", 1)[-1], n_bh), inputs, [])
    print("read_h_sota_r0590 selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(a):
    if a[:1] == ["--selftest"]: return selftest(a[1] if len(a) > 1 else None)
    floor, args, i = FLOOR, [], 0
    while i < len(a):
        if a[i] == "--need" and i + 1 < len(a): floor = int(a[i + 1]); i += 2
        else: args.append(a[i]); i += 1
    if len(args) != 2: print(__doc__); return 4
    try:
        L = load(args[0]); cmp = read_cmp_text(open(args[1], "r", errors="replace").read())
        inputs, n_bh, g_tail, g_in = read_capture_text(L, None if cmp["pass_n"] is None else cmp["pass_n"] - 1)
    except OSError as e:
        print("unreadable: %s" % e); return 2
    code, name, why = judge(banner_check(L), inputs, cmp, floor, g_tail, g_in)
    print("capture %s: %d [BH] lines, %d input record(s), %d garbled [BI] line(s) (%d in the damaged tail); comparison EXIT %s" % (args[0].rsplit("/", 1)[-1], n_bh, len(inputs), len(g_tail) + len(g_in), len(g_tail), cmp["exit"]))
    print("%s: %s" % (name, why))
    return code


sys.exit(main(sys.argv[1:]))
