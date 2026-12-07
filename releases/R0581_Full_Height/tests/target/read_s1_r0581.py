#!/usr/bin/env python3
"""read_s1_r0581.py - R0581's FIRST reader of the sitting S1 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
(Recommended)"; specs/full_height.txt revision 3, section 7, DECLARED BEFORE ANY CAPTURE; docs/gate1/sitting_plan.txt revision 3). Model in force: Opus 5.5.
Written at Gate 3, before any capture of an R0581 image exists; R0580's read_s1_r0580.py shape, F only (no H boot unless FH-I.4 adds one; no P image, his "c").
The second reader, read_s1b_r0581.py, is written separately and shares no function with this one (inject_s1_r0581.py checks it); the two must agree to the digit
on every injected case (spec 7, 7.5).

ONE CAPTURE: kernel8-r0581-f, the shipped image: Spooky Town from the boot, menu closed, to t >= 365 s (rule L); then via the F12 menu State of the Art by
Ctrl-Amiga-Amiga; his keys (statement.txt).

THE ROWS, in the order they decide (spec 7.1: INVALID first, then STOP, then the grant, then rule L, then the statement; the FIRST that applies decides):
  2a the image identity line "=== Aminds IMAGE: <tag> [...] ===" exactly once and its tag r0581-f ...... INVALID NO-ID / TWO-ID / WRONG-IMAGE (tag=...)  [a banner of
     r0580-p or any P image is WRONG-IMAGE]
  H  (R0579's row H, carried by R0580) "[R0449] fb/audio init failed" STOP INIT-FAILED; "*** R0449: the Kickstart stage STOPPED (code N)" STOP DENISE-RING (N = 5,
     AM_ERROR_CAPACITY) or STAGE-STOPPED; a "rows_dropped=N" token, N != 0, STOP DENISE-RING. Read here: a halted board prints neither the boot line nor the leg.
  1  the capture is complete (INVALID, repeat once; a second invalid capture is a STOP: --second): TRUNCATED (the capture ends inside a status line); NOT-SPOOKY (the
     first "[R0463] storage: loaded " line is not Spooky Town's sha256); ORDER (exactly one choice, State of the Art: requested, then loaded, then BOTH "inserted" and
     a REWOUND in either order, R0579 D-17); LAST-SCENE (after State of the Art's reset a status line with t >= SOTA_STOP_S); LOG-NOT-DRAINED (R0576's drain rule:
     after the last [USBH] ring record, epst aside, two status lines with no ring record between them; a capture cut inside a ring record is not drained)
  2  the boot line present exactly once, prefix "[R0581] presented area: ", in FH-6.2's grammar (granted width, height and pitch present) ... INVALID
     BOOT-LINE-MISSING / BOOT-LINE-TWICE / BOOT-LINE-GRAMMAR; another release's "presented area:" line WRONG-IMAGE (tag=<R0579|R0580|R0550>-line); the in-force count
     not min(5, virt_h // granted height) (a count of 0 aside: row 3's FLIP-OFF) ....... INVALID MALFORMED  [spec 7.1 row 4c names the check, 7.5 I-MALFORMED its
     INVALID verdict; read here, with the other INVALID rows, G3 reader note RN-1]
  3  STOP (send the capture, do not repeat): FATAL; WARNING; throttled != 0x00000000 at t >= 35; " flip: refused", " flip: torn", " flip: off"; the boot line's
     "in force: ..., 0 buffers" (FLIP-OFF: the flip core must never end off); fstall, fmis, mix not all 0 on the last status line; ratio < 100 on a status line with
     t > 30, EXCEPT the status line closing a window that holds a card load (R0579 D-16)
  4  THE GRANT (the boot line): the TALL form with granted width 784, height 572, " flip: on n=5" ...... continue
  4a the TALL form and n != 5 at ANY granted size (read BEFORE 4b) .................................... STOP TALL-BUT-N4
  4b the TALL form, granted width > 784 or height > 572, n = 5 ......................................... REPORTED TALL-PADDED (off_x, off_y: half the unwritten
     columns / rows, the picture's centre moved by them); the picture keys are read but not decisive; the verdict carries the report
  4c a FELL-BACK form (784 x 512 with the tall cause, MID, STD, a narrow form; G3 F-2: the narrow TALL forms 672 x 572 and 640 x 572 are narrow forms) ... NOT TALLER,
     reported, never accepted: cause = the form and the tall request's cause with its digits; CONFIG-LINE-ABSENT-OR-NOT-HONOURED is added ONLY when the tall cause
     reads virt_h=2560 with 4 buffers and its printed height is 572 or absent (m-R2-2); a SHORT-HEIGHT cause (geom_tall 3, or the UNDERGRANT form with ", height=<h>")
     is GEOMETRY. The height keys (sota_top_as_told, sota_bottom_as_told, lastline_notch_wrong) are not decisive under NOT TALLER (no height judgement); the rest
     reads as a regression boot (menu_centred_as_told decisive, row 8 decisive).
  5  RULE L (R0580's row 6S): the status lines from the boot to the FIRST "[R0564] menu opened" with t <= 365 (LEG_END_S): every window lead_min_us >= -5,000,
     ratio = 100, throttled 0 from t = 35. The FIRST violated window decides: FAIL RULE-L, printed BESIDE the base's lead and late for the same window (the base:
     R0580's r0580_s2_f.log, FIRST leg only, banner to the first "menu opened", NUL bytes stripped, sha256 pinned) and check_cck_structure.sh's verdict (--cck). A
     base absent or with another sha256: BASE-ABSENT in the cause (the violation printed without a base) or, with no violation, the verdict BASE-ABSENT (never a PASS).
     No violation and the leg lacks a window at t = 10, 120 or 350 or does not reach t = 365: INVALID RULE-L-SHORT. Windows after t = 365 or after the menu opens:
     information only.
  6  the statement: absent, a key missing, an unknown key or a one-word value outside yes/no/si: NO-STATEMENT; prose in place of a key: NEEDS-KEY
  7  PARTIAL: sota_top_as_told no (SOTA-TOP), sota_bottom_as_told no (SOTA-BOTTOM), menu_centred_as_told no (MENU), lastline_notch_wrong yes (NOTCH)
  8  STOP / not read: picture_sound_usual no, stutter_or_flashing_seen yes, tearing_seen yes, firmware_same no
  9  PASS

THE SITTING S2 (--s2; Gate 3 ROUND 2, his "Q-1 (b) alleggerisci": "una seconda seduta lo legge"; docs/gate3/round2_design.txt section 6; written before any
capture of the round-2 image exists): ONE capture, kernel8-r0581-f2: Spooky Town from the boot, menu closed, to t >= 365 (the run sheet says 390); no State of
the Art. The rows are S1's with these differences, and only these:
  2a the tag is r0581-f2 (S2_TAG); S1's image r0581-f under --s2 is WRONG-IMAGE (tag=r0581-f), and an S2 capture read without --s2 is WRONG-IMAGE (tag=r0581-f2)
  1  ORDER and LAST-SCENE do not apply (no State of the Art step); a disk change after the leg is printed as INFORMATION, never judged (one inside the leg needs
     the menu, which ends the leg: row 5's RULE-L-SHORT); TRUNCATED, NOT-SPOOKY and LOG-NOT-DRAINED as S1
  4  the grant as S1 (STOP TALL-BUT-N4, REPORTED TALL-PADDED, NOT TALLER), but no picture key exists to be decisive
  6  the statement's keys are S2_KEYS, the four health keys (tearing_seen, picture_sound_usual, stutter_or_flashing_seen, firmware_same); S1's picture keys are
     unknown keys there (BADKEY)
  7  does not apply (no picture key)
  rows H, 2, 3, 5 (rule L against the same base, R0580's F first leg), 8 and 9: as S1.

Output: detail lines, then exactly one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>".
Usage: python3 -I -B read_s1_r0581.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE] [--s2]
       python3 -I -B read_s1_r0581.py --selftest
"""
import hashlib
import os
import re
import sys

