#!/usr/bin/env python3
"""R0551 (ADR-0037 Amendment A1, RATIFIED 2026-11-02; specs/scroll_delayed_load.md section 8.2) THE READING OF THE SCROLL SITTING ("Parte R"), the rule declared
BEFORE any capture. The sitting is Francesco's alone; this script only reads what he brings back. Written at Gate 4 (host part) on synthetic captures only: no board
capture exists, and none was invented as real.

    python3 -I -B scroll_sitting_reading.py [options] --r1 CAP --r2 CAP --r3 CAP --r4 CAP --r4-cmp CMP --r4-gram GRAM --r5 CAP --r5-cmp CMP --r5-gram GRAM --id COMMIT
        --r1 --r2 --r3       the three F captures (image r0551-bench-f): State of the Art (stop t=260), Capricorn One (250), Workbench 1.3 (200)
        --r4, --r5           the two H captures (image r0551-bench-h): Capricorn One (t=205 and at least 4,700 [BH] lines), Workbench 1.3 (3,100 [BH] lines or t=205)
        --rN-cmp FILE        the output of `bash tools/board_compare_exit.sh CAPN ROM ADF` (its last line is `EXIT n`, written by the tool)
        --rN-gram FILE       the output of tests/check_cores_log_grammar.sh on the raw capture
        --id COMMIT          the exporter's id (`refexport_new --version`: `refexport id=<commit>`), which the H banners must carry (required when an H capture is given)
        --statement FILE     statement.txt (section 8.3's fixed keys); absent or a key missing: row 2, "not a pass" (silence is not consent)
        --repeated R1,R4     the captures given are the REPEAT of an invalid boot of that number; invalid again = STOP (the rule: a second invalid capture is a STOP)
        --no-grammar         do not run R0543's two old grammar checkers and R0546's flip grammar on R1-R3 (the self-test does not, on its synthetic text)
    python3 -I -B scroll_sitting_reading.py --selftest
                             every row, the validity cases and the Oracle cases on synthetic captures, each through the Perl second reader
                             (scroll_sitting_reading_2.sh), which must print the same canonical line

It IMPORTS by path, without editing it, R0543's capture reader (default_flip_rule.py: R0542's picocom strip and cut-tail rule, the banner, the status lines, the two
old grammar checkers). It READS WORDS, NOT PROSE: a value outside a key's words raises a usage error (exit 2) and the session asks which word he means; it never maps
his prose to a key (R0546 11.5). An optional key `capricorn_dash_p2: gone|there` (section 8.4 (v), the joint visit) is validated and reported, and does not change the
outcome of this part (interpretation (k)).

VALID CAPTURES (a failed one is INVALID: the boot is repeated once; invalid again, given with --repeated, is a STOP): R1-R3 complete to the stop, every field the rule
reads on every status line (throttled, ratio, the flip block), no duplicate t, banner r0551-bench-f with flip-core=on flip-cut=on, no research token, no `cores:` block,
the title's diskette; R4-R5 complete (R4: last status t >= 205; R5: 3,100 [BH] lines or t >= 205), exactly one banner r0551-bench-h with smp-cores=on and
`board-hash=on id=<COMMIT>` (no -dirty), no research token, the title's diskette, and a comparison output.

THE ROWS (ordered; the first that applies decides; section 8.2):
 1 STOP        any FATAL or WARNING line (R1-R5); on R1-R3: throttled other than 0x00000000, ' flip: refused', ' flip: torn', the last status line's fmis, fskip, late,
               early, mix, fancbad or fstall not 0, ratio below 100 on a status line after t=30
 2 NOT A PASS  no statement, or a key missing
 3 FAIL / NOT READ  the board Oracle on R4 and R5: any field not equal, or an EXIT other than 0 -> FAIL; R4's compared range not holding fields 3,673-4,689
               (PASS over fewer than 4,690 fields) -> NOT READ (a FAIL outranks NOT READ)
 4 FAIL / PARTIAL  capricorn_dash: there -> FAIL; changed -> PARTIAL
 5 STOP        tearing not 'gone' on any of the three (the worst decides)
 6 STOP        picture_sound_usual: no, capricorn_otherwise_as_usual / sota_as_usual / wb13_as_usual: no, stutter_or_flashing_seen: yes, firmware_same: no
 7 PASS        otherwise; with lag_noticed: yes it is 'PASS, REOPENED' (waits for his word)
Exit codes: 0 PASS, 5 PASS REOPENED, 3 STOP, 4 PARTIAL, 8 FAIL, 6 NOT READ, 7 NOT A PASS, 1 INVALID (a boot to repeat; no row is read), 2 usage.
The last line printed is the canonical line the second reader prints too.
"""
import atexit
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
SECOND = os.path.join(HERE, "scroll_sitting_reading_2.sh")
FLIP_GRAMMAR = os.path.join(ROOT, "tests/check_flip_log_grammar.sh")


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


r43 = _load("r0543_rule", os.path.join(ROOT, "releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py"))

