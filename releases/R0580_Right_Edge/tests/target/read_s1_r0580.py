#!/usr/bin/env python3
"""read_s1_r0580.py - R0580's FIRST reader of the sitting S1 (ADR-0037 Amendment A3 and the ninth Frozen Reference correction, RATIFIED by Francesco 2026-12-04,
"a: ratifico (Recommended)"; specs/right_edge.txt section 9, DECLARED BEFORE ANY CAPTURE; docs/gate1/sitting_plan.txt revision 5). Model in force: Opus 5.5.
Written at Gate 3, before any capture of an R0580 image exists. The second reader, read_s1b_r0580.py, is written separately and shares no function with this one
(inject_s1_r0580.py checks it); the two must agree to the digit on every injected case (spec 9.1, 9.3).

THREE CAPTURES, one reading each (--kind):
  h  boot 1: kernel8-r0580-h, the board Oracle on State of the Art (the [BF] field hashes against the HOST'S NEW hashes, the corrected golden).
  f  boot 2: kernel8-r0580-f, the shipped image: Spooky Town >= 150 s untouched (rule L, mandatory), then via the F12 menu State of the Art by Ctrl-Amiga-Amiga, his keys.
  p  boot 3: kernel8-r0580-p, the RP2040 image: Spooky Town, rule L only (closes R-PA-PICO-LAG); no question.

THE ROWS, in the order they decide (spec 9.1; the FIRST that applies decides):
  2  [read first: row 1's "the banner names r0580" is row 2's line] the image identity line "=== Aminds IMAGE: <tag> [...] ===" exactly once and this capture's tag
     ................................................................................ INVALID NO-ID / TWO-ID / WRONG-IMAGE (tag=...)
  H  [R0579's row H, declared at its Gate 3 (spec 7.5 I-INITFAIL there) and carried here, TA-12] the board halted: "[R0449] fb/audio init failed" STOP INIT-FAILED;
     "*** R0449: the Kickstart stage STOPPED (code 5)" STOP DENISE-RING (5 = AM_ERROR_CAPACITY, include/aminds/am_status.h: Denise's ring latch fails the step through it,
     am_bus.c am_bus_cores_step_end; Paula's ring shares the code, so the cause names both); any other code STOP STAGE-STOPPED. Read before row 1: a halted board can
     print neither the leg nor the title (R0579's reason). [G3-F4: spec row 3's "rows_dropped != 0" is printed by no board line; a "rows_dropped=N" token, N != 0, on
     any line is read as DENISE-RING too.]
  1  the capture is complete (INVALID, repeat once; a second invalid capture is a STOP: --second):
       TRUNCATED        the last line is an unterminated status line; (p) the last status line has t < 150
       LOG-NOT-DRAINED  (f) R0576's drain-idle rule (R0579 read_s1.py's): after the last [USBH] ring record (epst aside) two status lines with no ring record between
                        them; an unterminated last line that begins a ring record is not drained. (p, no USB host, TA-14) the last status line has t < 270 (150 s of the
                        leg, then the two untouched minutes of row 3 b), or the capture ends inside a line.
       NOT-SPOOKY       (f, p) the first "[R0463] storage: loaded " line is not the Spooky Town disk (sha256 df13516d..., docs/gate2/evidence/t_p_source.txt)
                        (f) whatever the leg says: I-NOLEG reads row 6's NO-LEG when the disk is Spooky Town and no status line precedes the menu
       ORDER            (f) exactly one choice, "[R0479] disk change requested: State of the Art (Spaceballs).adf"; inside its window "[R0463] storage: loaded <name> "
                        after the request, then BOTH a REWOUND and "[R0479] inserted: <name> - " after the loaded line, in EITHER order (R0579 D-17, his G4-1 a)
       LAST-SCENE       (f) after the title's reset (the FIRST REWOUND after its loaded line) a status line with t >= SOTA_STOP_S
       XD-LINE / DF1-CONNECTED  [G3-F9, TA-24: a row the spec does not write, returned to him] (h) the H image carries the drives (ext-drives=on) and reads
                        /aminds/drives.txt (ADR-0092 D2.7's line, printed once after the banner): not exactly one "[XD] drives.txt: " line, or one in neither of
                        its two forms, is XD-LINE; the accepted form with external=N, N != 0, is DF1-CONNECTED (external=N). The new golden is DF0-only: with
                        ARKANOID.ADF in DF1 State of the Art's field 105 differs (R0579 docs/gate3/runs/df1_demos.txt), so such a capture would read FAIL ORACLE
                        at field 105 for a reason that is not the picture's end. The refused form "<reason> - profile a500_pal" (the run sheet's: absent) passes.
       SHORT-CAPTURE    (h) the valid [BF] run does not reach H_NEED (the hashes file's header: the first golden stage anchor after F_B30; the H leg must run past
                        F_B30, spec 9.3 I-ORACLE-B30)
  3  STOP (send the capture, do not repeat): FATAL; WARNING; throttled != 0x00000000; " flip: refused"; " flip: torn"; (f, p: the flip-core images) fstall, fmis, mix not
     all 0 on the last status line; ratio < 100 on a status line with t > 30, EXCEPT the status line closing a window that holds a card load (R0579 D-16)
  4  (h) THE BOARD ORACLE: the valid [BF] lines (five fields, the check = FNV-1a 64 of the text before the last space, n continuous from 0; the first invalid one ends
     the run) compared by n with the NEW golden's frame hash (golden/state_of_the_art/manifest.txt F line n, column 3). At the FIRST differing field N:
       4b  the board hash equals the OLD (pre-R0580) golden's at N, and the old differs from the new there ......... INVALID WRONG-BEHAVIOUR (field N)
       4c  the board hash equals the B = 30 decomposition build's at N (spec 9.3 I-ORACLE-B30) ................... FAIL ORACLE, cause WRONG PICTURE-END CONSTANT (field N)
       4   otherwise .................................................................................................. FAIL ORACLE (field N)
     [TA-13: 4b and 4c are read AT row 4's first mismatch: read after it, as the table's row order writes, they could never apply, and spec 9.3 declares both verdicts.]
     No mismatch: PASS (H) over n fields.
  5  (f, p) THE AREA LINE: R0579's grant rows IMPORTED (spec 9.1 row 5, m-14: not re-spelled): R0579's read_s1.py parse_boot, then its rows 4d (WIDE and n != 5: STOP
     WIDE-BUT-N4), 4b (WIDE, width > 784: REPORTED WIDE-PADDED), 4 (WIDE 784, n = 5: continue), 4c (MID / STD: NOT WIDENED <form>); a WIDE form below 784 or no line
     or two: INVALID BOOT-LINE-*. Under NOT WIDENED (f) neither picture key decides (G3-F5: row 5 says "his key r1 is not read", 9.3 I-MID "the strokes key not read";
     both returned to him under NOT WIDENED anyway). (p) NOT WIDENED is reported and rule L is read.
  6  RULE L: the status lines from the boot to the FIRST "[R0564] menu opened" (p: or the end of the capture): every window lead_min_us >= -5,000, ratio = 100, throttled 0.
     The FIRST violated window decides: (f) its end t <= T_F FAIL RULE-L (with check_cck_structure.sh's verdict, --cck); later FAIL RULE-L, NOT ATTRIBUTED (the ONE base
     reading proposed, RE-L.3b (4)); (p) t <= T_P FAIL RULE-L-PICO (with the TWO structure verdicts, --cck and --cck-r0579, RE-L.3b (5)); later FAIL RULE-L-PICO, NOT
     ATTRIBUTED (the kernel8-r0575-shipped base reading proposed). No violation and the leg's last window < 125 s: INVALID RULE-L-SHORT; (f) no leg window: INVALID NO-LEG.
     Windows after the menu opens: information only.
  7  (f) the statement: absent, a key missing, an unknown key or a one-word value outside yes/no/si: NO-STATEMENT; prose in place of a key: NEEDS-KEY
  8  (f) PARTIAL: sota_right_strokes_shown no (STROKES), right_strip_wrong yes (RIGHT-STRIP)
  9  (f) STOP / not read: picture_sound_usual no, stutter_or_flashing_seen yes, tearing_seen yes, firmware_same no
  10 PASS (f); PASS (P) for the P capture

--s2  THE SITTING S2 (sitting plan revision 5.3, spec revision 5.3 section 9.1 row 6S; Gate 3 round 2, after his "ok a alleggerisci", 2026-12-05). Without --s2 the
     reader is S1's, unchanged (every S1 case and the S1 readings stay reproducible). With it, and only for f and p:
  1   (p) TRUNCATED: the last status line has t < 365 (S2_LEG_S); LOG-NOT-DRAINED: t < 485 (S2_P_DRAIN_S, the 365 s leg and the two untouched minutes)
  6S  HARD, read at row 6's FIRST violated leg window (the leg as row 6 cuts it: the status lines before the first "[R0564] menu opened"): its end t >= 35 (S2_FROM_S)
      reads FAIL SPOOKY-365, cause "window t=N; <row 6's structure verdicts>", digits t, lead, late, ratio - no T_F / T_P split, no NOT ATTRIBUTED. A first violated
      window before t = 35 is row 6's, as without --s2. (The ratio above 100 - a recovery's 101 - is caught here; below 100 after t = 30 row 3 STOPs first.)
      No violated window and the leg's last window t < 365: INVALID SPOOKY-365-SHORT (in place of RULE-L-SHORT; --second makes it a STOP).

T_F = 125 (RE-L.3b (1)'s figure "if R0579's sitting passed its row 5: 125 s"; R0579's capture was read menu-closed through t = 175 s: G3-F3 asks him which applies;
the stricter figure is in force until he answers). T_P = 45 (RE-L.3b (2), t_p_source.txt). --tf / --tp move them (the injected I-LEAD-120 with T_F = 55).
Output: detail lines, then exactly one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>".
Usage: python3 -I -B read_s1_r0580.py --kind h|f|p <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--cck-r0579 SAME|DIFFERS] [--tf N] [--tp N]
                                       [--hashes FILE] [--golden MANIFEST] [--s2]
       python3 -I -B read_s1_r0580.py --selftest
"""
import importlib.util
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
R0579_READER = os.path.join(ROOT, "releases/R0579_Visible_Area/tests/target/read_s1.py")
GOLDEN = os.path.join(ROOT, "golden/state_of_the_art/manifest.txt")
HASHES = os.path.join(HERE, "sota_hashes_r0580.txt")

