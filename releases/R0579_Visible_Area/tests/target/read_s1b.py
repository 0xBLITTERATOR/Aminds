#!/usr/bin/env python3
"""read_s1b.py - R0579's SECOND reader of the sitting S1 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt 7).
Model in force: Opus 5.5. Written at Gate 3, before any capture, SEPARATELY from read_s1.py: it imports nothing of it and shares no function with it (inject_s1.py checks
both, and that neither names the other). Its method differs on purpose: ONE pass over the capture collects the facts (a small record per line kind), the boot line is cut
by its literal fragments with str methods (no regular expression for it), the statement is read by a table, and the rows are then decided in spec 7.1's order (with the
row H read where read_s1.py's docstring declares it). The two must agree to the digit on every injected case (inject_s1.py).

Row 1's ORDER (D-17, Gate 4, 2026-12-04; CHANGED AFTER THE CAPTURE r0579_s1_f.log WAS SEEN, at his answer G4-1 "a: Correggi il lettore (Recommended)",
docs/gate4/risposte_ordine.md): the three requests in the sheet's order; inside each choice's window (its request to the next request) the loaded line for its
name, no reset between the request and that line, then a reset and the inserted line for its name, in EITHER order (the drive stays empty 100 fields after the
menu closes, ADR-0071 Q2, and a Ctrl-Amiga-Amiga inside them resets before "inserted"). A reset before the load is not read (as at Gate 3): alone it is ORDER
(no reset after the load); followed by one after the load, that one counts. The title's reset is the FIRST reset after its loaded line; LAST-SCENE reads the status lines after State of the Art's. (Gate 3's rule wanted "inserted" first.)

Output: detail lines, then exactly one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>".
Usage: python3 -I -B read_s1b.py <capture.log> [<statement.txt>] [--second]      python3 -I -B read_s1b.py --selftest
"""
import sys

WIDTH_WANTED = 784          # C_W (A5, W-a)
BUFFERS = 5
FLOOR_US = -5000
LEG_THROUGH = 125
ATTRIBUTABLE_UNTIL = 55
RATIO_AFTER = 30
NAME = "r0579-f"
CHOICES = ["Wb13_mio.adf", "Capricorn One (Cydonia).adf", "State of the Art (Spaceballs).adf"]
LAST_SCENE_T = 180          # step d lasts three minutes after the reset (the sitting plan's DURATA)
ANSWER_KEYS = ["wb_bands_as_told", "wb_right_blue", "capricorn_as_told", "sota_left_frame_whole", "right_strip_wrong", "tearing_seen", "picture_sound_usual",
               "stutter_or_flashing_seen", "firmware_same"]
YES_WORDS = {"yes", "si", "s\u00ec"}       # his sitting answers are si/no (docs/gate1/sitting_plan.txt); yes is the key file's word
RECORD_WORDS = {"up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown"}

BOOT = "[R0579] presented area: "
WIDE_TEXT = ("784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, then the next "
             "row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C); ")
MID_TEXT = "672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): "
STD_TEXT = "640 x 512 (periods 258..897, the standard window only): "


def digits(s):
    return s != "" and all(c in "0123456789" for c in s)


def take_num(s):
    """leading decimal of s -> (int, rest) or (None, s)"""
    k = 0
    while k < len(s) and s[k] in "0123456789":
        k += 1
    return (int(s[:k]), s[k:]) if k else (None, s)


def eat(s, lit):
    return s[len(lit):] if s.startswith(lit) else None


def eat_grant(s):
    """'granted width=W, pitch=P' -> (W, P, rest) or None"""
    s = eat(s, "granted width=")
    if s is None:
        return None
    w, s = take_num(s)
    s = eat(s, ", pitch=") if w is not None else None
    if s is None:
        return None
    p, s = take_num(s)
    return None if p is None else (w, p, s)


def eat_cause(s, w):
    """one fall-back cause for the width w -> (kind, rest) or None"""
    r = eat(s, "the %d x 512 request was refused" % w)
    if r is not None:
        return "REFUSED", r
    r = eat(s, "the firmware granted virt_h=")
    if r is None:
        return None
    v, r = take_num(r)
    r = eat(r, " for %d x 512, " % w) if v is not None else None
    if r is None:
        return None
    nb, r = take_num(r)
    r = eat(r, " buffers") if nb is not None else None
    return None if r is None else ("SHORT", r)


def eat_narrow(s, w):
    r = eat(s, "the firmware granted width=")
    if r is None:
        return None
    gw, r = take_num(r)
    r = eat(r, " for the %d x 512 request; pitch=" % w) if gw is not None else None
    if r is None:
        return None
    p, r = take_num(r)
    return None if p is None else (gw, p, r)