F_NAME, H_NAME = "r0551-bench-f", "r0551-bench-h"
# number -> (title key, stop t, arm)
BOOTS = {1: ("sota", 260, "F"), 2: ("capricorn", 250, "F"), 3: ("wb13", 200, "F"), 4: ("capricorn", 205, "H"), 5: ("wb13", 205, "H")}
WARM = 30
RATIO_MIN = 100
BH_MIN = {4: 4700, 5: 3100}          # the sheet's minimum [BH] lines (R4: so that the compared range reaches the corrected fields)
MIN_FIELDS = 3000                    # R0544's floor for a board Oracle PASS
RANGE_END = 4689                     # R4's compared range must include fields 3,673-4,689
MAX_U = 2
RESEARCH = ("cores-k=on", "cores-fw=on", "smp-bar=on", "smp-fault-test=on", "line-profile=on")
BLOCK_ZERO = ("fmis", "fskip", "late", "early", "mix", "fancbad", "fstall")
STATUS_FIELDS = ("throttled", "ratio")
TEAR = ["gone", "less", "as-before", "worse"]
YN = ("yes", "no")
ENUM = {"capricorn_dash": ("gone", "there", "changed"), "capricorn_otherwise_as_usual": YN, "sota_as_usual": YN, "wb13_as_usual": YN,
        "sota_tearing": TEAR, "capricorn_tearing": TEAR, "wb13_tearing": TEAR,
        "picture_sound_usual": YN, "stutter_or_flashing_seen": YN, "lag_noticed": YN, "firmware_same": YN}
OPTIONAL = {"capricorn_dash_p2": ("gone", "there")}
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")


class Usage(Exception):
    pass


# ---------------------------------------------------------------------------------------------------------------- the statement
def read_statement(path):
    """-> (dict of the keys present, missing keys). A value outside a key's words raises Usage: the session asks which word he means."""
    d = {}
    for l in open(path, encoding="utf-8", errors="replace").read().replace("\r", "").split("\n"):
        if not l.strip() or l.lstrip().startswith("#"):
            continue
        m = re.match(r"^\s*([a-z_0-9]+)\s*:\s*(.*?)\s*$", l)
        if not m:
            raise Usage("statement.txt: a line that is not 'key: value': %r" % l[:60])
        d[m.group(1)] = m.group(2)
    for k, words in list(ENUM.items()) + list(OPTIONAL.items()):
        if k in d and d[k] not in words:
            raise Usage("statement.txt: %s is %r, not one of %s - ask him which word he means, never map" % (k, d[k], "/".join(words)))
    return d, [k for k in ENUM if k not in d]


# ---------------------------------------------------------------------------------------------------------------- one capture
def flip_block(line):
    m = re.search(r" flip: on (.*?)(?: aw: |$)", line)
    return m.group(1) if m else None


def first_int(block, key):
    m = re.search(r"(?:^| )" + key + r"=(\d+)(?: |$)", block or "")
    return int(m.group(1)) if m else None


def read_text(path):
    return open(path, "rb").read().decode("utf-8", errors="replace").replace("\r", "").replace("\0", "")


def inspect(num, o):
    """-> (facts dict, invalid list, hard list); every code is 'R<n>:<what>'"""
    title, stop, arm = BOOTS[num]
    tag = "R%d" % num
    inv, hard = [], []
    path = o["paths"].get(num)
    if path is None or not os.path.exists(path):
        return None, [tag + ":missing"], hard
    cap = r43.load(path)
    f = {"cap": cap, "name": cap["name"], "title": title, "arm": arm}
    if cap["warn"]:
        hard.append(tag + ":warning")
    if cap["fatal"]:
        hard.append(tag + ":fatal")
    want = F_NAME if arm == "F" else H_NAME
    if cap["name"] != want:
        inv.append(tag + ":name")
    if r43.title_of(cap["disk"]) != title:
        inv.append(tag + ":disk")
    if cap["t_dups"]:
        inv.append(tag + ":dup")
    st = cap["status"]
    tmax = max([t for t, _ in st], default=-1)
    f["tmax"] = tmax
    if arm == "F":
        if cap["cores_block"] or [t for t in cap["toks"] if t in RESEARCH or t.startswith("cores-depth=")]:
            inv.append(tag + ":research")
        if not ("flip-core=on" in cap["toks"] and "flip-cut=on" in cap["toks"]):
            inv.append(tag + ":flags")
        if not st or tmax < stop:
            inv.append(tag + ":early")
        for t, l in st:
            bad = [k for k in STATUS_FIELDS if r43.fld(l, k) is None]
            if flip_block(l) is None and " flip: refused" not in l and " flip: torn" not in l:
                bad.append("flip")
            if bad:
                inv.append(tag + ":fields")
                break
        for t, l in st:
            thr = re.search(r"throttled=0x([0-9a-fA-F]+)", l)
            if thr and int(thr.group(1), 16) != 0:
                hard.append(tag + ":throttled")
                break
        if any(" flip: refused" in l for _, l in st):
            hard.append(tag + ":refused")
        if any(" flip: torn" in l for _, l in st):
            hard.append(tag + ":torn")
        if any(t > WARM and r43.fld(l, "ratio") is not None and (r43.num(l, "ratio") or 0) < RATIO_MIN for t, l in st):
            hard.append(tag + ":ratio")
        blk = flip_block(st[-1][1]) if st else None
        if blk is not None:
            for k in BLOCK_ZERO:
                v = first_int(blk, k)
                if v is None:
                    inv.append(tag + ":fields")
                elif v != 0:
                    hard.append(tag + ":" + k)
        if o["grammar"] and not [c for c in inv if c.startswith(tag + ":")]:
            msgs = r43.run_grammar(cap)
            fd, p = tempfile.mkstemp(prefix="r0551_fg.")
            os.close(fd)
            try:
                open(p, "w", encoding="utf-8").write(cap["body"])
                r = subprocess.run(["bash", FLIP_GRAMMAR, p], capture_output=True, text=True)
                if r.returncode != 0:
                    msgs.append("check_flip_log_grammar.sh")
            finally:
                os.remove(p)
            if msgs:
                inv.append(tag + ":grammar")
    else:
        txt = read_text(path)
        L = txt.split("\n")
        banners = [m for m in (BANNER.match(l) for l in L) if m]
        if len(banners) != 1:
            inv.append(tag + ":banners")
        if banners:
            cfg = banners[0].group(2)
            toks = cfg.split()
            if "smp-cores=on" not in toks:
                inv.append(tag + ":smpcores")
            mi = re.search(r"(?:^| )board-hash=on id=(\S+)", cfg)
            if not mi or mi.group(1) != o["id"]:
                inv.append(tag + ":id")
            if [t for t in toks if t in RESEARCH or t.startswith("cores-depth=")]:
                inv.append(tag + ":research")
        f["bh"] = sum(1 for l in L if l.startswith("[BH] "))
        done = tmax >= 205 if num == 4 else (f["bh"] >= BH_MIN[5] or tmax >= 205)
        if not done:
            inv.append(tag + ":early")
        cp = o["cmp"].get(num)
        if cp is None or not os.path.exists(cp):
            inv.append(tag + ":nocmp")
        gp = o["gram"].get(num)
        if gp is None or not os.path.exists(gp):
            inv.append(tag + ":nogram")
    return f, sorted(set(inv)), sorted(set(hard))


