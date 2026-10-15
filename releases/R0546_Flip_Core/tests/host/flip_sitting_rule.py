#!/usr/bin/env python3
"""R0546 (ADR-0084 D12, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; annotation A-1; specs/flip_core.md 11.3-11.5;
Gate 2 attempt 5 conditions C-B1, C-B2, C-B3, C-B6) THE RULE OF SITTING (b): the product image F (the flip core, the cut at the marker) on the three titles, judged.

    python3 -I -B flip_sitting_rule.py [options] CAP x6           the six benchmark captures (F and S on each title; roles and titles from the BANNERS, any order)
        --statement FILE      statement.txt (SPEC 11.5's fixed keys); absent: row 3, "not a pass" (silence is not consent)
        --oracle CAP1 CMP1 GRAM1 CAP2 CMP2 GRAM2   the two H boots (Capricorn One, Workbench 1.3) for R0544's board_oracle_rule.py, with --h-id COMMIT
        --g CAP               the optional boot G (cut off, State of the Art): printed, it changes no outcome (C-B1)
        --repeated ROLE:TITLE a capture given here is the REPEAT of an invalid boot of that kind (F:sota, S:capricorn, H:wb13 ...); invalid again = STOP (C-B3)
        --commit COMMIT       the commit the images were built from: the machine check of SPEC 12.4, printed beside the reading
        --images FILE         tests/target/bench_images_r0546.txt, quoted (V6) and passed to the speedup reading
        --speedup             also run R0544's speedup_reading.py (the C' arm; R and P from R0540's committed captures), printed BESIDE the outcome
        --firmware-note TEXT  his words on the firmware, printed
    python3 -I -B flip_sitting_rule.py --selftest      every row of D12.4, C-B1/C-B2/C-B3/C-B6, the machine check; every case through the Perl second reader
                                                       (flip_sitting_rule_2.sh), which must print the same canonical line

It IMPORTS by path, without editing them: R0543's default_flip_rule.py (the capture reader with R0542's picocom strip and cut-tail rule, the two old grammar
checkers, V1, V3, the tier arithmetic, V7, V8), R0544's board_oracle_rule.py (the H boots) and speedup_reading.py (run as a program); this release's
tests/check_flip_log_grammar.sh (the flip block's grammar) and flip_cal_reading.py's measurement table (F4's figures).

VALIDITY (analogues of ADR-0082 D6's V1-V8). V1 each capture complete to its stop (F: State of the Art 260 s, Capricorn One 205, Workbench 1.3 200; S: 180,
205, 200), every mandatory field, no duplicate t, R0543's two grammar checkers, and on F the flip grammar. V2 each F capture is the F image: banner tokens
' smp=on smp-cores=on flip-core=on flip-cut=on', no research token, no flip-cal=on, exactly one G6 line, a '[R0546] flip core: started' line, ' smp=3/3' on
every status line, no cores: block, ' wk=' core 1's count rising by at least 1,000 a window from t = 30 and core 2's and core 3's counts CONSTANT (core 2
runs the flip worker, not R0535's idle loop: Gate 3 part A open item O-9). V3 each S capture is R0543's S (R0543's check). V4 throttled=0x00000000 on every
status line: on an F capture a non-zero value is HARD (D12.4 row 1, R-FLIP-POWER); on an S or H capture it is an INVALID boot. V5 the firmware is his
word: the statement's firmware_same KEY must be present (C-B3; a statement without it is malformed: the session asks him); its value 'no' is row 2.
V6 equal disk= per title and the names r0546-bench-f / r0546-bench-s. V7 R0543's state equality (eight fields at every common t up to the tier stop).
V8 R0543's output counters: a violation caps the tier at 2, as R0543's rule has it (D12.3 F5: "as R0543's rule has them and with no clause added").

THE RULE PER F CAPTURE, every 5-second window after t = 30 (D12.3, with annotation A-1's numbers: O2, L_late 10,000 us, fanc printed not bounded):
F1 fstall = 0, no ' flip: refused' (and no ' flip: torn' after t = 30: an unreadable window), Delta fl >= 1 per window; fmis = 0 and no WARNING / FATAL are
HARD (row 1). F2 Delta late = 0 and Delta early = 0; fage, fskew, frt printed, no latency clause. F3 (O2) fanc printed; fsync >= 1 by t = 60. F4 RECORDED,
NOT JUDGED (A-Q4 (b)): Delta fdrop, frep, cdrop, fskip and the fph spread printed per window, the whole run and the finale (t = 220-255) summarised.
F5 R0543's V1-V4, V6-V8 and tier reading between F and S (windows to t = 180 on State of the Art), throttled = 0 on F (hard), hage_ms <= 2,000 in every
window after t = 30 else the throttle reading is UNDETERMINED (row 8), and the H boots: board_oracle_rule.py STOP (a hash difference, a WARNING) is hard,
FAIL (fewer than 3,000 fields at 205 s, C-B6, or another FAIL of its rule) is an INSTRUMENT failure, DAMAGED is an invalid boot. F6 mix = 0 in every window;
cdrop, fdrop reported. F7 his statement, read from statement.txt, never inferred.

INVALID BOOTS (repeated at most once per boot - the same arm and title, C-B3): capture damage (a status line without a mandatory field, a duplicate t, a
grammar line rejected without a FATAL or WARNING, an S capture ending early), a wrong image name or diskette, a missing capture, throttled above 0 on an S
or H boot, an H boot DAMAGED, an H boot MISSING (no --oracle). A repeat (--repeated) that is invalid again is a STOP (row 1). An F capture that ends
early is a hang: hard.

THE OUTCOME: the ten ordered rows of D12.4 (ROWS below), the first that applies decides. Exit codes, one per outcome class (C-B2):
    0 PASS (row 10)   5 PASS, Q5 REOPENED (row 10 with lag_noticed: yes; the freeze waits for his answer)   3 STOP (rows 1, 4, 5, 6)   4 PARTIAL (rows 7, 8, 9)
    6 NOT READ (row 2: firmware_same: no; R-FLIP-FIRMWARE has fired)   7 NOT A PASS (row 3: no statement)   1 INVALID (a boot to repeat; no row is read)   2 usage
The speedup reading's verdict (UNAMBIGUOUS 0, AMBIGUOUS 4, ...) is printed BESIDE the outcome and never changes it or this script's exit code (C-B2).
"""
import importlib.util
import os
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
SECOND = os.path.join(HERE, "flip_sitting_rule_2.sh")
FLIP_GRAMMAR = os.path.join(ROOT, "tests/check_flip_log_grammar.sh")
SPEEDUP = os.path.join(ROOT, "releases/R0544_Cores_Acceptance/tests/host/speedup_reading.py")
R40_CAPS = [os.path.join(ROOT, "releases/R0540_Cores_Allocation/tests/target", f) for f in
            ("01-r-sota.log", "02-f-sota.log", "03-f-capricorn.log", "04-r-capricorn.log", "05-r-wb13.log", "06-f-wb13.log")]