def eat_tail(s):
    """the optional re-request clause, then '; in force: virt_h=V, N buffers' and the end"""
    r = eat(s, "; the 640 x 512, ")
    if r is not None:
        a, r = take_num(r)
        r = eat(r, "-row request was also refused, ") if a is not None else None
        if r is None:
            return False
        b, r = take_num(r)
        r = eat(r, " rows requested") if b is not None else None
        if r is None:
            return False
        s = r
    r = eat(s, "; in force: virt_h=")
    if r is None:
        return False
    v, r = take_num(r)
    r = eat(r, ", ") if v is not None else None
    if r is None:
        return False
    n, r = take_num(r)
    return n is not None and r == " buffers"


def cut_boot(line):
    """-> dict(form, width, pitch) or None"""
    s = eat(line, BOOT)
    if s is None:
        return None
    r = eat(s, WIDE_TEXT)
    if r is not None:
        g = eat_grant(r)
        return {"form": "WIDE", "width": g[0], "pitch": g[1]} if g and eat_tail(g[2]) else None
    r = eat(s, MID_TEXT)
    if r is not None:
        nr = eat_narrow(r, 784)
        if nr:
            return {"form": "MID-NARROW", "width": nr[0], "pitch": nr[1]} if eat_tail(nr[2]) else None
        c = eat_cause(r, 784)
        if not c:
            return None
        r2 = eat(c[1], "; 672 x 512 requested again; ")
        g = eat_grant(r2) if r2 is not None else None
        return {"form": "MID-" + c[0], "width": g[0], "pitch": g[1]} if g and eat_tail(g[2]) else None
    r = eat(s, STD_TEXT)
    if r is None:
        return None
    nr = eat_narrow(r, 784)
    if nr:
        return {"form": "STD-NARROW", "width": nr[0], "pitch": nr[1]} if eat_tail(nr[2]) else None
    c1 = eat_cause(r, 784)
    if not c1:
        return None
    r = eat(c1[1], "; ")
    if r is None:
        return None
    nr = eat_narrow(r, 672)
    if nr:
        return {"form": "STD-NARROW-MID", "width": nr[0], "pitch": nr[1]} if eat_tail(nr[2]) else None
    c2 = eat_cause(r, 672)
    if not c2:
        return None
    r = eat(c2[1], "; 640 x 512 requested again; ")
    g = eat_grant(r) if r is not None else None
    return {"form": "STD-2", "width": g[0], "pitch": g[1]} if g and eat_tail(g[2]) else None


def status_values(line):
    """the tokens of a status line by splitting on spaces: name -> text (the first occurrence), plus the aw block's lead and late, and the flip block's n"""
    toks = line.split(" ")
    first = {}
    aw_lead, aw_late, flip_n, flip_state = None, None, None, None
    for k, tk in enumerate(toks):
        if "=" in tk:
            a, b = tk.split("=", 1)
            first.setdefault(a, b)
            if a == "lead_min_us":
                aw_lead = b
                if k + 1 < len(toks) and toks[k + 1].startswith("late="):
                    aw_late = toks[k + 1][5:]
        if tk == "flip:" and k + 1 < len(toks):
            nxt = toks[k + 1]
            if nxt in ("refused", "torn"):
                flip_state = nxt
            elif nxt == "on" and k + 2 < len(toks) and toks[k + 2].startswith("n="):
                flip_state, flip_n = "on", toks[k + 2][2:]
    return first, aw_lead, aw_late, flip_n, flip_state