TAG = "r0581-f"
S2_TAG = "r0581-f2"             # Gate 3 round 2: the second image's own tag (build_r0581_images.sh R0581_NAME), read with --s2
BASE_LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "r0580_s2_f.log")   # F-9, his "a: copialo nella release": a byte-identical copy of logs/r0580_s2_f.log
BASE_SHA = "acce9be021ef5f13feb7fc73599f82eb724a7e64a8dadf13f45ace3b4a6eb962"   # spec 2 / 7.1 row 5 (prefix acce9be021ef5f13); the raw file's sha256
SPOOKY_SHA = "df13516d7e994d8d8c5cfb3a3c8c054be40874cfbb4eaff8634ba48d34f65e6a"   # spooky_town_fixed.adf = the card's Wb13_1.adf (R0580 t_p_source.txt)
SOTA = "State of the Art (Spaceballs).adf"
SOTA_STOP_S = 120               # sitting plan step c (the scene, two minutes) and step d's wait read by the drain rule; the run sheet names it
LEAD_MIN = -5000
LEG_END_S = 365
LEG_NEED = (10, 120, 350)
THR_FROM_S = 35
RATIO_FROM_S = 30
TALL_W, TALL_H, N_BUF = 784, 572, 5
CAPACITY_CODE = 5
KEYS = ("sota_top_as_told", "sota_bottom_as_told", "menu_centred_as_told", "lastline_notch_wrong", "tearing_seen", "picture_sound_usual",
        "stutter_or_flashing_seen", "firmware_same")