def oracle_class(num, o):
    """the board Oracle of one H boot -> (FAIL | NOT READ | PASS, reason)"""
    out = read_text(o["cmp"][num])
    m = re.search(r"^EXIT ([0-9]+)\s*$", out, re.M)
    if not m:
        return "FAIL", "no EXIT line (the tool writes it; a hand-made line is not read)"
    ex = int(m.group(1))
    if ex != 0:
        return "FAIL", "comparison EXIT %d" % ex
    m = re.search(r"^PASS over ([0-9]+) fields", out, re.M)
    n = int(m.group(1)) if m else None
    if n is None or n < MIN_FIELDS:
        return "FAIL", "PASS over %s fields (at least %d)" % (n, MIN_FIELDS)
    m = re.search(r"^BF: ([0-9]+) lines equal, ([0-9]+) not compared$", out, re.M)
    if not m:
        return "FAIL", "no 'BF: k lines equal, u not compared' line"
    k, u = int(m.group(1)), int(m.group(2))
    if k < 1 or u > MAX_U:
        return "FAIL", "BF: %d equal, %d not compared" % (k, u)
    fl = [l for l in read_text(o["gram"][num]).split("\n") if "[FAIL]" in l]
    note = re.search(r"^cut tail \(power-off\), not compared: [0-9]+ bytes, first characters '(.*)'$", out, re.M)
    if fl:
        qm = re.search(r"a \[BF\] line not in the grammar: '(.*)'$", fl[0]) if len(fl) == 1 else None
        if not (qm and note and note.group(1) and qm.group(1).startswith(note.group(1))):
            return "FAIL", "the grammar output holds [FAIL] line(s) not set aside by a cut tail"
    if num == 4 and n <= RANGE_END:
        return "NOT READ", "R4 compared %d fields: fields 3,673-4,689 are not all in the range" % n
    return "PASS", "PASS over %d fields" % n


# ---------------------------------------------------------------------------------------------------------------- the rows (ordered; mutate_scroll_reading.sh reorders them)
ROWS = [
    (1, "hard stop", lambda f: "STOP", lambda f: bool(f["hard"])),
    (2, "no statement", lambda f: "NOT A PASS", lambda f: f["nost"] or bool(f["missing"])),
    (3, "board Oracle", lambda f: "FAIL" if "FAIL" in f["oracle"].values() else "NOT READ", lambda f: any(c != "PASS" for c in f["oracle"].values())),
    (4, "the dash", lambda f: "FAIL" if f["st"].get("capricorn_dash") == "there" else "PARTIAL", lambda f: f["st"].get("capricorn_dash") in ("there", "changed")),
    (5, "tearing not gone", lambda f: "STOP", lambda f: f["worst"] != "gone"),
    (6, "picture, sound, stutter or firmware", lambda f: "STOP",
     lambda f: f["st"].get("picture_sound_usual") == "no" or f["st"].get("capricorn_otherwise_as_usual") == "no" or f["st"].get("sota_as_usual") == "no"
     or f["st"].get("wb13_as_usual") == "no" or f["st"].get("stutter_or_flashing_seen") == "yes" or f["st"].get("firmware_same") == "no"),
    (7, "otherwise", lambda f: "PASS, REOPENED" if f["st"].get("lag_noticed") == "yes" else "PASS", lambda f: True),
]
EXIT = {"PASS": 0, "PASS, REOPENED": 5, "STOP": 3, "PARTIAL": 4, "FAIL": 8, "NOT READ": 6, "NOT A PASS": 7, "INVALID": 1}


