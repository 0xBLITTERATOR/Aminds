#!/usr/bin/env python3
"""read_s1.py - R0579's FIRST reader of the sitting S1 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt
section 7, THE READING RULE, DECLARED BEFORE ANY CAPTURE; docs/gate1/sitting_plan.txt). Model in force: Opus 5.5. Written at Gate 3, before any capture of r0579-f exists.

It reads ONE capture of the image r0579-f (Spooky Town >= 150 s untouched, then via the F12 menu Workbench 1.3, Capricorn One, State of the Art, each by Ctrl-Amiga-Amiga)
and his statement.txt, and prints ONE verdict. The second reader, read_s1b.py, is written separately and shares no function with this one (inject_s1.py checks it);
the two must agree to the digit on every injected case (inject_s1.py, spec 7.5).

THE ROWS, in the order they decide (spec 7.1; the FIRST that applies decides):
  0  the capture is this image's: the first line is the banner "=== Aminds IMAGE: r0579-f [...] ===" ............ else INVALID CAPTURE-LATE (no banner first) / WRONG-IMAGE
  H  [declared at Gate 3, spec 7.5 I-INITFAIL] the board halted before the stage ran ("[R0449] fb/audio init failed", or "*** R0449: the Kickstart stage STOPPED"): STOP
     INIT-FAILED / STAGE-STOPPED. Read here, before rows 1-2, because a halted board can print neither the title sequence nor the boot line: 7.1's "INVALID first"
     would otherwise read a broken board as a capture to repeat (the sitting plan's N-5: "un FAIL del log resta riportato per primo e vale").
  1  the capture is complete (INVALID, repeat once; a second invalid capture is a STOP: --second):
       TRUNCATED     the last line is an unterminated status line
       ORDER         the three choices, in the sheet's order, each "[R0479] disk change requested: <name>"; inside each choice's window (its request to the next
                     request) "[R0463] storage: loaded <name> " after the request, then BOTH "[R0449 KS] MACHINE TIME REWOUND (reset)" and "[R0479] inserted:
                     <name> - " after the loaded line, in EITHER order; a wrong name, a missing line or another order is ORDER. A reset between the request and
                     the loaded line is not read (as at Gate 3): alone it leaves no reset after the load (ORDER); followed by a reset after the load, that later
                     reset is the title's.
                     [D-17, Gate 4, 2026-12-04: CHANGED AFTER THE CAPTURE r0579_s1_f.log WAS SEEN, at his answer G4-1 "a: Correggi il lettore (Recommended)"
                     (docs/gate4/risposte_ordine.md). Gate 3's rule wanted "inserted" BEFORE the reset; the drive stays empty 100 fields after the menu closes
                     (ADR-0071 Q2), and a Ctrl-Amiga-Amiga pressed inside them resets before "inserted" (the Workbench and State of the Art in that capture).]
                     THE TITLE'S RESET = the FIRST REWOUND after its loaded line (Gate 3 took the first match too); LAST-SCENE reads from it.
       LAST-SCENE    after State of the Art's reset (the title's reset above), a status line with t >= SOTA_STOP_S (the last scene's stop)
       LOG-NOT-DRAINED  R0576's drain-idle rule (read_s4.py drain_idle, reimplemented): after the last [USBH] ring record (epst aside) two status lines with no ring
                     record between them; an unterminated last line that begins a ring record is not drained
  2  the boot line "[R0579] presented area: " exactly once, in VA-6.2's grammar (granted width and pitch present) ..... INVALID BOOT-LINE-MISSING / BOOT-LINE-TWICE /
                     BOOT-LINE-GRAMMAR; an "[R0550] presented area:" line: INVALID WRONG-IMAGE
  3  STOP (send the capture, do not repeat): FATAL; WARNING; throttled != 0x00000000; " flip: refused"; " flip: torn"; fstall, fmis, mix not all 0 on the last status line;
     ratio < 100 on a status line with t > 30, EXCEPT the status line closing a window that holds a card load (a disk change request or a "storage: loaded"
     line since the status line before it): the swap's designed stop (ADR-0071, ADR-0086: 0.71-0.82 s, no field runs), listed and not judged (D-16, gate3_implementation_notes.txt; found at Gate 3 on
     R0578's real capture, where both swap windows read ratio 87 and 86)
  4  THE GRANT (n = the status lines' " flip: on n="):
       4d  WIDE form and n != 5, at ANY granted width .................................................. STOP WIDE-BUT-N4 (read before 4b, m-5)
       4b  WIDE form, granted width > C_W, n = 5 ......................................................... REPORTED WIDE-PADDED (offset (width - C_W) / 2 printed); read on
       4   WIDE form, granted width == C_W, n = 5 ............................................................ continue
       4c  MID or STD form (a cause or a narrow grant) ...................................................... NOT WIDENED <form>; read on as a regression boot
     (a WIDE form whose granted width is below C_W contradicts the ladder: INVALID BOOT-LINE-GRAMMAR)
  5  RULE L (R0558's L1 c0; R0577 DS-9.2): the status lines from the boot to the FIRST "[R0564] menu opened" (the leg): every window lead_min_us >= -5,000, ratio = 100,
     throttled 0; the FIRST violated window decides: its end t <= ATTR_LAST_S (55) FAIL RULE-L; later FAIL RULE-L, NOT ATTRIBUTED (MA-1: one base reading proposed before any
     remedy, VA-9.4); no violation and the leg's last window < 125 s: INVALID RULE-L-SHORT. Windows after the menu opens: information only.
  6  the statement (values yes/no, or his si/s\u00ec/no: the plan asks si/no): absent, a key missing, an unknown key or a one-word value outside them ........................... NO-STATEMENT; prose in place of a key: NEEDS-KEY
  7  PARTIAL: wb_bands_as_told no, wb_right_blue no, capricorn_as_told no, sota_left_frame_whole no (the width keys; not decisive under 4c, and the two Workbench keys not
     under 4b), right_strip_wrong yes
  8  STOP / not read: picture_sound_usual no, stutter_or_flashing_seen yes, tearing_seen yes, firmware_same no
  9  PASS (4b's report carried: "REPORTED WIDE-PADDED; PASS")

Output: detail lines, then exactly one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>".
Usage: python3 -I -B read_s1.py <capture.log> [<statement.txt>] [--second]      python3 -I -B read_s1.py --selftest
"""
import re
import sys