R40_IDENTITY = os.path.join(ROOT, "releases/R0540_Cores_Allocation/tests/target/reference_identity.out")
DECLARED = os.path.join(ROOT, "releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt")
FLIP_BASE = "f4a805f8"


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


r43 = _load("r0543_rule", os.path.join(ROOT, "releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py"))
bo = _load("r0544_board_oracle", os.path.join(ROOT, "releases/R0544_Cores_Acceptance/tests/host/board_oracle_rule.py"))
fcr = _load("r0546_flip_cal_reading", os.path.join(HERE, "flip_cal_reading.py"))

F_NAME, S_NAME, G_NAME, H_NAME = "r0546-bench-f", "r0546-bench-s", "r0546-bench-g", "r0544-bench-h"
TITLES = r43.TITLES                                    # key -> (name, tier stop)
F_STOP = {"sota": 260, "capricorn": 205, "wb13": 200}  # D12.2: State of the Art to t >= 260 (the finale); the tier window stays cut at 180
WARM = 30
HAGE_MAX_MS = 2000
TEAR = ["gone", "less", "as-before", "worse"]          # the worst of the three decides, in this order
KEYS = ("sota_tearing", "capricorn_tearing", "wb13_tearing", "picture_sound_usual_apart_from_tearing", "stutter_or_flashing_seen", "lag_noticed", "firmware_same")
FLIP_KEYS = ("fl", "fp", "cdrop", "fdrop", "frep", "fskip", "fmis", "fsync", "fancbad", "fstall", "late", "early", "mix", "hage_ms")
RESEARCH = r43.RESEARCH + ("flip-cal=on",)

# THE TEN ORDERED ROWS OF ADR-0084 D12.4 (the first that applies decides). Each predicate reads the facts dict; mutate_flip_rules.sh reorders them.
ROWS = [
    (1, "hard", "STOP", lambda f: bool(f["hard"])),
    (2, "firmware_same: no", "NOT READ", lambda f: f["st"] is not None and f["st"]["firmware_same"] == "no"),
    (3, "no statement", "NOT A PASS", lambda f: f["st"] is None),
    (4, "tearing as before or worse", "STOP", lambda f: f["worst"] in ("as-before", "worse")),
    (5, "picture or sound not as usual", "STOP", lambda f: f["st"] is not None and f["st"]["picture_sound_usual_apart_from_tearing"] == "no"),
    (6, "an instrument failure with tearing not gone", "STOP", lambda f: bool(f["instrument"]) and f["worst"] != "gone"),
    (7, "tearing less", "PARTIAL", lambda f: f["worst"] == "less"),
    (8, "tier 2 / undetermined, or an instrument failure with tearing gone", "PARTIAL",
     lambda f: f["tier"] == 2 or f["undetermined"] or bool(f["hage_und"]) or (bool(f["instrument"]) and f["worst"] == "gone")),
    (9, "stutter or flashing seen", "PARTIAL", lambda f: f["st"] is not None and f["st"]["stutter_or_flashing_seen"] == "yes"),
    (10, "otherwise", "PASS", lambda f: True),
]
EXIT = {"PASS": 0, "PASS, Q5 REOPENED": 5, "STOP": 3, "PARTIAL": 4, "NOT READ": 6, "NOT A PASS": 7, "INVALID": 1}


class Usage(Exception):
    pass


# ---------------------------------------------------------------------------------------------------------------- the statement
def read_statement(path):
    """-> dict of the fixed keys (SPEC 11.5); a malformed file raises Usage: the session asks him which key he means, it never maps his words"""
    d = {}
    for l in open(path, encoding="utf-8", errors="replace").read().replace("\r", "").split("\n"):
        if not l.strip() or l.lstrip().startswith("#"):
            continue
        m = re.match(r"^\s*([a-z_0-9]+)\s*:\s*(.*?)\s*$", l)
        if not m:
            raise Usage("statement.txt: a line that is not 'key: value': %r" % l[:60])
        d[m.group(1)] = m.group(2)
    for k in KEYS:
        if k not in d:
            raise Usage("statement.txt: the key %s is missing (C-B3: the firmware rule is the key's presence; every key is his word) - the session asks him" % k)
    for k in ("sota_tearing", "capricorn_tearing", "wb13_tearing") + (("g_sota_tearing",) if "g_sota_tearing" in d else ()):
        if d[k] not in TEAR:
            raise Usage("statement.txt: %s is %r, not one of %s - the session asks him which he means, never maps" % (k, d[k], "/".join(TEAR)))
    for k in KEYS[3:]:
        if d[k] not in ("yes", "no"):
            raise Usage("statement.txt: %s is %r, not yes or no - the session asks him" % (k, d[k]))
    return d


def worst_tearing(st):
    return None if st is None else max((st[k] for k in ("sota_tearing", "capricorn_tearing", "wb13_tearing")), key=TEAR.index)


# ---------------------------------------------------------------------------------------------------------------- the F capture's flip block
def flip_values(line):
    """the flip block's cumulative values of a status line, {key: int}; 'refused' / 'torn' / None"""
    if " flip: refused" in line:
        return "refused"
    if " flip: torn" in line:
        return "torn"
    m = re.search(r" flip: on (.*?)(?: aw: |$)", line)
    if not m:
        return None
    v = {}
    for k in FLIP_KEYS:
        mm = re.search(r"(?:^| )" + k + r"=(\d+)(?: |$)", m.group(1))
        if mm:
            v[k] = int(mm.group(1))
    return v