def evaluate(o, out=print):
    """-> (outcome, row, canonical line)"""
    facts, inv, hard = {}, [], []
    for n in range(1, 6):
        f, i, h = inspect(n, o)
        facts[n] = f
        if i and ("R%d" % n) in o["repeated"]:
            hard.append("R%d:invalid-again" % n)
        else:
            inv += i
        hard += h
    for n in range(1, 6):
        out("  R%d: %s" % (n, "no capture" if facts[n] is None else "%s, %s, last t=%s" % (facts[n]["name"], facts[n]["title"], facts[n]["tmax"] if facts[n]["tmax"] >= 0 else "-")))
    hard, inv = sorted(set(hard)), sorted(set(inv))
    st, missing, worst = None, [], "gone"
    if o["statement"] is not None:
        st, missing = read_statement(o["statement"])
        if not missing:
            worst = max((st[k] for k in ("sota_tearing", "capricorn_tearing", "wb13_tearing")), key=TEAR.index)
    oracle = {}
    for n in (4, 5):
        if facts[n] is not None and not [c for c in inv if c.startswith("R%d:" % n)] and not [c for c in hard if c.startswith("R%d:" % n)]:
            oracle[n], why = oracle_class(n, o)
            out("  Oracle R%d: %s (%s)" % (n, oracle[n], why))
    if hard:
        row, outcome = 1, "STOP"
        for r in hard:
            out("  HARD: " + r)
    elif inv:
        row, outcome = 0, "INVALID"
        for r in inv:
            out("  INVALID: %s (the boot is repeated once)" % r)
    else:
        row, outcome = 7, "PASS"
        f = {"hard": hard, "st": st if st is not None else {}, "nost": st is None, "missing": missing, "worst": worst, "oracle": oracle}
        for n, name, oc, pred in ROWS:
            if pred(f):
                row, outcome = n, oc(f)
                out("  row %d (%s) applies: %s" % (n, name, outcome))
                break
    if st is not None and "capricorn_dash_p2" in st:
        out("  joint visit: capricorn_dash_p2 = %s on the integrated image (reported; not part of this part's outcome)%s" % (
            st["capricorn_dash_p2"], "" if st["capricorn_dash_p2"] == "gone" else " - FINDING: the integration is not neutral, return to Francesco"))
    orc = ",".join("R%d:%s" % (n, oracle[n].replace(" ", "_")) for n in sorted(oracle)) or "-"
    canon = "canonical: row=%d outcome=%s exit=%d oracle=%s invalid=%s hard=%s" % (
        row, outcome.replace(" ", "_").replace(",", ""), EXIT[outcome], orc, ",".join(inv) or "-", ",".join(hard) or "-")
    return outcome, row, canon


# ---------------------------------------------------------------------------------------------------------------- synthetic captures (self-test)
DISK = {"sota": "State of the Art (Spaceballs).adf", "capricorn": "Capricorn One (Cydonia).adf", "wb13": "Wb13_1.adf"}
BLOCK = (" flip: on n=%d cut=1 mode=O2 phi=0 m=1000 fl=%d fp=%d cdrop=0 fdrop=3 frep=4 fskip=%d fmis=%d fage=900/1800 fph=100/9800/19500 fskew=1/2/5/9 "
         "frt=150/180/240/260 hrt=300/450 hfail=0 fL=19000 fanc=3 fsync=1 fancbad=%d fstall=%d late=%d early=%d mix=%d hage_ms=400 fstkhw=688")
COMMIT = "abc1234def56"