C_W = 784                       # A5's WIDE width (W-a, his D1' a); spec 7.1 row 4
N_BUF = 5                       # the flip core's buffers at the WIDE grant (ADR-0084; spec 7.1 row 4)
LEAD_MIN = -5000                # rule L's lead_min_us floor, microseconds (R0558 L1 c0)
LEG_LAST = 125                  # the leg must hold the windows through t = 125 s (spec 7.1 row 5)
ATTR_LAST_S = 55                # the last window end the base has been read menu-closed (MA-1; spec 7.1 row 5, VA-9.4)
RATIO_FROM = 30                 # ratio < 100 after t = 30 is a STOP (row 3)
IMAGE = "r0579-f"
TITLES = ("Wb13_mio.adf", "Capricorn One (Cydonia).adf", "State of the Art (Spaceballs).adf")   # the run sheet's names (the card of R0577 and R0578)
SOTA_STOP_S = 180               # the last scene's stop: step d's three minutes after State of the Art's reset (sitting plan, DURATA: d tre); the scene is inside them
KEYS = ("wb_bands_as_told", "wb_right_blue", "capricorn_as_told", "sota_left_frame_whole", "right_strip_wrong", "tearing_seen", "picture_sound_usual",
        "stutter_or_flashing_seen", "firmware_same")
WIDTH_KEYS = ("wb_bands_as_told", "wb_right_blue", "capricorn_as_told", "sota_left_frame_whole")
WB_KEYS = ("wb_bands_as_told", "wb_right_blue")

PREFIX = "[R0579] presented area: "
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
REWOUND = "[R0449 KS] MACHINE TIME REWOUND (reset)"
MENU_OPEN = "[R0564] menu opened"
RING_NAMES = ("up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown")
RING = re.compile(r"^\[USBH\] (?:%s) t=\d+" % "|".join(RING_NAMES))

# VA-6.2's grammar, built from the same fragments the C function prints (am_fb_rpi4.c am_fb_rpi4_geom_print, gp_*); geom_lines_va.c prints every form and inject_s1.py
# feeds them here
N = r"(\d+)"
G_GRANT = r"granted width=" + N + r", pitch=" + N
G_WIDE = (r"784 x 512 \(periods 186\.\.969, lines 44\.\.299; the AHRM's unblanked band \(node004C\), the standard window centred; machine data to period 907, "
          r"then the next row's periods 0\.\.29, periods 938\.\.969 black: horizontal blanking, AHRM node004C\); " + G_GRANT)
G_MID = r"672 x 512 \(periods 242\.\.913, lines 44\.\.299; the previous rectangle, ADR-0058 A3\): "
G_STD = r"640 x 512 \(periods 258\.\.897, the standard window only\): "


def g_short(w):
    return r"the firmware granted virt_h=\d+ for %d x 512, \d+ buffers" % w