def f_instrument_and_hard(cap):
    """-> (hard reasons, instrument reasons, hage reasons) of one F capture (F1, F2, F3, F6, F5's hage and the hard parts of F1)"""
    hard, ins, hage = [], [], []
    rows = [(t, flip_values(l)) for t, l in cap["status"]]
    p = cap["path"]
    for t, v in rows:
        if v == "refused":
            ins.append("F1 %s t=%d: flip: refused (the flip core was not started)" % (p, t)); break
    for t, v in rows:
        if v == "torn" and t >= WARM:
            ins.append("F1 %s t=%d: flip: torn (the window cannot be read)" % (p, t)); break
    good = [(t, v) for t, v in rows if isinstance(v, dict) and all(k in v for k in FLIP_KEYS)]
    byt = dict(good)
    if any(v["fmis"] > 0 for _, v in good):
        hard.append("F1 %s: fmis above 0 (the firmware did not take an offset) - hard (D12.4 row 1)" % p)
    for t, v in good:
        if t >= WARM and v["fstall"] != 0:
            ins.append("F1 %s t=%d: fstall=%d (core 2 stopped consuming)" % (p, t, v["fstall"])); break
    for t, v in good:
        if t - 5 >= WARM and (t - 5) in byt:
            a = byt[t - 5]
            if v["fl"] - a["fl"] < 1:
                ins.append("F1 %s t=%d: Delta fl = %d (core 2 is not flipping)" % (p, t, v["fl"] - a["fl"])); break
    for t, v in good:
        if t - 5 >= WARM and (t - 5) in byt:
            a = byt[t - 5]
            if v["late"] != a["late"] or v["early"] != a["early"]:
                ins.append("F2 %s t=%d: Delta late = %d, Delta early = %d (L_late = 10,000 us, A-1)" % (p, t, v["late"] - a["late"], v["early"] - a["early"])); break
    if not any(t <= 60 and v["fsync"] >= 1 for t, v in good):
        ins.append("F3 %s: no re-anchor by t = 60 (fsync = 0 on every status line up to t = 60)" % p)
    for t, v in good:
        if v["mix"] != 0:
            ins.append("F6 %s t=%d: mix=%d (a published frame holding rows of the next field; the cut is on)" % (p, t, v["mix"])); break
    for t, v in good:
        if t >= WARM and v["hage_ms"] > HAGE_MAX_MS:
            hage.append("F5 %s t=%d: hage_ms=%d above 2,000 after t = 30: the throttle reading is UNDETERMINED (row 8)" % (p, t, v["hage_ms"])); break
    return hard, ins, hage


def wk_f(cap):
    """V2's wk on an F capture: core 1's count rising by >= 1,000 a window from t = 30; cores 2 and 3 constant (O-9) -> problems"""
    ws = [(t, r43.window_of(l)["wk"]) for t, l in cap["status"]]
    if any(w is None for _, w in ws):
        return ["a status line without ' wk=a/b/c'"]
    bad = []
    if len({w[1:] for _, w in ws}) > 1:
        bad.append("wk's core 2 or core 3 count moves (%s): core 2 must run the flip worker, core 3 stay idle" % sorted({w[1:] for _, w in ws})[:3])
    byt = dict(ws)
    pairs = [(t, byt[t][0] - byt[t - 5][0]) for t, _ in ws if (t - 5) in byt and t - 5 >= WARM]
    low = [(t, d) for t, d in pairs if d < r43.WK_STEP]
    if low:
        bad.append("wk %s: core 1's step is below 1,000 at t=%s" % ("is CONSTANT (the Denise worker did not run)" if all(d == 0 for _, d in pairs) else "rises too slowly", ",".join(str(t) for t, _ in low[:5])))
    if not pairs:
        bad.append("no consecutive pair of status lines from t = 30: wk cannot be judged")
    return bad


def v2_f(cap):
    bad = []
    for need in ("smp=on", "smp-cores=on", "flip-core=on", "flip-cut=on"):
        if need not in cap["toks"]:
            bad.append("banner has no %s" % need)
    extra = [t for t in cap["toks"] if t in RESEARCH or t.startswith("cores-depth=")]
    if extra:
        bad.append("banner has %s" % extra)
    if cap["g6"] != 1:
        bad.append("%d G6 line(s), want exactly 1" % cap["g6"])
    if cap["smp_lines"] != cap["g6"]:
        bad.append("%d [SMP] line(s) that are not the one G6" % (cap["smp_lines"] - cap["g6"]))
    if cap["cores_block"]:
        bad.append("a cores: block")
    if "\n[R0546] flip core: started (" not in "\n" + cap["body"]:
        bad.append("no '[R0546] flip core: started' line")
    nos = [t for t, l in cap["status"] if not r43.window_of(l)["smp33"]]
    if nos:
        bad.append("status line(s) without ' smp=3/3' (first t=%d)" % nos[0])
    return bad + wk_f(cap)


def flip_grammar(cap):
    fd, p = tempfile.mkstemp(prefix="r0546_fg.")
    os.close(fd)
    try:
        open(p, "w", encoding="utf-8").write(cap["body"])
        r = subprocess.run(["bash", FLIP_GRAMMAR, p], capture_output=True, text=True)
        return None if r.returncode == 0 else next((l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l), "fails")[:120]
    finally:
        os.remove(p)


# ---------------------------------------------------------------------------------------------------------------- the machine check (SPEC 12.4)
def machine_check(machine_files, hal_files, declared):
    """-> problems: the machine diff must be empty and every changed src/hal file in the release's declared list"""
    bad = []
    if machine_files:
        bad.append("src/machine, include, tools, third_party or reference changed: %s" % ", ".join(machine_files[:4]))
    out = [f for f in hal_files if f not in declared]
    if out:
        bad.append("src/hal files outside the declared list: %s" % ", ".join(out[:4]))
    return bad


def git_machine_check(commit):
    def names(*paths):
        r = subprocess.run(["git", "-C", ROOT, "diff", "--name-only", FLIP_BASE, commit, "--"] + list(paths), capture_output=True, text=True)
        if r.returncode != 0:
            raise Usage("git diff %s %s failed: %s" % (FLIP_BASE, commit, r.stderr.strip()[:100]))
        return [x for x in r.stdout.split("\n") if x]
    decl = [l.strip() for l in open(DECLARED, encoding="utf-8") if l.strip() and not l.startswith("#")]
    return machine_check(names("src/machine", "include", "tools", "third_party", "reference"), names("src/hal"), decl)