TAGS = {"h": "r0580-h", "f": "r0580-f", "p": "r0580-p"}
SPOOKY_SHA = "df13516d7e994d8d8c5cfb3a3c8c054be40874cfbb4eaff8634ba48d34f65e6a"   # spooky_town_fixed.adf = the card's Wb13_1.adf (t_p_source.txt)
SOTA = "State of the Art (Spaceballs).adf"
SOTA_STOP_S = 180               # step b's three minutes after State of the Art's reset (sitting plan, DURATA: b tre)
P_MIN_S = 150                   # the P leg: at least two and a half minutes (sitting plan row 3 a; spec 9.1 row 6P)
P_DRAIN_S = 270                 # then two more minutes untouched (sitting plan row 3 b, LOG-NOT-DRAINED; TA-14: the P image has no USB ring, the wait is read by its length)
LEAD_MIN = -5000
LEG_LAST = 125
T_F = 125
T_P = 45
RATIO_FROM = 30
S2_LEG_S = 365                  # --s2, the sitting S2 (sitting plan revision 5.3, Gate 3 round 2): the Spooky Town leg reaches t >= 365 s with the menu closed (F, P)
S2_FROM_S = 35                  # --s2: row 6S judges every leg window from t = 35 (ratio 100, lead >= LEAD_MIN, throttled 0), HARD, no attribution split
S2_P_DRAIN_S = 485              # --s2: the P capture's end, the leg's 365 s and then the two untouched minutes (365 + 120)
C_W = 784
N_BUF = 5
CAPACITY_CODE = 5               # AM_ERROR_CAPACITY (include/aminds/am_status.h: OK 0, INVALID_ARGUMENT 1, NOT_INITIALIZED 2, ALREADY_INITIALIZED 3, OPCODE 4, CAPACITY 5)
KEYS = ("sota_right_strokes_shown", "right_strip_wrong", "tearing_seen", "picture_sound_usual", "stutter_or_flashing_seen", "firmware_same")
PICTURE_KEYS = ("sota_right_strokes_shown", "right_strip_wrong")

BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
REWOUND = "[R0449 KS] MACHINE TIME REWOUND (reset)"
MENU_OPEN = "[R0564] menu opened"
RING_NAMES = ("up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown")
RING = re.compile(r"^\[USBH\] (?:%s) t=\d+" % "|".join(RING_NAMES))
BF = re.compile(r"^\[BF\] (\d+) ([0-9a-f]{16}) (\d+) ([0-9a-f]{16})$")


def load_r0579():
    sp = importlib.util.spec_from_file_location("r0579_read_s1", R0579_READER)
    m = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(m)
    return m


def fnv1a64(s):
    h = 0xcbf29ce484222325
    for b in s.encode("latin-1"):
        h ^= b
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


def field(line, name):
    m = re.search(r" %s=(-?\d+|none|0x[0-9A-Fa-f]+)(?= |$)" % re.escape(name), line)
    if not m:
        return None
    v = m.group(1)
    if v == "none":
        return "none"
    return int(v, 16) if v.startswith("0x") else int(v)


def aw_lead_late(line):
    m = re.search(r" lead_min_us=(none|-?\d+) late=(\d+)(?= |$)", line)
    if not m:
        return None, None
    return (None if m.group(1) == "none" else int(m.group(1))), int(m.group(2))


def load_hashes(hashes, golden):
    """-> (new{n:h}, old{n:h}, b30{n:h}, meta) ; old/b30 hold only the fields where they differ from new (the file's rule)"""
    new = {}
    total = None
    for l in open(golden, encoding="latin-1"):
        if l.startswith("F "):
            p = l.split()
            new[int(p[1])] = p[2]
        elif l.startswith("END "):
            total = l.split()[-1]
    old, b30, meta = {}, {}, {}
    for l in open(hashes, encoding="latin-1"):
        l = l.rstrip("\n")
        if l.startswith("#="):
            # [TA-22, 2026-12-05: was l[2:].split(" ", 1), which read the key as "" on the writer's "#= KEY VALUE"; found by the first injection run
            #  on the real hashes file]
            k, v = l[2:].strip().split(" ", 1)
            meta[k] = v.strip()
            continue
        if not l or l.startswith("#"):
            continue
        n, o, b = l.split()
        n = int(n)
        if o != "-":
            old[n] = o
        if b != "-":
            b30[n] = b
    if meta.get("new_total") != total:
        raise SystemExit("[REFUSED] %s was made against a golden whose END total is %s; %s's is %s" % (hashes, meta.get("new_total"), golden, total))
    return new, old, b30, meta