def g_refused(w):
    return r"the %d x 512 request was refused" % w


def g_cause(w):
    return "(?:" + g_short(w) + "|" + g_refused(w) + ")"


def g_narrow(w):
    return r"the firmware granted width=" + N + r" for the %d x 512 request; pitch=" % w + N


G_TAIL = r"(?:; the 640 x 512, \d+-row request was also refused, \d+ rows requested)?; in force: virt_h=\d+, \d+ buffers$"
FORMS = (   # (form, regex, cause-of-fall-back reader)
    ("WIDE", "^" + re.escape(PREFIX) + G_WIDE + G_TAIL),
    ("MID-CAUSE", "^" + re.escape(PREFIX) + G_MID + "(" + g_cause(784) + r"); 672 x 512 requested again; " + G_GRANT + G_TAIL),
    ("MID-NARROW", "^" + re.escape(PREFIX) + G_MID + g_narrow(784) + G_TAIL),
    ("STD-2", "^" + re.escape(PREFIX) + G_STD + "(" + g_cause(784) + "); (" + g_cause(672) + r"); 640 x 512 requested again; " + G_GRANT + G_TAIL),
    ("STD-NARROW", "^" + re.escape(PREFIX) + G_STD + g_narrow(784) + G_TAIL),
    ("STD-NARROW-MID", "^" + re.escape(PREFIX) + G_STD + "(" + g_cause(784) + "); " + g_narrow(672) + G_TAIL),
)


def cause_name(text):
    return "SHORT" if text.startswith("the firmware granted virt_h=") else "REFUSED"


def parse_boot(line):
    """-> (form, width, pitch, causes) or None (outside the grammar)"""
    for form, rx in FORMS:
        m = re.match(rx, line)
        if not m:
            continue
        g = m.groups()
        if form == "WIDE":
            return "WIDE", int(g[0]), int(g[1]), ()
        if form == "MID-CAUSE":
            return "MID-" + cause_name(g[0]), int(g[1]), int(g[2]), (cause_name(g[0]),)
        if form == "MID-NARROW":
            return "MID-NARROW", int(g[0]), int(g[1]), ()
        if form == "STD-2":
            return "STD-2", int(g[2]), int(g[3]), (cause_name(g[0]), cause_name(g[1]))
        if form == "STD-NARROW":
            return "STD-NARROW", int(g[0]), int(g[1]), ()
        return "STD-NARROW-MID", int(g[1]), int(g[2]), (cause_name(g[0]),)
    return None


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
    """-> (state, keys, why): state 'ok', 'missing', 'badkey', 'words'"""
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
        if vl in ("yes", "no", "si", "s\u00ec"):       # the sitting plan asks "si/no": his si is yes (declared, not an interpretation of prose)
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