HEIGHT_KEYS = ("sota_top_as_told", "sota_bottom_as_told", "lastline_notch_wrong")
PICTURE_KEYS = HEIGHT_KEYS + ("menu_centred_as_told",)
S2_KEYS = ("tearing_seen", "picture_sound_usual", "stutter_or_flashing_seen", "firmware_same")   # --s2: the health keys only (row 6)

PREFIX = "[R0581] presented area: "
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
REWOUND = "[R0449 KS] MACHINE TIME REWOUND (reset)"
MENU_OPEN = "[R0564] menu opened"
RING_NAMES = ("up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown")
RING = re.compile(r"^\[USBH\] (?:%s) t=\d+" % "|".join(RING_NAMES))

# FH-6.2's grammar, spelled from the ratified text (the rectangle's words are the constants' values; the grant's digits are captured)
_W_TALL = r"machine data to period 907, then the next row's periods 0\.\.29, periods 938\.\.969 black: horizontal blanking, AHRM node004C; line 312 has no tail: no row follows it in its field; vertical blanking above line 29, AHRM node0085\)"
_W_512 = r"the AHRM's unblanked band \(node004C\), the standard window centred; machine data to period 907, then the next row's periods 0\.\.29, periods 938\.\.969 black: horizontal blanking, AHRM node004C\)"
_GRANT = r"granted width=(\d+), height=(\d+), pitch=(\d+)"
_TAIL = r"(; the 640 x 512, 3072-row request was also refused, 1024 rows requested)?; in force: virt_h=(\d+), (\d+) buffers$"
_TC = (r"the 784 x 572 request was (?:(refused)|granted virt_h=(\d+), (\d+) buffers(?:, height=(\d+))?|granted height=(\d+), a frame shorter than 572 rows "
       r"\(virt_h=(\d+), (\d+) buffers\))")


def _c512(w):
    return r"(?:the firmware granted virt_h=(\d+) for %d x 512, (\d+) buffers|the %d x 512 request was (refused))" % (w, w)


def _narrow(w, hs):
    return r"the firmware granted width=(\d+) for the %d x (%s) request; " % (w, hs)