class Out:
    def __init__(self):
        self.lines = []

    def say(self, s):
        self.lines.append(s)


def result(o, verdict, cause, **digits):
    d = " ".join("%s=%s" % (k, digits[k]) for k in sorted(digits))
    o.say("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (verdict, cause, d if d else "-"))
    return verdict, cause, digits


def read_statement(path):
    if path is None:
        return "missing", {}, "no statement.txt"
    try:
        txt = open(path, encoding="utf-8").read()
    except OSError:
        return "missing", {}, "statement.txt unreadable"
    keys, bad, words = {}, [], []
    for raw in txt.split("\n"):
        s = raw.strip()
        if not s or s.startswith("#"):
            continue
        if ":" not in s:
            bad.append(s); continue
        k, v = s.split(":", 1)
        k, v = k.strip(), v.strip()
        if k == "note":
            continue
        if k not in KEYS:
            bad.append(k); continue
        vl = v.lower()
        if vl in ("yes", "no", "si", "sì"):
            keys[k] = "no" if vl == "no" else "yes"
        elif len(vl.split()) >= 2:
            words.append(k)
        else:
            bad.append("%s: %s" % (k, v))
    missing = [k for k in KEYS if k not in keys and k not in words]
    if bad:
        return "badkey", keys, "outside the fixed words: " + ", ".join(bad)
    if missing:
        return "missing", keys, "keys missing: " + ", ".join(missing)
    if words:
        return "words", keys, "prose in place of a key: " + ", ".join(words)
    return "ok", keys, ""


def read(kind, capture, statement=None, second=False, cck="SAME", cck79="SAME", tf=T_F, tp=T_P, hashes=HASHES, golden=GOLDEN, s2=False):
    o = Out()
    try:
        raw = open(capture, "rb").read()
    except OSError as e:
        return o, result(o, "INVALID", "CAPTURE-UNREADABLE", why=str(e).replace(" ", "_"))
    text = raw.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    L = text.split("\n")
    cut = None if text.endswith("\n") else L[-1]
    L = L[:-1]

    def invalid(cause, **d):
        if second:
            return result(o, "STOP", "SECOND-INVALID " + cause, **d)
        return result(o, "INVALID", cause, **d)

    # row 2 (the identity line)
    ids = [l for l in L if l.startswith("=== Aminds IMAGE: ")]
    if not ids:
        return o, invalid("NO-ID")
    if len(ids) > 1:
        return o, invalid("TWO-ID", count=len(ids))
    m = BANNER.match(ids[0])
    tag = m.group(1) if m else "?"
    if tag != TAGS[kind]:
        return o, invalid("WRONG-IMAGE", tag=tag)
    if kind == "h" and " board-hash=on id=" not in ids[0]:
        return o, invalid("WRONG-IMAGE", tag=tag + "-without-board-hash")
    # row H
    for l in L:
        if l.startswith("[R0449] fb/audio init failed"):
            return o, result(o, "STOP", "INIT-FAILED")
        ms = re.match(r"^\*\*\* R0449: the Kickstart stage STOPPED \(code (\d+)\)", l)
        if ms:
            if int(ms.group(1)) == CAPACITY_CODE:
                return o, result(o, "STOP", "DENISE-RING", code=ms.group(1))
            return o, result(o, "STOP", "STAGE-STOPPED", code=ms.group(1))
    for i, l in enumerate(L):
        rd = field(l, "rows_dropped")
        if rd is not None and rd != 0:
            return o, result(o, "STOP", "DENISE-RING", rows_dropped=rd)
    S = [(i, l) for i, l in enumerate(L) if STATUS.match(l)]
    # row 1
    if cut is not None and cut.startswith("[R0449 KS] t="):
        return o, invalid("TRUNCATED")
    if kind in ("f", "p"):
        ld = next((l for l in L if l.startswith("[R0463] storage: loaded ")), None)
        if ld is None or ("sha256=" + SPOOKY_SHA) not in ld:
            return o, invalid("NOT-SPOOKY")
    if kind == "p":
        lastT = int(STATUS.match(S[-1][1]).group(1)) if S else 0
        if lastT < (S2_LEG_S if s2 else P_MIN_S):
            return o, invalid("TRUNCATED", last_t=lastT)
        if cut not in (None, "") or lastT < (S2_P_DRAIN_S if s2 else P_DRAIN_S):
            return o, invalid("LOG-NOT-DRAINED", last_t=lastT)
    if kind == "f":
        reqs = [i for i, l in enumerate(L) if l.startswith("[R0479] disk change requested: ")]
        names = [L[i][len("[R0479] disk change requested: "):] for i in reqs]
        if names != [SOTA]:
            return o, invalid("ORDER", chosen=len(names))
        lo, hi = reqs[0], len(L)
        jl = next((i for i in range(lo + 1, hi) if L[i].startswith("[R0463] storage: loaded " + SOTA + " ")), None)
        if jl is None:
            return o, invalid("ORDER", chosen=1)
        ji = next((i for i in range(jl + 1, hi) if L[i].startswith("[R0479] inserted: " + SOTA + " - ")), None)
        jr = next((i for i in range(jl + 1, hi) if L[i].startswith(REWOUND)), None)
        if ji is None or jr is None:
            return o, invalid("ORDER", chosen=1)
        st_after = [int(STATUS.match(L[i]).group(1)) for i in range(jr + 1, len(L)) if STATUS.match(L[i])]
        if not st_after or max(st_after) < SOTA_STOP_S:
            return o, invalid("LAST-SCENE", last_t=(max(st_after) if st_after else 0))
        recs = [i for i, l in enumerate(L) if RING.match(l) and not l.startswith("[USBH] epst ")]
        cut_rec = cut is not None and (cut.startswith("[USBH] ") or "[USBH] ".startswith(cut) and len(cut) >= 2)
        last = recs[-1] if recs else -1
        sts = [i for i, l in enumerate(L) if i > last and STATUS.match(l)]
        idle = any(not any(RING.match(x) for x in L[a + 1:b]) for a, b in zip(sts, sts[1:]))
        if cut_rec or not idle:
            return o, invalid("LOG-NOT-DRAINED", status_after_last_record=len(sts))
    if kind == "h":
        xd = [l for l in L if l.startswith("[XD] drives.txt: ")]
        if len(xd) != 1:
            return o, invalid("XD-LINE", count=len(xd))
        mx = re.match(r"^\[XD\] drives\.txt: external=(\d+) profile=(\S+)$", xd[0])
        if mx is None and not re.match(r"^\[XD\] drives\.txt: \S.* - profile a500_pal$", xd[0]):
            return o, invalid("XD-LINE", count=1)
        if mx is not None and int(mx.group(1)) != 0:
            return o, invalid("DF1-CONNECTED", external=mx.group(1))
        o.say("H: " + xd[0])
        new, old, b30, meta = load_hashes(hashes, golden)
        need = int(meta["H_NEED"])
        bf, nexp = [], 0
        for l in L:
            mb = BF.match(l)
            if not l.startswith("[BF] "):
                continue
            if not mb or int(mb.group(1)) != nexp or "%016x" % fnv1a64(l.rsplit(" ", 1)[0]) != mb.group(4):
                break
            bf.append((int(mb.group(1)), mb.group(2)))
            nexp += 1
        o.say("H: %d valid [BF] lines from field 0; H_NEED %d (F_B30 %s)" % (len(bf), need, meta.get("F_B30")))
        if len(bf) < need + 1:
            return o, invalid("SHORT-CAPTURE", fields=len(bf), need=need)
    # row 3
    for i, l in enumerate(L):
        if "FATAL" in l:
            return o, result(o, "STOP", "FATAL", line=i + 1)
        if "WARNING" in l:
            return o, result(o, "STOP", "WARNING", line=i + 1)
    for i, l in S:
        thr = field(l, "throttled")
        if thr is not None and thr != 0:
            return o, result(o, "STOP", "THROTTLED", line=i + 1)
        if " flip: refused" in l:
            return o, result(o, "STOP", "FLIP-REFUSED", line=i + 1)
        if " flip: torn" in l:
            return o, result(o, "STOP", "FLIP-TORN", line=i + 1)
    if S and kind in ("f", "p"):
        i, l = S[-1]
        for nm, cause in (("fstall", "FSTALL"), ("fmis", "FMIS"), ("mix", "MIX")):
            v = field(l, nm)
            if v is None or v != 0:
                return o, result(o, "STOP", cause, line=i + 1)
    prev, excused = -1, []
    for i, l in S:
        t = int(STATUS.match(l).group(1))
        r = field(l, "ratio")
        swap = any(L[j].startswith("[R0479] disk change requested: ") or L[j].startswith("[R0463] storage: loaded ") for j in range(prev + 1, i))
        prev = i
        if swap and r is not None and r < 100:
            excused.append("t=%d ratio=%d" % (t, r))
            continue
        if t > RATIO_FROM and (r is None or r < 100):
            return o, result(o, "STOP", "RATIO", line=i + 1, t=t)
    if excused:
        o.say("row 3: ratio below 100 in a window holding a card load (the swap's stop; R0579 D-16), not judged: " + ", ".join(excused))
    # row 4
    if kind == "h":
        for n, h in bf:
            if n not in new:
                break
            if h != new[n]:
                if n in old and h == old[n]:
                    return o, invalid("WRONG-BEHAVIOUR", field=n)
                if n in b30 and h == b30[n]:
                    return o, result(o, "FAIL ORACLE", "WRONG PICTURE-END CONSTANT", field=n)
                return o, result(o, "FAIL ORACLE", "field %d" % n, field=n)
        cmpd = sum(1 for n, _ in bf if n in new)
        return o, result(o, "PASS (H)", "-", fields=cmpd)
    # row 5
    r79 = load_r0579()
    boots = [l for l in L if l.startswith(r79.PREFIX)]
    if any(l.startswith("[R0550] presented area:") for l in L):
        return o, invalid("WRONG-IMAGE", tag="R0550-line")
    if not boots:
        return o, invalid("BOOT-LINE-MISSING")
    if len(boots) > 1:
        return o, invalid("BOOT-LINE-TWICE", count=len(boots))
    pb = r79.parse_boot(boots[0])
    if pb is None:
        return o, invalid("BOOT-LINE-GRAMMAR")
    form, width, pitch, causes = pb
    o.say("area line (R0579's parse_boot): form %s, granted width %d, pitch %d" % (form, width, pitch))
    if form == "WIDE" and width < C_W:
        return o, invalid("BOOT-LINE-GRAMMAR", width=width)
    n_vals = [int(mm.group(1)) for _, l in S for mm in [re.search(r" flip: on n=(\d+)", l)] if mm]
    nb = next((x for x in n_vals if x != N_BUF), N_BUF if n_vals else 0)
    carried, decisive, cd = None, set(PICTURE_KEYS), {"width": width}
    if form == "WIDE":
        if nb != N_BUF:
            return o, result(o, "STOP", "WIDE-BUT-N4", n=nb, width=width)
        if width > C_W:
            carried = "REPORTED WIDE-PADDED"
            cd["offset"] = "%g" % ((width - C_W) / 2.0)
            o.say("REPORTED WIDE-PADDED (R0579 row 4b): %d unwritten columns at the right" % (width - C_W))
    else:
        carried = "NOT WIDENED"
        decisive = set()
        o.say("NOT WIDENED: form %s, granted width %d (R0579 row 4c; reported, never accepted by the session; the right strokes cannot show)" % (form, width))

    def fin(verdict, cause, **d):
        dd = dict(cd); dd.update(d)
        if carried is None:
            return result(o, verdict, cause, **dd)
        if carried == "NOT WIDENED":
            return result(o, "NOT WIDENED", form + "; then " + verdict + ((" " + cause) if cause != "-" else ""), **dd)
        return result(o, carried + "; " + verdict, cause, **dd)

    # row 6
    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu]
    if kind == "f" and not leg:
        return o, fin("INVALID", "NO-LEG")
    first_bad = None
    for i, l in leg:
        lead, late = aw_lead_late(l)
        r = field(l, "ratio")
        thr = field(l, "throttled")
        if (lead is not None and lead < LEAD_MIN) or r != 100 or (thr is not None and thr != 0):
            first_bad = (int(STATUS.match(l).group(1)), lead, late, r)
            break
    for i, l in S:
        if i > menu:
            lead, late = aw_lead_late(l)
            if lead is not None and lead < LEAD_MIN:
                o.say("INFORMATION: after the menu opened, t=%s lead_min_us=%d late=%s (not judged)" % (STATUS.match(l).group(1), lead, late))
    tl = tf if kind == "f" else tp
    name = "FAIL RULE-L" if kind == "f" else "FAIL RULE-L-PICO"
    o.say("rule L: T_%s = %d" % ("F" if kind == "f" else "P", tl))
    if first_bad is not None:
        t, lead, late, r = first_bad
        struct = ("structure %s" % cck) if kind == "f" else ("structure base %s, r0579-arm %s" % (cck, cck79))
        if s2 and t >= S2_FROM_S:
            return o, fin("FAIL SPOOKY-365", "window t=%d; %s" % (t, struct), t=t, lead=lead, late=late, ratio=r)
        if t <= tl:
            return o, fin(name, "window t=%d; %s" % (t, struct), t=t, lead=lead, late=late, ratio=r)
        if kind == "f":
            o.say("MA-1 (RE-L.3b (4)): before any remedy, ONE base reading is PROPOSED to him: the shipped image in force (kernel8-r0579-shipped), Spooky Town >= 150 s, menu closed, this reader")
        else:
            o.say("MA-1 (RE-L.3b (4)): before any remedy, ONE base reading is PROPOSED to him: kernel8-r0575-shipped, Spooky Town >= 150 s, menu closed, this reader")
        return o, fin(name + ", NOT ATTRIBUTED", "window t=%d; %s" % (t, struct), t=t, lead=lead, late=late, ratio=r)
    lastT = max((int(STATUS.match(l).group(1)) for _, l in leg), default=0)
    o.say("rule L: %d windows in the leg, through t=%d, none violated" % (len(leg), lastT))
    if s2 and lastT < S2_LEG_S:
        if carried is None:
            return o, invalid("SPOOKY-365-SHORT", leg_last=lastT)
        return o, fin("INVALID", "SPOOKY-365-SHORT", leg_last=lastT)
    if lastT < LEG_LAST:
        if carried is None:
            return o, invalid("RULE-L-SHORT", leg_last=lastT)
        return o, fin("INVALID", "RULE-L-SHORT", leg_last=lastT)
    if kind == "p":
        return o, fin("PASS (P)", "-", leg_last=lastT)
    # row 7
    state, keys, why = read_statement(statement)
    if state in ("missing", "badkey"):
        o.say("statement: " + why)
        return o, fin("NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    if state == "words":
        o.say("statement: " + why)
        return o, fin("NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    # row 8
    if "sota_right_strokes_shown" in decisive and keys["sota_right_strokes_shown"] == "no":
        return o, fin("PARTIAL", "STROKES")
    if "right_strip_wrong" in decisive and keys["right_strip_wrong"] == "yes":
        return o, fin("PARTIAL", "RIGHT-STRIP")
    if not decisive:
        o.say("NOT WIDENED: sota_right_strokes_shown=%s, right_strip_wrong=%s printed, not decisive (G3-F5)" % (keys["sota_right_strokes_shown"], keys["right_strip_wrong"]))
    # row 9
    for k, bad, cause in (("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"),
                          ("firmware_same", "no", "FW-CHANGED")):
        if keys[k] == bad:
            return o, fin("STOP", cause)
    return o, fin("PASS", "-", leg_last=lastT)


def selftest():
    ok = True
    ok &= "%016x" % fnv1a64("[BF] 0 ce9569c2b2c959ff 312") == "6805de89aea67049"   # R0542 sitting_b1/01-h-sota.log's first [BF] line
    ok &= read_statement(None)[0] == "missing"
    try:
        load_r0579().parse_boot("x")
    except Exception as e:   # noqa: BLE001
        print("[FAIL] R0579's reader does not load: %s" % e); ok = False
    print("[%s] read_s1_r0580.py selftest (the [BF] check word on a real line; a missing statement reads missing; R0579's parse_boot loads; the injected cases are inject_s1_r0580.py's)"
          % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    opts, args, k = {}, [], 1
    while k < len(argv):
        a = argv[k]
        if a in ("--kind", "--cck", "--cck-r0579", "--tf", "--tp", "--hashes", "--golden"):
            opts[a] = argv[k + 1]; k += 2; continue
        if a in ("--second", "--s2"):
            opts[a] = True; k += 1; continue
        args.append(a); k += 1
    if not args or opts.get("--kind") not in TAGS:
        print(__doc__); return 2
    o, res = read(opts["--kind"], args[0], args[1] if len(args) > 1 else None, "--second" in opts, opts.get("--cck", "SAME"), opts.get("--cck-r0579", "SAME"),
                  int(opts.get("--tf", T_F)), int(opts.get("--tp", T_P)), opts.get("--hashes", HASHES), opts.get("--golden", GOLDEN), "--s2" in opts)
    print("\n".join(o.lines))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