def synth_f(num, stop=None, name=None, thr_at=None, ratio_at=None, ctr=None, extra_line=None, disk=None, drop_field=None, banner_extra="", flags=True,
            torn_at=None, refused=False, cut_tail=False):
    title, st, arm = BOOTS[num]
    stop = st if stop is None else stop
    b = "=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on%s%s disk=%s] ===" % (
        name or F_NAME, " flip-core=on flip-cut=on" if flags else "", banner_extra, disk or DISK[title])
    L = [b, "=== Aminds R0374 - Target Configuration ===", "[R0546] flip core: grant ok (virt_h=3072)", "[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)",
         "[R0546] flip core: anchored period_us=19994 r12=12345"]
    ctr = ctr or {}
    for t in range(5, stop + 1, 5):
        thx = 0x50005 if t == thr_at else 0
        ratio = 99 if t == ratio_at else 100
        last = t == stop
        if refused:
            blk = " flip: refused"
        elif t == torn_at:
            blk = " flip: torn"
        else:
            blk = BLOCK % (5, t * 10, t * 10, ctr.get("fskip", 0) if last else 0, ctr.get("fmis", 0) if last else 0, ctr.get("fancbad", 0) if last else 0,
                           ctr.get("fstall", 0) if last else 0, ctr.get("late", 0) if last else 0, ctr.get("early", 0) if last else 0, ctr.get("mix", 0) if last else 0)
        line = ("[R0449 KS] t=%ds frame=%d ratio=%d smp=3/3 wk=%d/2/1 fifo_empty_drains=0 max_drain_gap_us=9894%s aw: fields=250 kbd_present=true kbd_bad_sync=0 kbd_bad_frame=0 "
                "kbd_seq_gaps=0 uart_rx_overruns=0 in_refused=0 kbd_packets=%d tx_stalls=0 throttled=0x%08x temp_mC=40000") % (t, t * 50, ratio, 12000 * (t // 5), blk, t * 3, thx)
        if drop_field and t == 40:
            line = line.replace(" " + drop_field + "=", " x" + drop_field + "=", 1)
        L.append(line)
    if extra_line:
        L.append(extra_line)
    txt = "\n".join(L) + "\n"
    if cut_tail:
        txt += "[R0449 KS] t=999s frame=1 pc=$000"
    return txt


def synth_h(num, d, tag, nbh=None, ident=COMMIT, name=H_NAME, tmax=None, disk=None, extra=(), n=None, k=3155, u=1, exitc=0, bf=True, noexit=False, banner_extra="",
            smp=True, two_banners=False, tail="", gram_fail=None, cut_note=True, no_cmp=False):
    """-> (capture path, cmp path, gram path)"""
    title, stop, arm = BOOTS[num]
    nbh = (5200 if num == 4 else 3120) if nbh is None else nbh
    tmax = stop if tmax is None else tmax
    n = (5190 if num == 4 else 3118) if n is None else n
    cfg = "layout=default kickstart=yes music=on stages=off smp=on%s%s disk=%s board-hash=on id=%s" % (" smp-cores=on" if smp else "", banner_extra, disk or DISK[title], ident)
    L = ["=== Aminds IMAGE: %s [%s] ===" % (name, cfg)]
    if two_banners:
        L.append(L[0])
    L += ["[BOOT] 3 tables", "[BOOT] 4 MMU"]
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
    if bf:
        c.append("BF: %d lines equal, %d not compared" % (k, u))
    if exitc == 0:
        c.append("PASS over %d fields (script 0 events, host %d fields)" % (n, n + 2))
    elif exitc == 1:
        c.append("FAIL at field 4001: board c1 host c2")
    elif exitc == 2:
        c.append("REFUSED: build id differs")
    elif exitc == 3:
        c.append("DAMAGED at [BF] 17: its check x - [BF] 0..16 valid")
        c.append("PASS over %d fields (script 0 events, host %d fields)" % (n, n + 2))       # the tool prints the verdict over the fields before the damage
    if not noexit:
        c.append("EXIT %d" % exitc)
    cmp_ = os.path.join(d, tag + ".cmp")
    if not no_cmp:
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


STMT_OK = {"capricorn_dash": "gone", "capricorn_otherwise_as_usual": "yes", "sota_as_usual": "yes", "wb13_as_usual": "yes", "sota_tearing": "gone", "capricorn_tearing": "gone",
           "wb13_tearing": "gone", "picture_sound_usual": "yes", "stutter_or_flashing_seen": "no", "lag_noticed": "no", "firmware_same": "yes", "note": "va bene"}


def stmt_text(**kw):
    d = dict(STMT_OK)
    d.update(kw)
    return "".join("%s: %s\n" % (k, v) for k, v in d.items() if v is not None)


def second_reader(argv):
    if not os.path.exists(SECOND):
        return None
    r = subprocess.run(["bash", SECOND] + argv, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def parse_args(argv):
    o = {"paths": {}, "cmp": {}, "gram": {}, "statement": None, "repeated": set(), "id": None, "grammar": True}
    i = 0
    while i < len(argv):
        a = argv[i]
        m = re.fullmatch(r"--r([1-5])(-cmp|-gram)?", a)
        if m:
            key = {None: "paths", "-cmp": "cmp", "-gram": "gram"}[m.group(2)]
            o[key][int(m.group(1))] = argv[i + 1]
            i += 2
        elif a == "--statement":
            o["statement"] = argv[i + 1]; i += 2
        elif a == "--repeated":
            o["repeated"] = set(x.strip() for x in argv[i + 1].split(",") if x.strip()); i += 2
        elif a == "--id":
            o["id"] = argv[i + 1]; i += 2
        elif a == "--no-grammar":
            o["grammar"] = False; i += 1
        else:
            raise Usage("unknown argument %r" % a)
    for r in o["repeated"]:
        if not re.fullmatch(r"R[1-5]", r):
            raise Usage("--repeated: %r is not R1..R5" % r)
    if (4 in o["paths"] or 5 in o["paths"]) and not o["id"]:
        raise Usage("--id COMMIT is required with an H capture")
    return o


def selftest():
    failfast = os.environ.get("SSR_FAILFAST") == "1"
    n_ok, n_bad = 0, 0
    td = tempfile.mkdtemp(prefix="r0551_ssr.")
    atexit.register(shutil.rmtree, td, True)
    cnt = [0]

    def write(text):
        cnt[0] += 1
        p = os.path.join(td, "c%d.log" % cnt[0])
        open(p, "w", encoding="utf-8").write(text)
        return p

    def fail_now(name):
        if failfast:
            print("[FAIL] fail-fast: %s" % name)
            sys.exit(1)

    def case(name, caps, want_outcome, want_row, statement=STMT_OK, st_kw=None, repeated=(), raw_statement=None, want_orc=None, ident=COMMIT):
        """caps: {1..3: text, 4..5: (cap, cmp, gram) tuples}"""
        nonlocal n_ok, n_bad
        o = {"paths": {}, "cmp": {}, "gram": {}, "statement": None, "repeated": set(repeated), "id": ident, "grammar": False}
        for n, c in caps.items():
            if n <= 3:
                o["paths"][n] = write(c)
            else:
                o["paths"][n], cm, gm = c
                o["cmp"][n], o["gram"][n] = cm, gm
        if raw_statement is not None:
            o["statement"] = write(raw_statement)
        elif statement is not None:
            o["statement"] = write(stmt_text(**(st_kw or {})))
        lines = []
        try:
            outcome, row, canon = evaluate(o, out=lines.append)
        except Usage as e:
            outcome, row, canon = "USAGE", 0, "canonical: usage"
            lines.append(str(e))
        argv = []
        for n in sorted(o["paths"]):
            argv += ["--r%d" % n, o["paths"][n]]
            if n >= 4:
                argv += ["--r%d-cmp" % n, o["cmp"][n], "--r%d-gram" % n, o["gram"][n]]
        if o["statement"]:
            argv += ["--statement", o["statement"]]
        if repeated:
            argv += ["--repeated", ",".join(sorted(repeated))]
        argv += ["--id", ident, "--no-grammar"]
        s2 = second_reader(argv)
        ok = outcome == want_outcome and row == want_row and (want_orc is None or ("oracle=" + want_orc) in canon)
        why = "" if ok else " (got %s row %d; want %s row %d)" % (outcome, row, want_outcome, want_row)
        if s2 is None:
            ok, why = False, " (second reader missing)"
        else:
            c2 = next((l for l in s2[1].splitlines() if l.startswith("canonical:")), None)
            if outcome != "USAGE" and c2 != canon:
                ok, why = False, why + " (second reader differs: %r vs %r)" % (c2, canon)
            if outcome == "USAGE" and s2[0] != 2:
                ok, why = False, why + " (second reader did not refuse: exit %d)" % s2[0]
            if outcome != "USAGE" and s2[0] != EXIT.get(outcome, -1):
                ok, why = False, why + " (second reader exit %d)" % s2[0]
        print("  [%s] %s -> %s%s%s" % ("PASS" if ok else "FAIL", name, outcome, " row %d" % row if row else "", why))
        if ok:
            n_ok += 1
        else:
            n_bad += 1
            fail_now(name)

    def good(**ov):
        c = {1: synth_f(1), 2: synth_f(2), 3: synth_f(3), 4: synth_h(4, td, "h4_%d" % cnt[0]), 5: synth_h(5, td, "h5_%d" % cnt[0])}
        cnt[0] += 1
        for k, v in ov.items():
            c[int(k[1:])] = v
        return c

    def h(num, **kw):
        cnt[0] += 1
        return synth_h(num, td, "x%d_%d" % (num, cnt[0]), **kw)

    case("all clean, every key as designed", good(), "PASS", 7, want_orc="R4:PASS,R5:PASS")
    case("lag_noticed: yes beside it", good(), "PASS, REOPENED", 7, st_kw={"lag_noticed": "yes"})
    case("the statement's note is free text", good(), "PASS", 7, st_kw={"note": "a: b c"})
    case("a capture ending in a cut tail still reads", good(R3=synth_f(3, cut_tail=True)), "PASS", 7)
    case("the joint key capricorn_dash_p2: gone is reported, outcome unchanged", good(), "PASS", 7, st_kw={"capricorn_dash_p2": "gone"})
    case("the joint key capricorn_dash_p2: there does not change this part's outcome", good(), "PASS", 7, st_kw={"capricorn_dash_p2": "there"})
    # row 1
    case("row 1: a FATAL line on R2", good(R2=synth_f(2, extra_line="FATAL cores-stall x")), "STOP", 1)
    case("row 1: a WARNING line on R1", good(R1=synth_f(1, extra_line="WARNING flip-mbox: x")), "STOP", 1)
    case("row 1: a WARNING line on an H capture (R4)", good(R4=h(4, extra=("WARNING x",))), "STOP", 1)
    case("row 1: a FATAL line on an H capture (R5)", good(R5=h(5, extra=("FATAL x",))), "STOP", 1)
    case("row 1: throttled on R1", good(R1=synth_f(1, thr_at=100)), "STOP", 1)
    case("row 1: flip: refused on R3", good(R3=synth_f(3, refused=True)), "STOP", 1)
    case("row 1: flip: torn on R2", good(R2=synth_f(2, torn_at=120)), "STOP", 1)
    for k in ("fmis", "fskip", "late", "early", "mix", "fancbad", "fstall"):     # literal: a mutant of BLOCK_ZERO must not shrink the cases
        case("row 1: %s on the last line of R1" % k, good(R1=synth_f(1, ctr={k: 1})), "STOP", 1)
    case("row 1: ratio 99 after t=30 on R1", good(R1=synth_f(1, ratio_at=40)), "STOP", 1)
    case("row 1: ratio 99 at t=30 itself is not after t=30", good(R1=synth_f(1, ratio_at=30)), "PASS", 7)
    case("row 1: ratio 99 at t=35 is after t=30", good(R2=synth_f(2, ratio_at=35)), "STOP", 1)
    case("row 1: a repeated boot invalid again", good(R3=synth_f(3, name="r0551-bench-g")), "STOP", 1, repeated=("R3",))
    case("row 1: a repeated H boot invalid again", good(R4=h(4, ident="zzz")), "STOP", 1, repeated=("R4",))
    # row 2
    case("row 2: no statement", good(), "NOT A PASS", 2, statement=None)
    case("row 2: a key missing", good(), "NOT A PASS", 2, st_kw={"firmware_same": None})
    case("row 2: the dash key missing", good(), "NOT A PASS", 2, st_kw={"capricorn_dash": None})
    case("row 2 comes after row 1", good(R1=synth_f(1, extra_line="WARNING x")), "STOP", 1, statement=None)
    # row 3
    case("row 3: the comparison EXIT 1 on R4", good(R4=h(4, exitc=1)), "FAIL", 3, want_orc="R4:FAIL,R5:PASS")
    case("row 3: the comparison EXIT 1 on R5", good(R5=h(5, exitc=1)), "FAIL", 3, want_orc="R4:PASS,R5:FAIL")
    case("row 3: the comparison EXIT 2 (refused) is not 0: FAIL", good(R5=h(5, exitc=2)), "FAIL", 3)
    case("row 3: the comparison EXIT 3 (damaged) is not 0: FAIL (the rule's words)", good(R5=h(5, exitc=3)), "FAIL", 3)
    case("row 3: no EXIT line is a FAIL", good(R4=h(4, noexit=True)), "FAIL", 3)
    case("row 3: R4's range stops at field 4,689 (n = 4,689): NOT READ", good(R4=h(4, n=4689)), "NOT READ", 3, want_orc="R4:NOT_READ,R5:PASS")
    case("row 3: R4's range holds field 4,689 exactly (n = 4,690): read", good(R4=h(4, n=4690)), "PASS", 7)
    case("row 3: R4's old 3,100-field stop compares nothing that changed: NOT READ", good(R4=h(4, n=3118, nbh=3120)), "NOT READ", 3)
    case("row 3: R5 needs only 3,000 fields (n = 3,000 reads)", good(R5=h(5, n=3000)), "PASS", 7)
    case("row 3: R5 with 2,999 fields is a FAIL", good(R5=h(5, n=2999)), "FAIL", 3)
    case("row 3: BF with no line equal", good(R5=h(5, k=0)), "FAIL", 3)
    case("row 3: BF with three not compared", good(R5=h(5, u=3)), "FAIL", 3)
    case("row 3: BF with two not compared reads", good(R5=h(5, u=2)), "PASS", 7)
    case("row 3: a FAIL outranks a NOT READ", good(R4=h(4, n=4000), R5=h(5, exitc=1)), "FAIL", 3)
    case("row 3: a cut [BF] tail named by the comparison is set aside", good(R5=h(5, tail="[BF] 3119 00000000abc")), "PASS", 7)
    case("row 3: a cut [BF] tail not named by the comparison is a FAIL", good(R5=h(5, tail="[BF] 3119 00000000abc", cut_note=False)), "FAIL", 3)
    case("row 3 comes before row 4 (dash there)", good(R4=h(4, exitc=1)), "FAIL", 3, st_kw={"capricorn_dash": "there"})
    case("row 2 comes before row 3", good(R4=h(4, exitc=1)), "NOT A PASS", 2, statement=None)
    # row 4
    case("row 4: capricorn_dash: there is a FAIL", good(), "FAIL", 4, st_kw={"capricorn_dash": "there"})
    case("row 4: capricorn_dash: changed is PARTIAL", good(), "PARTIAL", 4, st_kw={"capricorn_dash": "changed"})
    case("row 4 comes before row 5", good(), "FAIL", 4, st_kw={"capricorn_dash": "there", "wb13_tearing": "less"})
    # row 5
    case("row 5: tearing less on one of three", good(), "STOP", 5, st_kw={"wb13_tearing": "less"})
    case("row 5: tearing as-before on sota", good(), "STOP", 5, st_kw={"sota_tearing": "as-before"})
    case("row 5: worse", good(), "STOP", 5, st_kw={"capricorn_tearing": "worse"})
    case("row 5 comes before row 6", good(), "STOP", 5, st_kw={"wb13_tearing": "less", "picture_sound_usual": "no"})
    # row 6
    case("row 6: picture_sound_usual: no", good(), "STOP", 6, st_kw={"picture_sound_usual": "no"})
    case("row 6: stutter_or_flashing_seen: yes", good(), "STOP", 6, st_kw={"stutter_or_flashing_seen": "yes"})
    case("row 6: firmware_same: no", good(), "STOP", 6, st_kw={"firmware_same": "no"})
    case("row 6: capricorn_otherwise_as_usual: no (interpretation (c))", good(), "STOP", 6, st_kw={"capricorn_otherwise_as_usual": "no"})
    case("row 6: sota_as_usual: no", good(), "STOP", 6, st_kw={"sota_as_usual": "no"})
    case("row 6: wb13_as_usual: no", good(), "STOP", 6, st_kw={"wb13_as_usual": "no"})
    case("row 6: lag_noticed: yes alone is not row 6 (row 7 reopens)", good(), "PASS, REOPENED", 7, st_kw={"lag_noticed": "yes"})
    # validity
    case("invalid: R3 missing", {1: synth_f(1), 2: synth_f(2), 4: h(4), 5: h(5)}, "INVALID", 0)
    case("invalid: R2 ends early", good(R2=synth_f(2, stop=200)), "INVALID", 0)
    case("invalid: R1 wrong diskette", good(R1=synth_f(1, disk=DISK["wb13"])), "INVALID", 0)
    case("invalid: R1 wrong image name", good(R1=synth_f(1, name="r0549-bench-f")), "INVALID", 0)
    case("invalid: a research token", good(R3=synth_f(3, banner_extra=" cores-k=on")), "INVALID", 0)
    case("invalid: flip-core/flip-cut missing in the banner of R1", good(R1=synth_f(1, flags=False)), "INVALID", 0)
    case("invalid: a status line missing throttled on R2", good(R2=synth_f(2, drop_field="throttled")), "INVALID", 0)
    case("invalid: a status line missing ratio on R2", good(R2=synth_f(2, drop_field="ratio")), "INVALID", 0)
    case("invalid: R4 stopped before t=205", good(R4=h(4, tmax=150)), "INVALID", 0)
    case("invalid: R4 with t=205 reached is complete even below 4,700 [BH] (then row 3 reads the range)", good(R4=h(4, nbh=4000, n=3990)), "NOT READ", 3)
    case("invalid: R5 with 3,100 [BH] lines and t=100 is complete", good(R5=h(5, nbh=3100, tmax=100)), "PASS", 7)
    case("invalid: R5 below 3,100 [BH] lines and before t=205", good(R5=h(5, nbh=3000, tmax=100)), "INVALID", 0)
    case("invalid: R5 with 3,099 [BH] lines and t=100 is not complete", good(R5=h(5, nbh=3099, tmax=100)), "INVALID", 0)
    case("invalid: R4 stopped at t=200 is before the stop t=205", good(R4=h(4, tmax=200)), "INVALID", 0)
    case("valid: R5 stopped by t=205 below 3,100 [BH] lines is complete", good(R5=h(5, nbh=3000, tmax=205, n=3000)), "PASS", 7)
    case("invalid: R4 wrong diskette", good(R4=h(4, disk=DISK["wb13"])), "INVALID", 0)
    case("invalid: R4 wrong image name (the F image)", good(R4=h(4, name=F_NAME)), "INVALID", 0)
    case("invalid: R4 banner id is not the exporter's", good(R4=h(4, ident="deadbeef")), "INVALID", 0)
    case("invalid: R4 banner id is a -dirty build", good(R4=h(4, ident=COMMIT + "-dirty")), "INVALID", 0)
    case("invalid: R5 without smp-cores=on", good(R5=h(5, smp=False)), "INVALID", 0)
    case("invalid: R5 with a research token", good(R5=h(5, banner_extra=" cores-k=on")), "INVALID", 0)
    case("invalid: R4 with two banners (a reboot)", good(R4=h(4, two_banners=True)), "INVALID", 0)
    case("invalid: R4 without its comparison output", good(R4=h(4, no_cmp=True)), "INVALID", 0)
    case("invalid is read before the statement", good(R2=synth_f(2, stop=200)), "INVALID", 0, statement=None)
    # usage: his words
    case("usage: tearing in prose is refused, never mapped", good(), "USAGE", 0, st_kw={"sota_tearing": "quasi sparito"})
    case("usage: capricorn_dash given other words", good(), "USAGE", 0, st_kw={"capricorn_dash": "quasi"})
    case("usage: a yes/no key given other words", good(), "USAGE", 0, st_kw={"lag_noticed": "forse"})
    case("usage: capricorn_dash_p2 given other words", good(), "USAGE", 0, st_kw={"capricorn_dash_p2": "changed"})
    case("usage: a line that is not key: value", good(), "USAGE", 0, raw_statement="capricorn_dash gone\n")
    # structural: the ordered rows
    order = [r[0] for r in ROWS]
    ok = order == [1, 2, 3, 4, 5, 6, 7]
    print("  [%s] structure: the rows are in the order 1..7 (%s)" % ("PASS" if ok else "FAIL", order))
    n_ok, n_bad = (n_ok + 1, n_bad) if ok else (n_ok, n_bad + 1)
    if not ok:
        fail_now("row order")
    # the real flip grammar checker accepts the synthetic text (the fixtures are not a looser grammar than the board's)
    p = write(synth_f(1))
    r = subprocess.run(["bash", FLIP_GRAMMAR, p], capture_output=True, text=True)
    ok = r.returncode == 0
    print("  [%s] fixture: check_flip_log_grammar.sh accepts the synthetic R1 capture" % ("PASS" if ok else "FAIL"))
    n_ok, n_bad = (n_ok + 1, n_bad) if ok else (n_ok, n_bad + 1)
    if not ok:
        fail_now("grammar fixture")
    print("scroll_sitting_reading --selftest: %d PASS, %d FAIL" % (n_ok, n_bad))
    return 0 if n_bad == 0 else 1


def main(argv):
    if argv[:1] == ["--selftest"]:
        return selftest()
    try:
        o = parse_args(argv)
        outcome, row, canon = evaluate(o)
    except Usage as e:
        print("usage error: %s" % e)
        return 2
    print("OUTCOME = %s (row %d)" % (outcome, row))
    print(canon)
    return EXIT[outcome]


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