FORMS = (   # (name, header height, regex after the prefix)
    ("WIDE", r"784 x (?:572 \(periods 186\.\.969, lines 29\.\.312 and 2 black lines; " + _W_TALL + r"|512 \(periods 186\.\.969, lines 44\.\.299; " + _W_512 + ")"
     r"(?:; |: " + _TC + r"; 784 x 512 requested again; )" + _GRANT + _TAIL),
    ("MID", r"672 x (?:572 \(periods 242\.\.913, lines 29\.\.312 and 2 black lines|512 \(periods 242\.\.913, lines 44\.\.299); the previous rectangle, ADR-0058 A3\): (?:" + _TC + "; )?"
     r"(?:" + _c512(784) + r"; 672 x 512 requested again; |" + _narrow(784, "572|512") + ")" + _GRANT + _TAIL),
    ("STD", r"640 x (?:512 \(periods 258\.\.897, the standard window only|572 \(periods 258\.\.897, lines 29\.\.312 and 2 black lines; the standard window's columns only)\): (?:" + _TC
     + "; )?(?:" + _c512(784) + "; " + _c512(672) + r"; 640 x 512 requested again; |" + _c512(784) + "; " + _narrow(672, "512") + "|" + _narrow(784, "572|512") + ")"
     + _GRANT + _TAIL),
)


def parse_boot(line):
    """-> dict or None. Keys: form, hdr_h, width, height, pitch, virt_h, nbuf, rereq, tall_cause (None | 'refused' | 'under' | 'short'), tc (digits), causes,
    narrow (the granted narrow width or None)"""
    if not line.startswith(PREFIX):
        return None
    body = line[len(PREFIX):]
    for name, rx in FORMS:
        m = re.match(rx, body)
        if not m:
            continue
        d = {"form": name, "hdr_h": int(re.match(r"\d+ x (\d+) ", body).group(1))}
        gr = re.search(_GRANT + _TAIL, body)
        d["width"], d["height"], d["pitch"] = int(gr.group(1)), int(gr.group(2)), int(gr.group(3))
        d["rereq"] = gr.group(4) is not None
        d["virt_h"], d["nbuf"] = int(gr.group(5)), int(gr.group(6))
        tc = re.search(_TC, body)
        if tc is None:
            d["tall_cause"], d["tc"] = None, {}
        elif tc.group(1):
            d["tall_cause"], d["tc"] = "refused", {}
        elif tc.group(2):
            d["tall_cause"] = "under"
            d["tc"] = {"t_virt_h": int(tc.group(2)), "t_nbuf": int(tc.group(3))}
            if tc.group(4):
                d["tc"]["t_height"] = int(tc.group(4))
        else:
            d["tall_cause"] = "short"
            d["tc"] = {"t_height": int(tc.group(5)), "t_virt_h": int(tc.group(6)), "t_nbuf": int(tc.group(7))}
        nw = re.search(r"the firmware granted width=(\d+) for the ", body)
        d["narrow"] = int(nw.group(1)) if nw else None
        d["causes"] = len(re.findall(r"the firmware granted virt_h=\d+ for \d+ x 512|the \d+ x 512 request was refused", body))
        return d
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


def load_base(path):
    """-> ({t: (lead, late)} of the base's FIRST leg, None) or (None, why)"""
    try:
        raw = open(path, "rb").read()
    except OSError:
        return None, "absent"
    if hashlib.sha256(raw).hexdigest() != BASE_SHA:
        return None, "sha256 differs"
    L = raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")
    win = {}
    for l in L:
        if l.startswith(MENU_OPEN):
            break
        m = STATUS.match(l)
        if m:
            win[int(m.group(1))] = aw_lead_late(l)
    return win, None


class Out:
    def __init__(self):
        self.lines = []

    def say(self, s):
        self.lines.append(s)