def collect(lines):
    """ONE pass: every fact the rows read"""
    f = {"banner": None, "halt": None, "boots": [], "old": False, "status": [], "reqs": [], "loaded": [], "inserted": [], "resets": [], "menu": None,
         "bad_words": None, "records": []}
    for i, l in enumerate(lines):
        if f["banner"] is None and l.strip():
            f["banner"] = l
        if l.startswith("[R0449] fb/audio init failed") and f["halt"] is None:
            f["halt"] = "INIT-FAILED"
        elif l.startswith("*** R0449: the Kickstart stage STOPPED") and f["halt"] is None:
            f["halt"] = "STAGE-STOPPED"
        if f["bad_words"] is None:
            if "FATAL" in l:
                f["bad_words"] = ("FATAL", i)
            elif "WARNING" in l:
                f["bad_words"] = ("WARNING", i)
        if l.startswith(BOOT):
            f["boots"].append(l)
        if l.startswith("[R0550] presented area:"):
            f["old"] = True
        if l.startswith("[R0449 KS] t=") and "s " in l:
            ts = l[len("[R0449 KS] t="):].split("s ", 1)[0]
            if digits(ts):
                vals, lead, late, n, fs = status_values(l)
                f["status"].append({"i": i, "t": int(ts), "vals": vals, "lead": lead, "late": late, "n": n, "flip": fs})
        if l.startswith("[R0479] disk change requested: "):
            f["reqs"].append((i, l[len("[R0479] disk change requested: "):]))
        if l.startswith("[R0463] storage: loaded "):
            f["loaded"].append((i, l[len("[R0463] storage: loaded "):]))
        if l.startswith("[R0479] inserted: "):
            f["inserted"].append((i, l[len("[R0479] inserted: "):]))
        if l.startswith("[R0449 KS] MACHINE TIME REWOUND (reset)"):
            f["resets"].append(i)
        if l.startswith("[R0564] menu opened") and f["menu"] is None:
            f["menu"] = i
        if l.startswith("[USBH] "):
            w = l[7:].split(" ", 1)
            if len(w) == 2 and w[0] in RECORD_WORDS and w[0] != "epst" and w[1].startswith("t=") and digits(w[1][2:].split(" ", 1)[0]):
                f["records"].append(i)
    return f


def answers(path):
    """-> ('ok'|'missing'|'badkey'|'words', dict, first offending key)"""
    if path is None:
        return "missing", {}, "-"
    try:
        rows = open(path, encoding="utf-8").read().splitlines()
    except OSError:
        return "missing", {}, "-"
    got, prose, wrong = {}, [], []
    for r in rows:
        r = r.strip()
        if r == "" or r[0] == "#":
            continue
        k, sep, v = r.partition(":")
        k, v = k.strip(), v.strip().lower()
        if not sep:
            wrong.append(r)
        elif k == "note":
            pass
        elif k not in ANSWER_KEYS:
            wrong.append(k)
        elif v in YES_WORDS:
            got[k] = "yes"
        elif v == "no":
            got[k] = "no"
        elif " " in v:
            prose.append(k)
        else:
            wrong.append(k)
    if wrong:
        return "badkey", got, wrong[0]
    for k in ANSWER_KEYS:
        if k not in got and k not in prose:
            return "missing", got, k
    if prose:
        return "words", got, prose[0]
    return "ok", got, "-"


def say_verdict(out, v, c, d):
    out.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, d[k]) for k in sorted(d)) or "-"))
    return v, c, d