def read(capture, statement=None, second=False):
    o = Out()
    try:
        raw = open(capture, "rb").read()
    except OSError as e:
        return o, result(o, "INVALID", "CAPTURE-UNREADABLE", why=str(e).replace(" ", "_"))
    text = raw.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    L = text.split("\n")
    cut = None
    if not text.endswith("\n"):
        cut = L[-1]
    L = L[:-1]

    def invalid(cause, **d):
        if second:
            return result(o, "STOP", "SECOND-INVALID " + cause, **d)
        return result(o, "INVALID", cause, **d)

    # row 0
    first = next((l for l in L if l.strip()), None)
    if first is None or not first.startswith("=== Aminds IMAGE: "):
        return o, invalid("CAPTURE-LATE")
    m = re.match(r"^=== Aminds IMAGE: (\S+) \[", first)
    if not m or m.group(1) != IMAGE:
        return o, invalid("WRONG-IMAGE", image=(m.group(1) if m else "?"))
    # row H
    for l in L:
        if l.startswith("[R0449] fb/audio init failed"):
            return o, result(o, "STOP", "INIT-FAILED")
        if l.startswith("*** R0449: the Kickstart stage STOPPED"):
            return o, result(o, "STOP", "STAGE-STOPPED")
    # row 1
    if cut is not None and cut.startswith("[R0449 KS] t="):
        return o, invalid("TRUNCATED")
    reqs = [i for i, l in enumerate(L) if l.startswith("[R0479] disk change requested: ")]
    names = [L[i][len("[R0479] disk change requested: "):] for i in reqs]
    if names != list(TITLES):
        return o, invalid("ORDER", chosen=len(names))
    # D-17 (Gate 4, 2026-12-04, changed AFTER the capture r0579_s1_f.log was seen, at his answer G4-1 "a: Correggi il lettore (Recommended)"; docs/gate4/): inside
    # each choice's window (its request to the next request) the loaded line comes first; a reset and the inserted line both follow it, in EITHER order (the drive
    # stays empty 100 fields after the menu closes, ADR-0071 Q2; a Ctrl-Amiga-Amiga inside them resets before "inserted"). A reset before the load is not read
    # (as at Gate 3): without a reset after the load the window is ORDER. The title's reset is the FIRST reset after its loaded line.
    rew_at = []
    for k, name in enumerate(TITLES):
        lo, hi = reqs[k], (reqs[k + 1] if k + 1 < len(reqs) else len(L))
        jl = next((i for i in range(lo + 1, hi) if L[i].startswith("[R0463] storage: loaded " + name + " ")), None)
        if jl is None:
            return o, invalid("ORDER", chosen=len(names))
        ji = next((i for i in range(jl + 1, hi) if L[i].startswith("[R0479] inserted: " + name + " - ")), None)
        jr = next((i for i in range(jl + 1, hi) if L[i].startswith(REWOUND)), None)
        if ji is None or jr is None:
            return o, invalid("ORDER", chosen=len(names))
        rew_at.append(jr)
    st_after = [int(STATUS.match(L[i]).group(1)) for i in range(rew_at[-1] + 1, len(L)) if STATUS.match(L[i])]
    if not st_after or max(st_after) < SOTA_STOP_S:
        return o, invalid("LAST-SCENE", last_t=(max(st_after) if st_after else 0))
    recs = [i for i, l in enumerate(L) if RING.match(l) and not l.startswith("[USBH] epst ")]
    cut_rec = cut is not None and (cut.startswith("[USBH] ") or "[USBH] ".startswith(cut) and len(cut) >= 2)
    last = recs[-1] if recs else -1
    sts = [i for i, l in enumerate(L) if i > last and STATUS.match(l)]
    idle = any(not any(RING.match(x) for x in L[a + 1:b]) for a, b in zip(sts, sts[1:]))
    if cut_rec or not idle:
        return o, invalid("LOG-NOT-DRAINED", status_after_last_record=len(sts))
    # row 2
    old = [l for l in L if l.startswith("[R0550] presented area:")]
    if old:
        return o, invalid("WRONG-IMAGE", image="R0550-line")
    boots = [l for l in L if l.startswith(PREFIX)]
    if not boots:
        return o, invalid("BOOT-LINE-MISSING")
    if len(boots) > 1:
        return o, invalid("BOOT-LINE-TWICE", count=len(boots))
    pb = parse_boot(boots[0])
    if pb is None:
        return o, invalid("BOOT-LINE-GRAMMAR")
    form, width, pitch, causes = pb
    o.say("boot line: form %s, granted width %d, pitch %d%s" % (form, width, pitch, (", causes " + "/".join(causes)) if causes else ""))
    if form == "WIDE" and width < C_W:
        return o, invalid("BOOT-LINE-GRAMMAR", width=width)
    # row 3
    S = [(i, l) for i, l in enumerate(L) if STATUS.match(l)]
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
    if S:
        i, l = S[-1]
        for nm, cause in (("fstall", "FSTALL"), ("fmis", "FMIS"), ("mix", "MIX")):
            v = field(l, nm)
            if v is None or v != 0:
                return o, result(o, "STOP", cause, line=i + 1)
    # D-16 (Gate 3, 2026-12-04): a window that holds a card load (a "[R0479] disk change requested:" or "[R0463] storage: loaded " line between the previous status
    # line and this one) carries the swap's designed stop (ADR-0071's consequences: "a 0.71 s freeze"; ADR-0086: "the load's stop (0.71-0.82 s). No field runs"; R0578's real capture r0578_s5_f.log
    # read ratio=87 and 86 on exactly its two swap windows). Its ratio is printed, not judged; a missing ratio is never excused.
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
        o.say("row 3: ratio below 100 in a window holding a card load (the swap's stop; D-16), not judged: " + ", ".join(excused))
    # row 4
    n_vals = [int(m.group(1)) for _, l in S for m in [re.search(r" flip: on n=(\d+)", l)] if m]
    n = next((x for x in n_vals if x != N_BUF), N_BUF if n_vals else 0)
    carried, decisive = None, set(WIDTH_KEYS)
    if form == "WIDE":
        if n != N_BUF:
            return o, result(o, "STOP", "WIDE-BUT-N4", n=n, width=width)
        if width > C_W:
            off = (width - C_W) / 2.0
            carried = "REPORTED WIDE-PADDED"
            decisive -= set(WB_KEYS)
            o.say("REPORTED WIDE-PADDED: %d unwritten columns at the right; the picture's centre %s columns left of the TV's" % (width - C_W, ("%g" % off)))
            carried_d = {"width": width, "pitch": pitch, "offset": "%g" % off}
        else:
            carried_d = {"width": width, "pitch": pitch}
    else:
        carried = "NOT WIDENED " + form
        decisive = set()
        carried_d = {"width": width, "pitch": pitch}
        o.say("NOT WIDENED: form %s, granted width %d, pitch %d (reported, never accepted by the session; the rest read as a regression boot)" % (form, width, pitch))

    def fin(verdict, cause, **d):
        dd = dict(carried_d); dd.update(d)
        if carried is None:
            return result(o, verdict, cause, **dd)
        if carried.startswith("NOT WIDENED"):
            return result(o, "NOT WIDENED", form + "; then " + verdict + ((" " + cause) if cause != "-" else ""), **dd)
        return result(o, carried + "; " + verdict, cause, **dd)

    # row 5
    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu]
    rw = [i for i, l in enumerate(L) if l.startswith(REWOUND)]
    T_of, base, seg, prev = {}, 0, 0, 0
    for i, l in leg:                      # the leg's time: t= restarts at a reset (none is expected before the first menu); the earlier segments' last t are added
        k = sum(1 for r in rw if r < i)
        if k != seg:
            base, seg = base + prev, k
        prev = int(STATUS.match(l).group(1))
        T_of[i] = base + prev
    first_bad = None
    for i, l in leg:
        lead, late = aw_lead_late(l)
        r = field(l, "ratio")
        thr = field(l, "throttled")
        if (lead is not None and lead < LEAD_MIN) or r != 100 or (thr is not None and thr != 0):
            first_bad = (T_of[i], lead, late, r)
            break
    for i, l in S:
        if i > menu:
            lead, late = aw_lead_late(l)
            if lead is not None and lead < LEAD_MIN:
                o.say("INFORMATION: after the menu opened, t=%s lead_min_us=%d late=%s (R-DM-PROBE-L, not judged)" % (STATUS.match(l).group(1), lead, late))
    if first_bad is not None:
        t, lead, late, r = first_bad
        if t <= ATTR_LAST_S:
            return o, fin("FAIL RULE-L", "window t=%d" % t, t=t, lead=lead, late=late, ratio=r)
        o.say("MA-1 (VA-9.4): before any remedy, ONE base reading is proposed to him (the image without R0579's change, Spooky Town >= 150 s, menu closed, this row)")
        return o, fin("FAIL RULE-L, NOT ATTRIBUTED", "window t=%d" % t, t=t, lead=lead, late=late, ratio=r)
    lastT = max(T_of.values()) if T_of else 0
    o.say("rule L: %d windows in the leg, through t=%d, none violated" % (len(leg), lastT))
    if lastT < LEG_LAST:
        if carried is None:
            return o, invalid("RULE-L-SHORT", leg_last=lastT)
        return o, fin("INVALID", "RULE-L-SHORT", leg_last=lastT)
    # row 6
    state, keys, why = read_statement(statement)
    if state in ("missing", "badkey"):
        o.say("statement: " + why)
        return o, fin("NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    if state == "words":
        o.say("statement: " + why)
        return o, fin("NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    # row 7
    for k, bad, cause in (("wb_bands_as_told", "no", "WB-BANDS"), ("wb_right_blue", "no", "WB-BLUE"), ("capricorn_as_told", "no", "CAPRICORN"),
                          ("sota_left_frame_whole", "no", "SOTA-LEFT")):
        if k in decisive and keys[k] == bad:
            return o, fin("PARTIAL", cause)
    if keys["right_strip_wrong"] == "yes":
        return o, fin("PARTIAL", "RIGHT-STRIP")
    # row 8
    for k, bad, cause in (("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"),
                          ("firmware_same", "no", "FW-CHANGED")):
        if keys[k] == bad:
            return o, fin("STOP", cause)
    return o, fin("PASS", "-", leg_last=lastT)


def selftest():
    ok = True
    for form, rx in FORMS:
        try:
            re.compile(rx)
        except re.error as e:
            print("[FAIL] form %s does not compile: %s" % (form, e)); ok = False
    st = read_statement(None)
    ok &= st[0] == "missing"
    print("[%s] read_s1.py selftest (the grammar compiles; a missing statement reads missing; the injected cases are inject_s1.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    args = [a for a in argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__); return 2
    o, res = read(args[0], args[1] if len(args) > 1 else None, "--second" in argv)
    print("\n".join(o.lines))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