# ---------------------------------------------------------------------------------------------------------------- the evaluation
def evaluate(paths, statement=None, oracle=None, h_id=None, g=None, repeated=(), commit=None, images=None, speedup=False, firmware=None, out=print, grammar=True):
    caps = [r43.load(p) for p in paths]
    hard, invalid, ins, hage = [], [], [], []
    inv_by = {}

    def inval(key, msg):
        invalid.append((key, msg))

    out("=== R0546 sitting (b) rule (ADR-0084 D12, annotation A-1): %d benchmark capture(s)%s ===" % (len(caps), ", the H boots" if oracle else ""))
    byt = {}
    for c in caps:
        c["role"], c["title"] = None, None
        if c["name"] is None:
            hard.append("%s: no banner at all - an EMPTY capture (a hang before the first line)" % c["path"])
            continue
        c["title"] = r43.title_of(c["disk"])
        c["role"] = "S" if c["name"] == S_NAME else ("F" if c["name"] == F_NAME else None)
        key = "%s:%s" % (c["role"] or "?", c["title"] or "?")
        if c["role"] is None:
            inval(key, "%s: image name %r is neither %s nor %s (a wrong image)" % (c["path"], c["name"], F_NAME, S_NAME))
        if c["title"] is None:
            inval(key, "%s: disk=%r is none of the three titles (a wrong diskette)" % (c["path"], c["disk"]))
        if len(c["banners"]) != 1:
            inval(key, "%s: %d banners (the capture must hold exactly one boot)" % (c["path"], len(c["banners"])))
        if c["role"] and c["title"]:
            byt.setdefault(c["title"], {}).setdefault(c["role"], []).append(c)
    for t in TITLES:
        for r in ("F", "S"):
            n = len(byt.get(t, {}).get(r, []))
            if n != 1:
                inval("%s:%s" % (r, t), "title %s arm %s: %d capture(s), want exactly 1" % (TITLES[t][0], r, n))
    for c in caps:
        if not (c["role"] and c["title"]):
            continue
        key = "%s:%s" % (c["role"], c["title"])
        stop = F_STOP[c["title"]] if c["role"] == "F" else TITLES[c["title"]][1]
        st_f, inv = [], []
        r43.check_v1(c, stop, c["role"], st_f, inv, grammar)
        hard += st_f
        for m in inv:
            inval(key, m)
        if c["role"] == "F":
            if grammar:
                gm = flip_grammar(c)
                if gm:
                    (hard.append if (c["fatal"] or c["warn"]) else (lambda m: inval(key, m)))("V1 %s: the flip grammar fails: %s" % (c["path"], gm))
            for m in v2_f(c):
                hard.append("V2 %s: %s" % (c["path"], m))
            if c["warn"] or c["fatal"]:
                hard.append("%s: WARNING x%d / FATAL or [FAIL] x%d %s - hard" % (c["path"], c["warn"], c["fatal"], c["fatal_lines"][:1]))
            nz = r43.v4_problems(c)
            if nz:
                hard.append("V4 %s: throttled above 0 on an F boot at t=%s - hard (R-FLIP-POWER, D12.4 row 1)" % (c["path"], ",".join(map(str, nz[:6]))))
            h, i, a = f_instrument_and_hard(c)
            hard += h
            ins += i
            hage += a
        else:
            inv3, stp3 = r43.check_v3(c)
            for m in inv3:
                inval(key, "V3 %s: an S capture: %s" % (c["path"], m))
            for m in stp3:
                hard.append("V3 %s: an S capture: %s" % (c["path"], m))
            nz = r43.v4_problems(c)
            if nz:
                inval(key, "V4 %s: throttled above 0 on an S boot at t=%s (an invalid boot, repeated)" % (c["path"], ",".join(map(str, nz[:6]))))
    for t, d in byt.items():
        if len(d.get("S", [])) == 1 and len(d.get("F", [])) == 1 and d["S"][0]["disk"] != d["F"][0]["disk"]:
            inval("F:%s" % t, "V6 %s: the two images carry different disk= names" % TITLES[t][0])
    # V7 and V8
    v8 = []
    for t, d in byt.items():
        if len(d.get("S", [])) == 1 and len(d.get("F", [])) == 1:
            sl, fl_ = dict(d["S"][0]["status"]), dict(d["F"][0]["status"])
            for tt in sorted(set(sl) & set(fl_)):
                if tt > TITLES[t][1]:
                    continue
                for k in r43.V7F:
                    if r43.fld(sl[tt], k) != r43.fld(fl_[tt], k):
                        hard.append("V7 %s t=%d: %s differs (S %s, F %s) - the machine's published state differs (Manifest 4.4)" % (TITLES[t][0], tt, k, r43.fld(sl[tt], k), r43.fld(fl_[tt], k)))
                        break
                for k in r43.V8F:
                    a, b = r43.num(sl[tt], k), r43.num(fl_[tt], k)
                    if a is not None and b is not None and b > a:
                        v8.append((t, tt, k, a, b))
    # the H boots (R0544's board Oracle): STOP hard, FAIL instrument (C-B6), DAMAGED invalid
    oracle_v = None
    if oracle:
        lines = []
        _, classes, oracle_v = bo.evaluate(list(oracle), h_id, H_NAME, firmware, out=lines.append)
        for l in lines:
            out("  [oracle] " + l)
        for i, cls in enumerate(classes, 1):
            key = "H:%s" % ("capricorn" if i == 1 else "wb13")
            if cls == "STOP":
                hard.append("H boot %d: board Oracle STOP (a hash difference, a WARNING/FATAL, a hang) - hard (C-B6)" % i)
            elif cls == "FAIL":
                ins.append("H boot %d: board Oracle FAIL (fewer than 3,000 fields at 205 s, or another FAIL of its rule) - an instrument failure (C-B6)" % i)
            elif cls == "DAMAGED":
                inval(key, "H boot %d: board Oracle DAMAGED (a lost byte, a wrong image, stopped early) - an invalid boot, repeated" % i)
    else:
        for key in ("H:capricorn", "H:wb13"):
            inval(key, "%s: the H boot is missing - the board Oracle's two boots are part of the sitting (D12.2, D12.5: not negotiable); a boot to make" % key)
    # C-B3: a repeat that is invalid again is a STOP
    for key, msg in invalid:
        inv_by.setdefault(key, []).append(msg)
    for key in sorted(inv_by):
        if key in repeated:
            hard.append("%s: the REPEAT of an invalid boot is invalid again (%s) - a STOP (C-B3, D12.4 row 1)" % (key, inv_by[key][0][:90]))
    # F5's tier (R0543's arithmetic, imported)
    tier, undetermined, tiers = None, False, {}
    if not hard and not invalid:
        worst = 0
        for t in TITLES:
            S = r43.windows_of(byt[t]["S"][0], TITLES[t][1])
            F = r43.windows_of(byt[t]["F"][0], TITLES[t][1])
            j = r43.judge_title(S, F)
            tiers[t] = j
            if j["undetermined"]:
                undetermined = True
            if j["tier"]:
                worst = max(worst, j["tier"])
        if v8 and worst == 1:
            worst = 2
        tier = worst
        if tier == 3:
            hard.append("F5: R0543's tier 3 (ADR-0082 D3: tier 3 stops; nothing is merged) - hard (D12.4 row 1)")
    st = statement
    facts = {"hard": hard, "invalid": invalid, "instrument": ins, "hage_und": hage, "tier": tier, "undetermined": undetermined, "st": st, "worst": worst_tearing(st)}
    # the report
    for t in TITLES:
        if t in tiers and tiers[t]["units"]:
            j = tiers[t]
            out("  F5 tier %s: %d (n(H) %d%s)" % (TITLES[t][0], j["tier"], j["n"], ", UNDETERMINED" if j["undetermined"] else ""))
        elif t in tiers:
            out("  F5 tier %s: no H window (n(H) 0, UNDETERMINED)" % TITLES[t][0])
    if v8:
        out("  V8: %d window(s) where an output counter is higher on F than on S: the tier is capped at 2 (R0543's rule)" % len(v8))
    for c in caps:
        if c.get("role") == "F":
            mt, _ = fcr.read_measure(c["body"])
            out("  F4 (recorded, not judged; A-Q4 (b)) %s %s: %s" % (TITLES.get(c["title"], ("?",))[0], c["path"], " | ".join(l for l in mt if not l.startswith(("window", "w t="))) ))
            last = [v for _, v in ((t, flip_values(l)) for t, l in c["status"]) if isinstance(v, dict)]
            if last:
                out("      F2/F6 printed: the last block: fage, fskew, frt as on the line; cdrop=%d fdrop=%d frep=%d fskip=%d mix=%d fsync=%d" % (
                    last[-1].get("cdrop", -1), last[-1].get("fdrop", -1), last[-1].get("frep", -1), last[-1].get("fskip", -1), last[-1].get("mix", -1), last[-1].get("fsync", -1)))
    if g:
        gc = r43.load(g)
        gv = [v for _, v in ((t, flip_values(l)) for t, l in gc["status"]) if isinstance(v, dict)]
        out("  G (the optional boot, cut off; printed, it changes no outcome - C-B1): name %s, last mix=%s, last t=%s%s" % (
            gc["name"], gv[-1].get("mix") if gv else "-", gc["status"][-1][0] if gc["status"] else "-",
            "" if gc["name"] == G_NAME else " (NOT r0546-bench-g: a note)"))
        if st and "g_sota_tearing" in st:
            out("  G statement: g_sota_tearing: %s (printed beside, changes no outcome)" % st["g_sota_tearing"])
    if commit:
        mc = git_machine_check(commit)
        out("  machine check (SPEC 12.4, the C' arm's reading of ADR-0083 D1.7): %s" % ("holds: git diff %s %s -- src/machine include tools third_party reference is empty and every changed src/hal file is declared" % (FLIP_BASE, commit[:12]) if not mc else "FAILS: " + "; ".join(mc)))
    if images:
        for l in open(images, encoding="utf-8", errors="replace"):
            if l.strip() and not l.startswith("#"):
                out("  V6 recipe row: " + l.strip()[:200])
    out("  V5 firmware: %s" % (("his word: \"%s\"" % firmware) if firmware else ("firmware_same: %s (the statement's key)" % st["firmware_same"]) if st else "NOT STATED"))
    for m in hard:
        out("  [HARD] " + m)
    for k, m in invalid:
        out("  [INVALID %s] %s" % (k, m))
    for m in ins:
        out("  [INSTRUMENT] " + m)
    for m in hage:
        out("  [UNDETERMINED] " + m)
    # the outcome
    if not hard and invalid:
        row, outcome = None, "INVALID"
        out("OUTCOME: INVALID - repeat the boot(s) named above, once each (a second invalid boot of the same kind is a STOP); no row is read")
    else:
        row = next(n for n, _, _, p in ROWS if p(facts))
        outcome = next(o for n, _, o, _ in ROWS if n == row)
        if row == 10 and st is not None and st["lag_noticed"] == "yes":
            outcome = "PASS, Q5 REOPENED"
        out("OUTCOME: row %d (%s): %s" % (row, next(d for n, d, _, _ in ROWS if n == row), outcome))
    if st is not None:
        out("  lag_noticed: %s%s" % (st["lag_noticed"], " - the freeze waits for his answer on Q5 (R-FLIP-LATENCY)" if outcome == "PASS, Q5 REOPENED" else " (printed beside; it changes nothing outside row 10)"))
    if outcome not in ("PASS", "PASS, Q5 REOPENED"):
        out("  the shipped image stays the flip-off one; the C' reading of this day is 'not the shipped image' (D12.5); a PARTIAL goes to Francesco, never accepted by the session")
    if speedup:
        sp = run_speedup(paths, images, firmware)
        out("  speedup reading (BESIDE the outcome; it never changes it): %s" % sp)
    canon = "canonical: row=%s outcome=%s exit=%d tier=%s undetermined=%d instrument=%d hage_und=%d hard=%d invalid=%d oracle=%s" % (
        row if row else "-", outcome.replace(" ", "_").replace(",", ""), EXIT[outcome], tier if tier is not None else "-", int(undetermined), int(bool(ins)),
        int(bool(hage)), int(bool(hard)), int(bool(invalid) and not hard), oracle_v or "none")
    out(canon)
    return EXIT[outcome], canon