def result(o, verdict, cause, **digits):
    d = " ".join("%s=%s" % (k, digits[k]) for k in sorted(digits))
    o.say("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (verdict, cause, d if d else "-"))
    return verdict, cause, digits


def read_statement(path, want=KEYS):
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
        if k not in want:
            bad.append(k); continue
        vl = v.lower()
        if vl in ("yes", "no", "si", "sì", "si'"):
            keys[k] = "no" if vl == "no" else "yes"
        elif len(vl.split()) >= 2:
            words.append(k)
        else:
            bad.append("%s: %s" % (k, v))
    missing = [k for k in want if k not in keys and k not in words]
    if bad:
        return "badkey", keys, "outside the fixed words: " + ", ".join(bad)
    if missing:
        return "missing", keys, "keys missing: " + ", ".join(missing)
    if words:
        return "words", keys, "prose in place of a key: " + ", ".join(words)
    return "ok", keys, ""


def read(capture, statement=None, second=False, cck="NOT-GIVEN", base=BASE_LOG, s2=False):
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

    # row 2a: the identity line
    ids = [l for l in L if l.startswith("=== Aminds IMAGE: ")]
    if not ids:
        return o, invalid("NO-ID")
    if len(ids) > 1:
        return o, invalid("TWO-ID", count=len(ids))
    m = BANNER.match(ids[0])
    tag = m.group(1) if m else "?"
    if tag != (S2_TAG if s2 else TAG):
        return o, invalid("WRONG-IMAGE", tag=tag)
    # row H
    for l in L:
        if l.startswith("[R0449] fb/audio init failed"):
            return o, result(o, "STOP", "INIT-FAILED")
        ms = re.match(r"^\*\*\* R0449: the Kickstart stage STOPPED \(code (\d+)\)", l)
        if ms:
            return o, result(o, "STOP", "DENISE-RING" if int(ms.group(1)) == CAPACITY_CODE else "STAGE-STOPPED", code=ms.group(1))
    for l in L:
        rd = field(l, "rows_dropped")
        if rd is not None and rd != 0:
            return o, result(o, "STOP", "DENISE-RING", rows_dropped=rd)
    S = [(i, l) for i, l in enumerate(L) if STATUS.match(l)]
    # row 1
    if cut is not None and cut.startswith("[R0449 KS] t="):
        return o, invalid("TRUNCATED")
    ld = next((l for l in L if l.startswith("[R0463] storage: loaded ")), None)
    if ld is None or ("sha256=" + SPOOKY_SHA) not in ld:
        return o, invalid("NOT-SPOOKY")
    reqs = [i for i, l in enumerate(L) if l.startswith("[R0479] disk change requested: ")]
    names = [L[i][len("[R0479] disk change requested: "):] for i in reqs]
    if s2:
        if names:   # S2 has no State of the Art step: ORDER and LAST-SCENE do not apply; a change needs the menu, which ends the leg (row 5)
            o.say("INFORMATION (S2): %d disk change(s) requested (%s), not judged" % (len(names), ", ".join(names)))
    else:
        if names != [SOTA]:
            return o, invalid("ORDER", chosen=len(names))
        lo = reqs[0]
        jl = next((i for i in range(lo + 1, len(L)) if L[i].startswith("[R0463] storage: loaded " + SOTA + " ")), None)
        if jl is None:
            return o, invalid("ORDER", chosen=1)
        ji = next((i for i in range(jl + 1, len(L)) if L[i].startswith("[R0479] inserted: " + SOTA + " - ")), None)
        jr = next((i for i in range(jl + 1, len(L)) if L[i].startswith(REWOUND)), None)
        if ji is None or jr is None:
            return o, invalid("ORDER", chosen=1)
        st_after = [int(STATUS.match(L[i]).group(1)) for i in range(jr + 1, len(L)) if STATUS.match(L[i])]
        if not st_after or max(st_after) < SOTA_STOP_S:
            return o, invalid("LAST-SCENE", last_t=(max(st_after) if st_after else 0))
    recs = [i for i, l in enumerate(L) if RING.match(l) and not l.startswith("[USBH] epst ")]
    cut_rec = cut is not None and (cut.startswith("[USBH] ") or ("[USBH] ".startswith(cut) and len(cut) >= 2))
    last = recs[-1] if recs else -1
    sts = [i for i, l in enumerate(L) if i > last and STATUS.match(l)]
    idle = any(not any(RING.match(x) for x in L[a + 1:b]) for a, b in zip(sts, sts[1:]))
    if cut_rec or not idle:
        return o, invalid("LOG-NOT-DRAINED", status_after_last_record=len(sts))
    # row 2: the boot line
    for l in L:
        mo = re.match(r"^\[(R\d{4})\] presented area:", l)
        if mo and mo.group(1) != "R0581":
            return o, invalid("WRONG-IMAGE", tag=mo.group(1) + "-line")
    boots = [l for l in L if l.startswith(PREFIX)]
    if not boots:
        return o, invalid("BOOT-LINE-MISSING")
    if len(boots) > 1:
        return o, invalid("BOOT-LINE-TWICE", count=len(boots))
    pb = parse_boot(boots[0])
    if pb is None:
        return o, invalid("BOOT-LINE-GRAMMAR")
    if pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None and (pb["width"] < TALL_W or pb["height"] < TALL_H):
        return o, invalid("BOOT-LINE-GRAMMAR", width=pb["width"], height=pb["height"])
    if pb["nbuf"] != 0 and pb["nbuf"] != min(N_BUF, pb["virt_h"] // max(pb["height"], 1)):
        return o, invalid("MALFORMED", nbuf=pb["nbuf"], virt_h=pb["virt_h"], height=pb["height"])
    o.say("boot line: form %s, header height %d, granted width %d, height %d, pitch %d, in force virt_h=%d, %d buffers, tall cause %s"
          % (pb["form"], pb["hdr_h"], pb["width"], pb["height"], pb["pitch"], pb["virt_h"], pb["nbuf"], pb["tall_cause"]))
    # row 3
    for i, l in enumerate(L):
        if "FATAL" in l:
            return o, result(o, "STOP", "FATAL", line=i + 1)
        if "WARNING" in l:
            return o, result(o, "STOP", "WARNING", line=i + 1)
    for i, l in S:
        t = int(STATUS.match(l).group(1))
        thr = field(l, "throttled")
        if t >= THR_FROM_S and thr is not None and thr != 0:
            return o, result(o, "STOP", "THROTTLED", line=i + 1)
        if " flip: refused" in l:
            return o, result(o, "STOP", "FLIP-REFUSED", line=i + 1)
        if " flip: torn" in l:
            return o, result(o, "STOP", "FLIP-TORN", line=i + 1)
        if " flip: off" in l:
            return o, result(o, "STOP", "FLIP-OFF", line=i + 1)
    if pb["nbuf"] == 0:
        return o, result(o, "STOP", "FLIP-OFF", nbuf=0)
    if S:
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
        if t > RATIO_FROM_S and (r is None or r < 100):
            return o, result(o, "STOP", "RATIO", line=i + 1, t=t)
    if excused:
        o.say("row 3: ratio below 100 in a window holding a card load (R0579 D-16), not judged: " + ", ".join(excused))
    # row 4: the grant
    n_vals = [int(mm.group(1)) for _, l in S for mm in [re.search(r" flip: on n=(\d+)", l)] if mm]
    nb = next((x for x in n_vals if x != N_BUF), N_BUF if n_vals else 0)
    carried, decisive = None, (set() if s2 else set(PICTURE_KEYS))
    cd = {"width": pb["width"], "height": pb["height"]}
    tall_form = pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None
    if tall_form:
        if nb != N_BUF:
            return o, result(o, "STOP", "TALL-BUT-N4", n=nb, width=pb["width"], height=pb["height"])
        if pb["width"] > TALL_W or pb["height"] > TALL_H:
            carried = "REPORTED TALL-PADDED"
            decisive = set()
            cd["off_x"] = "%g" % ((pb["width"] - TALL_W) / 2.0)
            cd["off_y"] = "%g" % ((pb["height"] - TALL_H) / 2.0)
            o.say("REPORTED TALL-PADDED (row 4b): %d unwritten columns at the right, %d unwritten rows at the bottom; the picture's centre moves by %s, %s"
                  % (pb["width"] - TALL_W, pb["height"] - TALL_H, cd["off_x"], cd["off_y"]))
    else:
        fname = pb["form"] + ("-NARROW" if pb["narrow"] is not None else "") + ("-572" if pb["hdr_h"] == TALL_H else "")
        tcs = {None: "NO-TALL-CAUSE", "refused": "TALL-REFUSED", "under": "TALL-UNDERGRANT", "short": "GEOMETRY"}[pb["tall_cause"]]
        if pb["tall_cause"] == "under" and "t_height" in pb["tc"] and pb["tc"]["t_height"] != TALL_H:
            tcs = "GEOMETRY"
        if (pb["tall_cause"] == "under" and pb["tc"].get("t_virt_h") == 2560 and pb["tc"].get("t_nbuf") == 4
                and pb["tc"].get("t_height", TALL_H) == TALL_H):
            tcs += "; CONFIG-LINE-ABSENT-OR-NOT-HONOURED"
        carried = "NOT TALLER"
        decisive = set() if s2 else {"menu_centred_as_told"}
        cd.update(pb["tc"])
        cd["form"] = fname
        cd["why"] = tcs.split(";")[0]
        o.say("NOT TALLER: form %s, cause %s (row 4c; reported, never accepted by the session; the picture stays 256 lines and the question returns to him)"
              % (fname, tcs))
        carried_cause = fname + "; " + tcs

    def fin(verdict, cause, **d):
        dd = dict(cd); dd.update(d)
        if carried is None:
            return result(o, verdict, cause, **dd)
        if carried == "NOT TALLER":
            return result(o, "NOT TALLER", carried_cause + "; then " + verdict + ((" " + cause) if cause != "-" else ""), **dd)
        return result(o, carried + "; " + verdict, cause, **dd)

    # row 5: rule L
    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))
    leg = [(i, l) for i, l in S if i < menu and int(STATUS.match(l).group(1)) <= LEG_END_S]
    bwin, bwhy = load_base(base)
    first_bad = None
    for i, l in leg:
        t = int(STATUS.match(l).group(1))
        lead, late = aw_lead_late(l)
        r = field(l, "ratio")
        thr = field(l, "throttled")
        if (lead is not None and lead < LEAD_MIN) or r != 100 or (t >= THR_FROM_S and thr is not None and thr != 0):
            first_bad = (t, lead, late, r)
            break
    for i, l in S:
        t = int(STATUS.match(l).group(1))
        if i > menu or (i < menu and t > LEG_END_S):
            lead, late = aw_lead_late(l)
            if lead is not None and lead < LEAD_MIN:
                o.say("INFORMATION: t=%d lead_min_us=%d late=%s %s (not judged)" % (t, lead, late, "after the menu opened" if i > menu else "after the leg"))
    if first_bad is not None:
        t, lead, late, r = first_bad
        if bwin is None:
            o.say("rule L: the base %s is %s: the violation is printed without a base" % (base, bwhy))
            return o, fin("FAIL RULE-L", "window t=%d; BASE-ABSENT; structure %s" % (t, cck), t=t, lead=lead, late=late, ratio=r)
        bl, bt = bwin.get(t, (None, None))
        o.say("rule L: window t=%d lead_min_us=%s late=%s ratio=%s; the base (R0580 F, first leg) at t=%d: lead_min_us=%s late=%s; check_cck_structure.sh %s"
              % (t, lead, late, r, t, bl, bt, cck))
        return o, fin("FAIL RULE-L", "window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck), t=t, lead=lead, late=late, ratio=r,
                      base_lead=bl, base_late=bt)
    ts = [int(STATUS.match(l).group(1)) for _, l in leg]
    lastT = max(ts, default=0)
    o.say("rule L: %d windows in the leg, through t=%d, none violated" % (len(leg), lastT))
    if lastT < LEG_END_S or any(x not in ts for x in LEG_NEED):
        if carried is None:
            return o, invalid("RULE-L-SHORT", leg_last=lastT)
        return o, fin("INVALID", "RULE-L-SHORT", leg_last=lastT)
    if bwin is None:
        o.say("rule L held, but the base %s is %s: never a PASS" % (base, bwhy))
        return o, fin("BASE-ABSENT", bwhy.replace(" ", "-"), leg_last=lastT)
    # row 6
    state, keys, why = read_statement(statement, S2_KEYS if s2 else KEYS)
    if state in ("missing", "badkey"):
        o.say("statement: " + why)
        return o, fin("NO-STATEMENT", "BADKEY" if state == "badkey" else "MISSING")
    if state == "words":
        o.say("statement: " + why)
        return o, fin("NEEDS-KEY", why.split(": ", 1)[1].split(",")[0])
    # row 7
    for k, bad, cause in (("sota_top_as_told", "no", "SOTA-TOP"), ("sota_bottom_as_told", "no", "SOTA-BOTTOM"), ("menu_centred_as_told", "no", "MENU"),
                          ("lastline_notch_wrong", "yes", "NOTCH")):
        if k in decisive and keys[k] == bad:
            return o, fin("PARTIAL", cause)
    nd = [] if s2 else [k for k in PICTURE_KEYS if k not in decisive]   # S2: no picture key (row 7 does not apply)
    if nd:
        o.say("not decisive under %s: %s" % (carried, ", ".join("%s=%s" % (k, keys[k]) for k in nd)))
    # row 8
    for k, bad, cause in (("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"),
                          ("firmware_same", "no", "FW-CHANGED")):
        if keys[k] == bad:
            return o, fin("STOP", cause)
    return o, fin("PASS", "-", leg_last=lastT)