def read(capture, statement=None, second=False):
    out = []
    try:
        blob = open(capture, "rb").read()
    except OSError as e:
        return out, say_verdict(out, "INVALID", "CAPTURE-UNREADABLE", {"why": str(e).replace(" ", "_")})
    text = blob.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    lines = text.split("\n")
    tail = lines.pop()          # "" when the capture ends with a newline, else the unterminated last line
    F = collect(lines)

    def inv(c, **d):
        return say_verdict(out, "STOP" if second else "INVALID", ("SECOND-INVALID " + c) if second else c, d)

    b = F["banner"]
    if b is None or not b.startswith("=== Aminds IMAGE: "):
        return out, inv("CAPTURE-LATE")
    img = b[len("=== Aminds IMAGE: "):].split(" ", 1)[0]
    if img != NAME:
        return out, inv("WRONG-IMAGE", image=img or "?")
    if F["halt"]:
        return out, say_verdict(out, "STOP", F["halt"], {})
    # 1. the capture
    if tail.startswith("[R0449 KS] t="):
        return out, inv("TRUNCATED")
    if [n for _, n in F["reqs"]] != CHOICES:
        return out, inv("ORDER", chosen=len(F["reqs"]))
    bounds = [i for i, _ in F["reqs"]] + [len(lines)]
    last_reset = None
    for k, name in enumerate(CHOICES):
        lo, hi = bounds[k], bounds[k + 1]
        # D-17 (Gate 4, 2026-12-04, changed after the capture was seen, at his answer G4-1 a): the load first, then a reset and the inserted line in either
        # order (ADR-0071's 100 empty fields after the menu closes); a reset before the load is not read (as at Gate 3); the title's reset is the first after the load
        ld = [i for i, x in F["loaded"] if lo < i < hi and x.startswith(name + " ")]
        if not ld:
            return out, inv("ORDER", chosen=len(F["reqs"]))
        ins = [i for i, x in F["inserted"] if ld[0] < i < hi and x.startswith(name + " - ")]
        rs = [i for i in F["resets"] if ld[0] < i < hi]
        if not ins or not rs:
            return out, inv("ORDER", chosen=len(F["reqs"]))
        last_reset = rs[0]
    ts = [s["t"] for s in F["status"] if s["i"] > last_reset]
    top = max(ts) if ts else 0
    if top < LAST_SCENE_T:
        return out, inv("LAST-SCENE", last_t=top)
    last_rec = F["records"][-1] if F["records"] else -1
    after = [s["i"] for s in F["status"] if s["i"] > last_rec]
    rec_set = set(F["records"])
    quiet = False
    for a, c in zip(after, after[1:]):
        if not any(j in rec_set for j in range(a + 1, c)):
            quiet = True
            break
    tail_is_rec = len(tail) >= 2 and ("[USBH] ".startswith(tail) or tail.startswith("[USBH] "))
    if tail_is_rec or not quiet:
        return out, inv("LOG-NOT-DRAINED", status_after_last_record=len(after))
    # 2. the boot line
    if F["old"]:
        return out, inv("WRONG-IMAGE", image="R0550-line")
    if len(F["boots"]) == 0:
        return out, inv("BOOT-LINE-MISSING")
    if len(F["boots"]) >= 2:
        return out, inv("BOOT-LINE-TWICE", count=len(F["boots"]))
    g = cut_boot(F["boots"][0])
    if g is None:
        return out, inv("BOOT-LINE-GRAMMAR")
    out.append("the boot line reads %s at width %d, pitch %d" % (g["form"], g["width"], g["pitch"]))
    if g["form"] == "WIDE" and g["width"] < WIDTH_WANTED:
        return out, inv("BOOT-LINE-GRAMMAR", width=g["width"])
    # 3. the hard faults
    if F["bad_words"]:
        return out, say_verdict(out, "STOP", F["bad_words"][0], {"line": F["bad_words"][1] + 1})
    S = F["status"]
    for s in S:
        th = s["vals"].get("throttled")
        if th is not None and int(th, 16) != 0:
            return out, say_verdict(out, "STOP", "THROTTLED", {"line": s["i"] + 1})
        if s["flip"] == "refused":
            return out, say_verdict(out, "STOP", "FLIP-REFUSED", {"line": s["i"] + 1})
        if s["flip"] == "torn":
            return out, say_verdict(out, "STOP", "FLIP-TORN", {"line": s["i"] + 1})
    if S:
        z = S[-1]
        for key, c in (("fstall", "FSTALL"), ("fmis", "FMIS"), ("mix", "MIX")):
            v = z["vals"].get(key)
            if v is None or not digits(v) or int(v) != 0:
                return out, say_verdict(out, "STOP", c, {"line": z["i"] + 1})
    # D-16 (Gate 3, 2026-12-04): the status line that closes a window holding a card load (a request or a "loaded" line since the status line before it) carries the
    # swap's stop (ADR-0071 "a 0.71 s freeze", ADR-0086 "the load's stop (0.71-0.82 s)"); a ratio below 100 there is listed, not judged (R0578's real capture: 87 and 86 on its two swap windows). A missing ratio is not excused.
    load_marks = sorted([k for k, _ in F["reqs"]] + [k for k, _ in F["loaded"]])
    not_judged = []
    for n_s, s in enumerate(S):
        rv = s["vals"].get("ratio")
        since = S[n_s - 1]["i"] if n_s else -1
        holds_load = any(since < k < s["i"] for k in load_marks)
        if holds_load and rv is not None and digits(rv) and int(rv) < 100:
            not_judged.append("t=%d ratio=%s" % (s["t"], rv))
        elif s["t"] > RATIO_AFTER and (rv is None or not digits(rv) or int(rv) < 100):
            return out, say_verdict(out, "STOP", "RATIO", {"line": s["i"] + 1, "t": s["t"]})
    if not_judged:
        out.append("ratio under 100 where the window holds a card load (D-16), listed only: " + ", ".join(not_judged))
    # 4. the grant
    nb = [int(s["n"]) for s in S if s["n"] is not None and digits(s["n"])]
    odd = [x for x in nb if x != BUFFERS]
    n = odd[0] if odd else (BUFFERS if nb else 0)
    base_d = {"width": g["width"], "pitch": g["pitch"]}
    mode, judged = "plain", list(ANSWER_KEYS[:4])
    if g["form"] == "WIDE":
        if n != BUFFERS:
            return out, say_verdict(out, "STOP", "WIDE-BUT-N4", {"n": n, "width": g["width"]})
        if g["width"] > WIDTH_WANTED:
            extra = g["width"] - WIDTH_WANTED
            half = extra / 2.0
            base_d["offset"] = "%g" % half
            mode, judged = "padded", ANSWER_KEYS[2:4]
            out.append("REPORTED WIDE-PADDED: %d columns unwritten at the right, the centre %g columns left of the TV's" % (extra, half))
    else:
        mode, judged = "narrow", []
        out.append("NOT WIDENED %s: width %d, pitch %d - reported to him, the rest read as a regression boot" % (g["form"], g["width"], g["pitch"]))

    def done(v, c, **d):
        dd = dict(base_d)
        dd.update(d)
        if mode == "narrow":
            return say_verdict(out, "NOT WIDENED", "%s; then %s%s" % (g["form"], v, "" if c == "-" else " " + c), dd)
        if mode == "padded":
            return say_verdict(out, "REPORTED WIDE-PADDED; " + v, c, dd)
        return say_verdict(out, v, c, dd)

    # 5. rule L
    stop_at = F["menu"] if F["menu"] is not None else len(lines)
    leg = [s for s in S if s["i"] < stop_at]
    clock, offset, last_t, resets_seen = [], 0, 0, 0
    for s in leg:
        before = len([r for r in F["resets"] if r < s["i"]])
        if before > resets_seen:
            offset += last_t
            resets_seen = before
        last_t = s["t"]
        clock.append(offset + s["t"])
    for s, T in zip(leg, clock):
        lead = None if s["lead"] in (None, "none") else int(s["lead"])
        rv = s["vals"].get("ratio")
        th = s["vals"].get("throttled")
        broken = (lead is not None and lead < FLOOR_US) or rv != "100" or (th is not None and int(th, 16) != 0)
        if broken:
            late = int(s["late"]) if s["late"] is not None else None
            ratio = int(rv) if rv is not None and digits(rv) else None
            if T > ATTRIBUTABLE_UNTIL:
                out.append("MA-1: one reading of the base image (Spooky Town >= 150 s, menu closed) is proposed to him before any remedy (VA-9.4)")
                return out, done("FAIL RULE-L, NOT ATTRIBUTED", "window t=%d" % T, t=T, lead=lead, late=late, ratio=ratio)
            return out, done("FAIL RULE-L", "window t=%d" % T, t=T, lead=lead, late=late, ratio=ratio)
    for s in S:
        if s["i"] > stop_at and s["lead"] not in (None, "none") and int(s["lead"]) < FLOOR_US:
            out.append("after the menu opened: t=%d lead_min_us=%s (information, R-DM-PROBE-L)" % (s["t"], s["lead"]))
    reach = clock[-1] if clock else 0
    if reach < LEG_THROUGH:
        if mode == "plain":
            return out, inv("RULE-L-SHORT", leg_last=reach)
        return out, done("INVALID", "RULE-L-SHORT", leg_last=reach)
    # 6-8. the statement
    st, got, who = answers(statement)
    if st == "missing":
        return out, done("NO-STATEMENT", "MISSING")
    if st == "badkey":
        return out, done("NO-STATEMENT", "BADKEY")
    if st == "words":
        return out, done("NEEDS-KEY", who)
    partial = {"wb_bands_as_told": "WB-BANDS", "wb_right_blue": "WB-BLUE", "capricorn_as_told": "CAPRICORN", "sota_left_frame_whole": "SOTA-LEFT"}
    for k in ANSWER_KEYS[:4]:
        if k in judged and got[k] == "no":
            return out, done("PARTIAL", partial[k])
    if got["right_strip_wrong"] == "yes":
        return out, done("PARTIAL", "RIGHT-STRIP")
    if got["picture_sound_usual"] == "no":
        return out, done("STOP", "SOUND-NOT-USUAL")
    if got["stutter_or_flashing_seen"] == "yes":
        return out, done("STOP", "STUTTER")
    if got["tearing_seen"] == "yes":
        return out, done("STOP", "TEAR")
    if got["firmware_same"] == "no":
        return out, done("STOP", "FW-CHANGED")
    return out, done("PASS", "-", leg_last=reach)


def main(argv):
    if "--selftest" in argv:
        ok = cut_boot(BOOT + WIDE_TEXT + "granted width=784, pitch=3136; in force: virt_h=3072, 5 buffers") == {"form": "WIDE", "width": 784, "pitch": 3136}
        ok = ok and cut_boot(BOOT + WIDE_TEXT + "granted width=784; in force: virt_h=3072, 5 buffers") is None
        print("[%s] read_s1b.py selftest (the WIDE line cut; a line without its pitch refused; the injected cases are inject_s1.py's)" % ("PASS" if ok else "FAIL"))
        return 0 if ok else 1
    args = [a for a in argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    out, _ = read(args[0], args[1] if len(args) > 1 else None, "--second" in argv)
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