def run_speedup(paths, images, firmware):
    args = ["python3", "-I", "-B", SPEEDUP, "--identity-proof", R40_IDENTITY, "--c-name", F_NAME, "--s-name", S_NAME]
    if images:
        args += ["--images", images]
    if firmware:
        args += ["--firmware-note", "C=" + firmware]
    r = subprocess.run(args + R40_CAPS + list(paths), capture_output=True, text=True)
    rd = next((l for l in r.stdout.splitlines() if l.startswith(("READING:", "VERDICT:"))), "no reading line")
    word = {0: "UNAMBIGUOUS", 4: "AMBIGUOUS (exit 4): reported to Francesco, not run again", 1: "INVALID (exit 1): reported to Francesco", 3: "STOP (exit 3): reported to Francesco"}.get(r.returncode, "exit %d" % r.returncode)
    return "%s - %s" % (word, rd[:220])


# ---------------------------------------------------------------------------------------------------------------- synthetic captures (the selftest)
def flip_block(t, o):
    fl = max(0, 50 * t - 40)
    v = {"fl": fl, "fp": 50 * t, "cdrop": t // 10, "fdrop": t // 8, "frep": t // 6, "fskip": t // 25, "fmis": 0, "fsync": 1 + t // 25, "fancbad": 0, "fstall": 0,
         "late": 0, "early": 0, "mix": 0, "hage_ms": 500}
    for k, (t0, val) in o.items():
        if t >= t0:
            v[k] = val(t, v[k]) if callable(val) else val
    return (" flip: on n=5 cut=1 mode=O2 phi=-4907 m=1000 fl=%(fl)d fp=%(fp)d cdrop=%(cdrop)d fdrop=%(fdrop)d frep=%(frep)d fskip=%(fskip)d fmis=%(fmis)d fage=9000/19000 "
            "fph=1000/9000/18000 fskew=0/0/0/3 frt=84/85/700/1500 hrt=15/17 hfail=0 fL=0 fanc=12 fsync=%(fsync)d fancbad=%(fancbad)d fstall=%(fstall)d late=%(late)d "
            "early=%(early)d mix=%(mix)d hage_ms=%(hage_ms)d fstkhw=688") % v