def selftest():
    ok = True
    tall = ("[R0581] presented area: 784 x 572 (periods 186..969, lines 29..312 and 2 black lines; machine data to period 907, then the next row's periods 0..29, "
            "periods 938..969 black: horizontal blanking, AHRM node004C; line 312 has no tail: no row follows it in its field; vertical blanking above line 29, "
            "AHRM node0085); granted width=784, height=572, pitch=3136; in force: virt_h=3000, 5 buffers")
    p = parse_boot(tall)
    ok &= p is not None and p["form"] == "WIDE" and p["hdr_h"] == 572 and p["height"] == 572 and p["tall_cause"] is None and p["nbuf"] == 5
    ok &= parse_boot(tall.replace("height=572, ", "")) is None
    ok &= parse_boot(tall.replace("[R0581]", "[R0579]")) is None
    ok &= read_statement(None)[0] == "missing"
    ok &= S2_TAG != TAG and set(S2_KEYS) < set(KEYS) and not (set(S2_KEYS) & set(PICTURE_KEYS))
    b, why = load_base(BASE_LOG)
    ok &= b is not None and b.get(10) == (-1226, 43) and b.get(120) == (-872, 51)
    print("[%s] read_s1_r0581.py selftest (the TALL line parses, without its height it does not, the old prefix does not; a missing statement reads missing; "
          "the base's first leg reads t=10 -1226/43 and t=120 -872/51; S2's tag differs from S1's and its keys are the health keys only; "
          "the injected cases are inject_s1_r0581.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    opts, args, k = {}, [], 1
    while k < len(argv):
        a = argv[k]
        if a in ("--cck", "--base"):
            opts[a] = argv[k + 1]; k += 2; continue
        if a in ("--second", "--s2"):
            opts[a] = True; k += 1; continue
        args.append(a); k += 1
    if not args:
        print(__doc__); return 2
    o, res = read(args[0], args[1] if len(args) > 1 else None, "--second" in opts, opts.get("--cck", "NOT-GIVEN"), opts.get("--base", BASE_LOG), "--s2" in opts)
    print("\n".join(o.lines))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