def f_text(disk, windows, stop, fo=None, refused_at=None, torn_at=None, no_started=False, extra_tok="", drop_tok=None, **kw):
    """an F capture: R0543's synthetic F capture made into the flip image's (name, tokens, the [R0546] lines, the flip block, wk's core 2 at 0)"""
    txt = r43.capture_text("F", disk, windows, stop, name=F_NAME, **kw)
    tok = " smp-cores=on flip-core=on flip-cut=on" + extra_tok
    if drop_tok:
        tok = tok.replace(" " + drop_tok, "")
    txt = txt.replace(" smp-cores=on disk=", tok + " disk=", 1)
    if not no_started:
        txt = txt.replace("[BOOT] 6 am_machine_init -> AM_OK\n", "[BOOT] 6 am_machine_init -> AM_OK\n[R0546] flip core: grant ok (virt_h=2560)\n"
                          "[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 m=1000)\n[R0546] flip core: anchored period_us=19999 r12=61673895\n", 1)
    out = []
    for l in txt.split("\n"):
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        if m:
            t = int(m.group(1))
            blk = " flip: refused" if (refused_at is not None and t >= refused_at) else (" flip: torn" if torn_at == t else flip_block(t, fo or {}))
            l = l.replace(" vs: off", blk, 1)
            l = re.sub(r" wk=(\d+)/2/1", r" wk=\1/0/1", l)
        out.append(l)
    return "\n".join(out)


def s_text(disk, windows, stop, **kw):
    return r43.capture_text("S", disk, windows, stop, name=S_NAME, **kw)


def statement_text(**o):
    d = {"sota_tearing": "gone", "capricorn_tearing": "gone", "wb13_tearing": "gone", "picture_sound_usual_apart_from_tearing": "yes", "stutter_or_flashing_seen": "no",
         "lag_noticed": "no", "firmware_same": "yes", "note": "synthetic"}
    d.update(o)
    return "".join("%s: %s\n" % (k, v) for k, v in d.items() if v is not None)


def second_reader(args):
    if not os.path.exists(SECOND):
        return None
    r = subprocess.run(["bash", SECOND] + args, capture_output=True, text=True)
    canon = next((l for l in r.stdout.splitlines() if l.startswith("canonical:")), None)
    return r.returncode, canon, r.stdout + r.stderr


def selftest():
    fails, n = [], [0]
    SOTA, CAP, WB = "State of the Art (Spaceballs).adf", "Capricorn One (Cydonia).adf", "Wb13_1.adf"
    W = r43.W
    tmp = tempfile.mkdtemp(prefix="r0546_fsr.")
    import atexit, shutil
    atexit.register(shutil.rmtree, tmp, True)  # also on FSR_FAILFAST's sys.exit (mutate_flip_rules.sh): the scratch never leaks

    def case(name, cond, detail=""):
        n[0] += 1
        print("  [%s] %s%s" % ("PASS" if cond else "FAIL", name, (": " + detail) if (detail and not cond) else ""))
        if not cond:
            fails.append(name)
            if os.environ.get("FSR_FAILFAST"):
                print("%d case(s), %d failed (stopped at the first: FSR_FAILFAST)" % (n[0], len(fails)))
                sys.exit(1)

    def sitting(name, want_row, want_exit, F_over=None, S_over=None, fkw=None, skw=None, st=None, oracle=None, g=None, repeated=(), want_canon=None, h_id="abc1234",
                grammar=False, damage_flip=None):
        d = tempfile.mkdtemp(dir=tmp)
        paths = []
        for tk, disk, stop_s in (("sota", SOTA, 180), ("capricorn", CAP, 205), ("wb13", WB, 200)):
            Sw = (S_over or {}).get(tk, {t: W(ratio=90) for t in range(5, stop_s + 1, 5)})
            Fw = (F_over or {}).get(tk, {t: W(ratio=100) for t in range(5, F_STOP[tk] + 1, 5)})
            p = os.path.join(d, "s_%s.log" % tk)
            k = dict((skw or {}).get(tk, {}))
            open(p, "w").write(s_text(k.pop("disk", disk), Sw, stop_s, **k))
            paths.append(p)
            p = os.path.join(d, "f_%s.log" % tk)
            k = dict((fkw or {}).get(tk, {}))
            txt = f_text(k.pop("disk", disk), Fw, F_STOP[tk], **k)
            if damage_flip == tk:
                txt = txt.replace(" fskip=", " fskp=", 1)  # one byte lost inside one status line's flip block
            open(p, "w").write(txt)
            paths.append(p)
        stp = None
        if st is not None:
            stp = os.path.join(d, "statement.txt")
            open(stp, "w").write(st)
        orc = None
        if oracle is not None:
            orc = []
            for i, (title, disk) in enumerate((("Capricorn One", CAP), ("Workbench 1.3", WB)), 1):
                orc += list(bo.synth(d, "h%d" % i, title, disk, **oracle.get(i, {})))
        gp = None
        if g is not None:
            gp = os.path.join(d, "g.log")
            open(gp, "w").write(f_text(SOTA, {t: W(ratio=100) for t in range(5, 185, 5)}, 180, **g).replace(F_NAME, G_NAME).replace(" flip-cut=on", ""))
        lines = []
        stmt = read_statement(stp) if stp else None
        rc, canon = evaluate(paths, statement=stmt, oracle=orc, h_id=h_id if orc else None, g=gp, repeated=repeated, out=lines.append, grammar=grammar)
        args = list(paths) + (["--statement", stp] if stp else []) + (["--oracle"] + orc + ["--h-id", h_id] if orc else []) + (["--g", gp] if gp else [])
        for r in repeated:
            args += ["--repeated", r]
        sec = second_reader(([] if grammar else ["--no-grammar"]) + args)
        row = re.search(r"row=(\S+)", canon).group(1)
        ok = (row == str(want_row)) and rc == want_exit and (want_canon is None or all(w in canon for w in want_canon))
        agree = sec is not None and sec[1] == canon and sec[0] == rc
        case(name, ok and agree, "row %s exit %d (want %s / %d); %s; second reader: %s" % (row, rc, want_row, want_exit, canon, (sec[0], sec[1]) if sec else "absent"))
        return lines, canon

    G = statement_text
    # ---- row 10 and its Q5 form
    sitting("row 10: PASS (all clean, tearing gone, picture and sound as usual, no stutter, no lag), exit 0", 10, 0, st=G(), oracle={})
    sitting("row 10 with lag_noticed: yes -> 'PASS, Q5 REOPENED', exit 5 (C-B2: its own exit code)", 10, 5, st=G(lag_noticed="yes"), oracle={})
    # ---- row 3: no statement (silence is not consent); row 2: firmware not the same
    sitting("row 3: no statement.txt -> NOT A PASS, exit 7 (C-B2)", 3, 7, st=None, oracle={})
    sitting("row 2: firmware_same: no -> NOT READ, exit 6 (C-B2), before row 4 (tearing worse) and row 9", 2, 6, st=G(firmware_same="no", sota_tearing="worse", stutter_or_flashing_seen="yes"), oracle={})
    # ---- row 1, the hard cases (C-B1: tier 3 with an otherwise perfect statement)
    S99 = {"sota": {t: W(ratio=99) for t in range(5, 185, 5)}}
    F97 = {"sota": {t: W(ratio=97, cyc=1010000) for t in range(5, 265, 5)}}
    sitting("C-B1 row 1: R0543's tier 3 with a perfect statement -> STOP, exit 3 (a tier 3 never reaches PASS)", 1, 3, S_over=S99, F_over=F97, st=G(), oracle={}, want_canon=["tier=3", "hard=1"])
    sitting("row 1: fmis above 0 on an F boot -> STOP (hard)", 1, 3, fkw={"capricorn": {"fo": {"fmis": (60, 1)}}}, st=G(), oracle={})
    sitting("row 1: a WARNING on an F boot -> STOP", 1, 3, fkw={"wb13": {"warn": True}}, st=G(), oracle={})
    sitting("row 1: throttled above 0 on an F boot -> STOP (hard, R-FLIP-POWER), not a repeat", 1, 3, fkw={"sota": {"thr": 0x50005}}, st=G(), oracle={})
    sitting("row 1: core 1's wk constant on an F boot -> STOP", 1, 3, fkw={"sota": {"wk": "const"}}, st=G(), oracle={})
    sitting("row 1: an F capture that ends before its stop (State of the Art at 200 s of 260) -> a hang, STOP", 1, 3, fkw={"sota": {"last_t": 200}}, st=G(), oracle={})
    sitting("row 1: the F banner without flip-cut=on (not the F image) -> STOP (a V-rule)", 1, 3, fkw={"wb13": {"drop_tok": "flip-cut=on"}}, st=G(), oracle={})
    sitting("row 1: a V7 state difference between F and S -> STOP", 1, 3, fkw={"capricorn": {"v7": {100: {"pc": "$00FC0000"}}}}, st=G(), oracle={})
    sitting("C-B6 row 1: the board Oracle's hash difference (EXIT 1) -> STOP", 1, 3, st=G(), oracle={2: {"exitc": 1, "pass_line": False}}, want_canon=["oracle=STOP"])
    # ---- invalid boots and the repeat bound (C-B3)
    sitting("INVALID: throttled above 0 on an S boot -> exit 1, the boot repeated", "-", 1, skw={"capricorn": {"thr": 0x50005}}, st=G(), oracle={})
    sitting("C-B3: the same S boot's REPEAT invalid again (--repeated S:capricorn) -> STOP, row 1", 1, 3, skw={"capricorn": {"thr": 0x50005}}, st=G(), oracle={}, repeated=("S:capricorn",))
    sitting("C-B3: a DIFFERENT boot's first invalid capture is repeated once (--repeated S:capricorn, the damage on S:wb13) -> INVALID, exit 1", "-", 1,
            skw={"wb13": {"thr": 0x50005}}, st=G(), oracle={}, repeated=("S:capricorn",))
    sitting("INVALID: a wrong diskette on an F boot -> exit 1", "-", 1, fkw={"wb13": {"disk": "Wb13_2.adf"}}, st=G(), oracle={})
    sitting("C-B6 INVALID: an H boot DAMAGED (a lost byte, EXIT 3) -> exit 1", "-", 1, st=G(), oracle={1: {"exitc": 3, "pass_line": False}})
    # ---- rows 4-9, each where a later row also applies (a reordering of two rows is caught: mutate_flip_rules.sh)
    sitting("row 4: tearing as before on one title (the worst decides), stutter also seen -> STOP", 4, 3, st=G(capricorn_tearing="as-before", stutter_or_flashing_seen="yes"), oracle={})
    sitting("row 4: tearing worse with picture not as usual -> STOP (row 4 before row 5)", 4, 3, st=G(wb13_tearing="worse", picture_sound_usual_apart_from_tearing="no"), oracle={})
    sitting("row 5: picture or sound not as usual, with an instrument failure and stutter -> STOP (row 5 before 6, 9)", 5, 3,
            st=G(picture_sound_usual_apart_from_tearing="no", stutter_or_flashing_seen="yes"), fkw={"sota": {"fo": {"late": (100, 1)}}}, oracle={})
    sitting("row 5: picture not as usual with an instrument failure and tearing less -> STOP, row 5 (row 5 before row 6: both STOP, the row differs)", 5, 3,
            st=G(picture_sound_usual_apart_from_tearing="no", sota_tearing="less"), fkw={"sota": {"fo": {"late": (100, 1)}}}, oracle={})
    sitting("row 1 before row 2: a hard failure (fmis) with firmware_same: no -> STOP, row 1", 1, 3, st=G(firmware_same="no"), fkw={"wb13": {"fo": {"fmis": (40, 2)}}}, oracle={})
    sitting("row 6: an instrument failure (F2: Delta late 1) with tearing less -> STOP (row 6 before row 7)", 6, 3, st=G(sota_tearing="less"), fkw={"sota": {"fo": {"late": (100, 1)}}}, oracle={})
    sitting("row 6: F6 mix above 0 with tearing less -> STOP", 6, 3, st=G(wb13_tearing="less"), fkw={"wb13": {"fo": {"mix": (50, 2)}}}, oracle={})
    sitting("row 6 (C-B6): the board Oracle FAIL on time (2,999 fields) with tearing less -> STOP", 6, 3, st=G(sota_tearing="less"), oracle={1: {"n": 2999}}, want_canon=["oracle=FAIL"])
    sitting("row 7: tearing less, stutter also seen, tier 2 also -> PARTIAL (row 7 before rows 8, 9)", 7, 4, st=G(capricorn_tearing="less", stutter_or_flashing_seen="yes"),
            S_over={"sota": {t: W(ratio=98) for t in range(5, 185, 5)}}, F_over={"sota": {t: W(ratio=98) for t in range(5, 265, 5)}}, oracle={})
    sitting("C-B1 row 8: R0543's tier 2 (S 98, F 98: the effect short) with tearing gone and stutter -> PARTIAL (row 8 before row 9)", 8, 4, st=G(stutter_or_flashing_seen="yes"),
            S_over={"sota": {t: W(ratio=98) for t in range(5, 185, 5)}}, F_over={"sota": {t: W(ratio=98) for t in range(5, 265, 5)}}, oracle={}, want_canon=["tier=2"])
    sitting("C-B1 row 8: hage_ms above 2 s after t = 30 (the throttle reading undetermined) -> PARTIAL", 8, 4, st=G(), fkw={"capricorn": {"fo": {"hage_ms": (120, 2001)}}}, oracle={},
            want_canon=["hage_und=1"])
    sitting("row 8: hage_ms exactly 2,000 is inside the bound -> PASS", 10, 0, st=G(), fkw={"capricorn": {"fo": {"hage_ms": (120, 2000)}}}, oracle={})
    sitting("row 8: an instrument failure (F3: fsync 0 until t = 65) with tearing gone -> PARTIAL", 8, 4, st=G(), fkw={"wb13": {"fo": {"fsync": (0, lambda t, v: 0 if t <= 60 else 1)}}}, oracle={})
    sitting("C-B6 row 8: the board Oracle FAIL on time with tearing gone -> PARTIAL (an instrument failure, not row 1)", 8, 4, st=G(), oracle={2: {"n": 2999}})
    sitting("row 8: n(H) < 5 on a title (undetermined) -> PARTIAL", 8, 4, st=G(), S_over={"wb13": {t: W(ratio=(90 if t <= 40 else 100)) for t in range(5, 205, 5)}}, oracle={},
            want_canon=["undetermined=1"])
    sitting("row 8: F1 fstall above 0 with tearing gone -> PARTIAL", 8, 4, st=G(), fkw={"sota": {"fo": {"fstall": (90, 1)}}}, oracle={})
    sitting("row 8: F1 flip: refused (the grant refused) with tearing gone -> PARTIAL", 8, 4, st=G(), fkw={"capricorn": {"refused_at": 0}}, oracle={})
    sitting("row 9: stutter or flashing seen (the finale's flash), everything else clean -> PARTIAL", 9, 4, st=G(stutter_or_flashing_seen="yes"), oracle={})
    sitting("row 9 with lag_noticed: yes -> still PARTIAL (lag printed beside, changes nothing outside row 10)", 9, 4, st=G(stutter_or_flashing_seen="yes", lag_noticed="yes"), oracle={})
    # ---- C-B1: F4 is recorded, not judged (A-Q4 (b)); G and g_sota_tearing change no outcome
    sitting("C-B1 F4 recorded, not judged (A-Q4 (b)): fdrop and frep climbing by 100 a window change no outcome -> PASS", 10, 0, st=G(),
            fkw={"sota": {"fo": {"fdrop": (30, lambda t, v: 20 * t), "frep": (30, lambda t, v: 20 * t)}}}, oracle={})
    sitting("C-B1: the optional G capture (mix 54) and g_sota_tearing: worse change no outcome -> PASS", 10, 0, st=G(g_sota_tearing="worse"), g={"fo": {"mix": (60, 54)}}, oracle={})
    sitting("without the H boots (no --oracle) there is no outcome: INVALID, the two boots to make (D12.5: the Oracle boots are not negotiable)", "-", 1, st=G(), oracle=None,
            want_canon=["oracle=none"])
    # ---- the grammar checkers on (R0543's two, unedited, and the flip grammar): picocom's own text and a cut tail are set aside
    sitting("the grammars on (R0543's two checkers and check_flip_log_grammar.sh), picocom's text and a cut tail on every F capture -> PASS", 10, 0, st=G(), oracle={},
            grammar=True, fkw={tk: {"picocom": True, "cut_tail": True} for tk in ("sota", "capricorn", "wb13")})
    sitting("the grammars on: a byte lost inside one flip block (fskp=) -> the flip grammar rejects it: INVALID, the boot repeated", "-", 1, st=G(), oracle={},
            grammar=True, damage_flip="capricorn")
    # ---- the statement's form (C-B3: the firmware rule is the key's presence)
    for nm, txt in (("firmware_same missing", G(firmware_same=None)), ("a tearing word outside the keys ('a bit')", G(sota_tearing="a bit")), ("stutter 'maybe'", G(stutter_or_flashing_seen="maybe"))):
        p = os.path.join(tmp, "bad_statement.txt")
        open(p, "w").write(txt)
        try:
            read_statement(p)
            case("C-B3 statement: %s is refused (the session asks him; never maps)" % nm, False, "accepted")
        except Usage:
            case("C-B3 statement: %s is refused (the session asks him; never maps)" % nm, True)
        except Exception as e:                    # a crash is not a refusal (mutate_flip_rules.sh: a kill must be a failed case)
            case("C-B3 statement: %s is refused (the session asks him; never maps)" % nm, False, "crashed: %r" % e)
    # ---- the machine check (SPEC 12.4)
    decl = ["src/hal/rpi4/main.c", "src/hal/rpi4/am_fb_rpi4.c"]
    case("machine check: an empty machine diff and declared src/hal files hold", machine_check([], ["src/hal/rpi4/main.c"], decl) == [])
    case("machine check: a changed src/machine file is refused", machine_check(["src/machine/am_bus.c"], [], decl) != [])
    case("machine check: a src/hal file outside the list is refused", machine_check([], ["src/hal/rpi4/uart0.c"], decl) != [])
    # ---- the rows are ten, ordered 1..10
    case("the ten ordered rows of D12.4 are a list, numbered 1..10 in order", [r[0] for r in ROWS] == list(range(1, 11)))
    shutil.rmtree(tmp, ignore_errors=True)
    print("flip_sitting_rule --selftest: %d case(s), %d failed%s" % (n[0], len(fails), "" if not fails else ": " + "; ".join(fails[:5])))
    return 1 if fails else 0


def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    o = {"statement": None, "oracle": None, "h_id": None, "g": None, "repeated": [], "commit": None, "images": None, "speedup": False, "firmware": None, "grammar": True}
    paths, i = [], 0
    try:
        while i < len(argv):
            a = argv[i]
            if a == "--oracle":
                o["oracle"] = argv[i + 1:i + 7]
                if len(o["oracle"]) != 6:
                    raise Usage("--oracle takes six files")
                i += 7
            elif a in ("--statement", "--h-id", "--g", "--commit", "--images", "--firmware-note"):
                o[{"--statement": "statement", "--h-id": "h_id", "--g": "g", "--commit": "commit", "--images": "images", "--firmware-note": "firmware"}[a]] = argv[i + 1]
                i += 2
            elif a == "--repeated":
                o["repeated"].append(argv[i + 1])
                i += 2
            elif a == "--speedup":
                o["speedup"] = True
                i += 1
            elif a == "--no-grammar":
                o["grammar"] = False
                i += 1
            else:
                paths.append(a)
                i += 1
        if len(paths) != 6 or not all(os.path.isfile(p) for p in paths):
            raise Usage("six benchmark captures are required")
        if o["oracle"] and not o["h_id"]:
            raise Usage("--oracle needs --h-id COMMIT (the H images' build identity)")
        st = read_statement(o["statement"]) if o["statement"] else None
        rc, _ = evaluate(paths, statement=st, oracle=o["oracle"], h_id=o["h_id"], g=o["g"], repeated=tuple(o["repeated"]), commit=o["commit"], images=o["images"],
                         speedup=o["speedup"], firmware=o["firmware"], grammar=o["grammar"])
        return rc
    except (Usage, IndexError) as e:
        print(__doc__.split("It IMPORTS")[0].strip())
        print("usage error: %s" % e)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
