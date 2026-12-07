#!/usr/bin/env python3
"""read_s1b_r0581.py - R0581's SECOND reader of the sitting S1 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
(Recommended)"; specs/full_height.txt revision 3, section 7, DECLARED BEFORE ANY CAPTURE). Model in force: Opus 5.5.
Written separately from read_s1_r0581.py and sharing no function, constant table or parser with it: the capture is read in ONE forward pass that records what each
row needs, and the boot line is taken apart by its punctuation (the header "W x H", the rectangle in parentheses, the chain of clauses split at "; ") rather than
matched against one pattern per form. The rows, their order and their verdicts are spec 7.1's (read_s1_r0581.py's docstring lists them); the output contract is
the same, one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>", so that inject_s1_r0581.py can require the two to agree to the digit.
THE SITTING S2 (--s2; Gate 3 round 2, his "una seconda seduta lo legge"): the image kernel8-r0581-f2, Spooky Town alone to t >= 365, no State of the Art. This
reader's own reading of the S2 differences (written apart from the first reader's, compared to it only by inject_s1_r0581.py's cases): the banner must name
r0581-f2; the State of the Art block (one title, loaded, inserted, rewound, the scene's 120 s) is not looked for, and any disk change is only told; the grant
is read as for S1 but no picture key can decide; the statement holds exactly the four health keys; the picture checks between the statement and the health
checks are not made.
Usage: python3 -I -B read_s1b_r0581.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE] [--s2]
       python3 -I -B read_s1b_r0581.py --selftest
"""
import hashlib
import sys

WANT_TAG = "r0581-f"
S2_WANT_TAG = "r0581-f2"   # round 2's image
R0580_F_LOG = (__file__.rpartition("/")[0] or ".") + "/r0580_s2_f.log"   # F-9, his "a: copialo nella release": a byte-identical copy of logs/r0580_s2_f.log, beside this file (no os: this reader imports hashlib and sys only)
R0580_F_SHA256 = "acce9be021ef5f13feb7fc73599f82eb724a7e64a8dadf13f45ace3b4a6eb962"
SPOOKY = "df13516d7e994d8d8c5cfb3a3c8c054be40874cfbb4eaff8634ba48d34f65e6a"
TITLE = "State of the Art (Spaceballs).adf"
SCENE_END = 120
LIMIT_US = -5000
LEG_TO = 365
MUST_HAVE = (10, 120, 350)
RINGS = {"up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown"}
STATEMENT_KEYS = ["sota_top_as_told", "sota_bottom_as_told", "menu_centred_as_told", "lastline_notch_wrong", "tearing_seen", "picture_sound_usual",
                  "stutter_or_flashing_seen", "firmware_same"]
S2_STATEMENT_KEYS = STATEMENT_KEYS[4:]   # the four health keys, in S1's order: tearing_seen, picture_sound_usual, stutter_or_flashing_seen, firmware_same
TAIL_TALL = ("machine data to period 907, then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C; line 312 has no tail: "
             "no row follows it in its field; vertical blanking above line 29, AHRM node0085")
TAIL_512 = ("the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, then the next row's periods 0..29, periods 938..969 "
            "black: horizontal blanking, AHRM node004C")
RECT = {   # header -> the parenthesised rectangle, exactly
    "784 x 572": "periods 186..969, lines 29..312 and 2 black lines; " + TAIL_TALL,
    "784 x 512": "periods 186..969, lines 44..299; " + TAIL_512,
    "672 x 572": "periods 242..913, lines 29..312 and 2 black lines; the previous rectangle, ADR-0058 A3",
    "672 x 512": "periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3",
    "640 x 572": "periods 258..897, lines 29..312 and 2 black lines; the standard window's columns only",
    "640 x 512": "periods 258..897, the standard window only",
}


def num(s):
    return s.isdigit() and str(int(s)) == s


def kv(tok, key):
    """'key=123' -> 123, else None"""
    if tok.startswith(key + "=") and num(tok[len(key) + 1:]):
        return int(tok[len(key) + 1:])
    return None


def status_t(line):
    if not line.startswith("[R0449 KS] t="):
        return None
    rest = line[len("[R0449 KS] t="):]
    k = rest.find("s ")
    return int(rest[:k]) if k > 0 and num(rest[:k]) else None


def tokval(line, key):
    """the value of ' key=' on a status line as int (decimal or 0x hex), 'none', or None"""
    for tok in line.split(" "):
        if tok.startswith(key + "="):
            v = tok[len(key) + 1:]
            if v == "none":
                return "none"
            if v.startswith("0x"):
                try:
                    return int(v, 16)
                except ValueError:
                    return None
            if v.startswith("-") and num(v[1:]):
                return -int(v[1:])
            if num(v):
                return int(v)
            return None
    return None


def lead_late(line):
    toks = line.split(" ")
    for a, b in zip(toks, toks[1:]):
        if a.startswith("lead_min_us=") and b.startswith("late="):
            lv, tv = a[len("lead_min_us="):], b[len("late="):]
            if not num(tv):
                return None, None
            if lv == "none":
                return None, int(tv)
            if (lv.startswith("-") and num(lv[1:])) or num(lv):
                return int(lv), int(tv)
    return None, None


def is_ring(line):
    if not line.startswith("[USBH] "):
        return False
    w = line[7:].split(" ")
    return len(w) >= 2 and w[0] in RINGS and w[1].startswith("t=") and num(w[1][2:])


def tall_clause(c):
    """'the 784 x 572 request was ...' -> (kind, digits) or None"""
    head = "the 784 x 572 request was "
    if not c.startswith(head):
        return None
    r = c[len(head):]
    if r == "refused":
        return "refused", {}
    if r.startswith("granted height="):
        a = r[len("granted height="):]
        h, sep, rest = a.partition(", a frame shorter than 572 rows (virt_h=")
        if not (sep and num(h) and rest.endswith(" buffers)")):
            return None
        v, sep2, n = rest[:-len(" buffers)")].partition(", ")
        if not (sep2 and num(v) and num(n)):
            return None
        return "short", {"t_height": int(h), "t_virt_h": int(v), "t_nbuf": int(n)}
    if r.startswith("granted virt_h="):
        parts = r[len("granted virt_h="):].split(", ")
        if len(parts) not in (2, 3) or not num(parts[0]) or not parts[1].endswith(" buffers") or not num(parts[1][:-len(" buffers")]):
            return None
        d = {"t_virt_h": int(parts[0]), "t_nbuf": int(parts[1][:-len(" buffers")])}
        if len(parts) == 3:
            if not parts[2].startswith("height=") or not num(parts[2][7:]):
                return None
            d["t_height"] = int(parts[2][7:])
        return "under", d
    return None


def clause_512(c, w):
    """'the firmware granted virt_h=V for W x 512, N buffers' / 'the W x 512 request was refused' -> True/False"""
    if c == "the %d x 512 request was refused" % w:
        return True
    a, sep, b = c.partition(" for %d x 512, " % w)
    return bool(sep) and a.startswith("the firmware granted virt_h=") and num(a[len("the firmware granted virt_h="):]) and b.endswith(" buffers") and num(b[:-8])


def narrow_clause(c, w, hs):
    pre = "the firmware granted width="
    if not c.startswith(pre):
        return None
    a, sep, b = c[len(pre):].partition(" for the ")
    if not sep or not num(a) or b not in ["%d x %d request" % (w, h) for h in hs]:
        return None
    return int(a)


def take_boot(line):
    """-> dict (form, hdr_h, width, height, pitch, virt_h, nbuf, tall, tdig, narrow) or None"""
    pre = "[R0581] presented area: "
    if not line.startswith(pre):
        return None
    s = line[len(pre):]
    k = s.find(" (")
    hdr = s[:k]
    if hdr not in RECT or not s[k + 2:].startswith(RECT[hdr] + ")"):
        return None
    s = s[k + 2 + len(RECT[hdr]) + 1:]
    hw, hh = int(hdr.split(" x ")[0]), int(hdr.split(" x ")[1])
    if hw == 784:
        if s.startswith("; "):
            chain = s[2:].split("; ")
            lead = []
        elif s.startswith(": "):
            chain = s[2:].split("; ")
            lead = chain[:2]
            chain = chain[2:]
        else:
            return None
    else:
        if not s.startswith(": "):
            return None
        chain = s[2:].split("; ")
        lead = []
    # the grant clause and the tail: '... granted width=W, height=H, pitch=P', [rerequest], 'in force: virt_h=V, N buffers'
    if len(chain) < 2 or not chain[-1].startswith("in force: virt_h="):
        return None
    inforce = chain[-1][len("in force: virt_h="):].split(", ")
    if len(inforce) != 2 or not num(inforce[0]) or not inforce[1].endswith(" buffers") or not num(inforce[1][:-8]):
        return None
    chain = chain[:-1]
    rereq = False
    if chain and chain[-1] == "the 640 x 512, 3072-row request was also refused, 1024 rows requested":
        rereq = True
        chain = chain[:-1]
    if not chain:
        return None
    g = chain[-1]
    gpre = "granted width="
    gi = g.find(gpre)
    if gi < 0:
        return None
    gt = g[gi + len(gpre):].split(", ")
    if len(gt) != 3 or not num(gt[0]) or not gt[1].startswith("height=") or not num(gt[1][7:]) or not gt[2].startswith("pitch=") or not num(gt[2][6:]):
        return None
    d = {"hdr_h": hh, "width": int(gt[0]), "height": int(gt[1][7:]), "pitch": int(gt[2][6:]), "virt_h": int(inforce[0]), "nbuf": int(inforce[1][:-8]),
         "tall": None, "tdig": {}, "narrow": None}
    pre_g = g[:gi]
    body = chain[:-1]
    if hw == 784:
        d["form"] = "WIDE"
        if lead:
            tc = tall_clause(lead[0]) if len(lead) == 2 else None
            if tc is None or lead[1] != "784 x 512 requested again" or pre_g or body:
                return None
            d["tall"], d["tdig"] = tc
        elif pre_g or body:
            return None
        return d
    # MID / STD: an optional tall clause first
    if body and body[0].startswith("the 784 x 572 request was "):
        tc = tall_clause(body[0])
        if tc is None:
            return None
        d["tall"], d["tdig"] = tc
        body = body[1:]
    if hw == 672:
        d["form"] = "MID"
        if len(body) == 2 and clause_512(body[0], 784) and body[1] == "672 x 512 requested again" and not pre_g:
            return d
        # the narrow form: 'the firmware granted width=w for the 784 x H request' is its own clause before the grant
        if len(body) == 1 and not pre_g:
            nw = narrow_clause(body[0], 784, (572, 512))
            if nw is not None:
                d["narrow"] = nw
                return d
        return None
    d["form"] = "STD"
    if len(body) == 3 and clause_512(body[0], 784) and clause_512(body[1], 672) and body[2] == "640 x 512 requested again" and not pre_g:
        return d
    if len(body) == 2 and clause_512(body[0], 784) and not pre_g:
        nw = narrow_clause(body[1], 672, (512,))
        if nw is not None:
            d["narrow"] = nw
            return d
    if len(body) == 1 and not pre_g:
        nw = narrow_clause(body[0], 784, (572, 512))
        if nw is not None:
            d["narrow"] = nw
            return d
    return None


def verdict_line(lines, v, c, digits):
    lines.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, digits[k]) for k in sorted(digits)) or "-"))
    return v, c, digits


def statement(path, allowed=None):
    allowed = STATEMENT_KEYS if allowed is None else allowed
    if path is None:
        return ("missing", "no statement.txt"), {}
    try:
        rows = open(path, encoding="utf-8").read().splitlines()
    except OSError:
        return ("missing", "statement.txt unreadable"), {}
    got, outside, prose = {}, [], []
    for r in rows:
        r = r.strip()
        if r == "" or r[0] == "#":
            continue
        k, colon, v = r.partition(":")
        if not colon:
            outside.append(r)
            continue
        k, v = k.strip(), v.strip()
        if k == "note":
            continue
        if k not in allowed:
            outside.append(k)
            continue
        w = v.lower()
        if w == "no":
            got[k] = "no"
        elif w in ("yes", "si", "sì", "si'"):
            got[k] = "yes"
        elif len(w.split()) > 1:
            prose.append(k)
        else:
            outside.append(k + ": " + v)
    if outside:
        return ("badkey", ", ".join(outside)), got
    absent = [k for k in allowed if k not in got and k not in prose]
    if absent:
        return ("missing", ", ".join(absent)), got
    if prose:
        return ("words", prose[0]), got
    return ("ok", ""), got


def base_windows(path):
    try:
        data = open(path, "rb").read()
    except OSError:
        return None, "absent"
    if hashlib.sha256(data).hexdigest() != R0580_F_SHA256:
        return None, "sha256 differs"
    out = {}
    for ln in data.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"):
        if ln.startswith("[R0564] menu opened"):
            return out, None
        t = status_t(ln)
        if t is not None:
            out[t] = lead_late(ln)
    return out, None


def read(capture, stmt=None, second=False, cck="NOT-GIVEN", base=R0580_F_LOG, s2=False):
    say = []
    try:
        data = open(capture, "rb").read()
    except OSError as e:
        return say, verdict_line(say, "INVALID", "CAPTURE-UNREADABLE", {"why": str(e).replace(" ", "_")})
    txt = data.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    lines = txt.split("\n")
    tail = lines.pop()          # '' when the capture ends with a newline
    unterminated = tail if not txt.endswith("\n") else None

    def bad(cause, digits=None):
        return verdict_line(say, "STOP" if second else "INVALID", ("SECOND-INVALID " + cause) if second else cause, digits or {})

    # one forward pass
    banners, init_failed, stopped, dropped = [], False, None, None
    first_load, req_idx, statuses, rings, menu_idx, boot, other_area = None, [], [], [], None, [], None
    fatal = warning = None
    for i, ln in enumerate(lines):
        if ln.startswith("=== Aminds IMAGE: "):
            banners.append(ln)
        if ln.startswith("[R0449] fb/audio init failed") and not init_failed:
            init_failed = True
        if ln.startswith("*** R0449: the Kickstart stage STOPPED (code ") and stopped is None:
            c = ln[len("*** R0449: the Kickstart stage STOPPED (code "):].split(")")[0]
            if num(c):
                stopped = c
        if dropped is None:
            rd = tokval(ln, "rows_dropped") if " rows_dropped=" in ln else None
            if isinstance(rd, int) and rd != 0:
                dropped = rd
        if ln.startswith("[R0463] storage: loaded ") and first_load is None:
            first_load = ln
        if ln.startswith("[R0479] disk change requested: "):
            req_idx.append(i)
        t = status_t(ln)
        if t is not None:
            statuses.append((i, t, ln))
        if is_ring(ln) and not ln.startswith("[USBH] epst "):
            rings.append(i)
        if menu_idx is None and ln.startswith("[R0564] menu opened"):
            menu_idx = i
        if ln.startswith("[R0581] presented area: "):
            boot.append(ln)
        elif other_area is None and ln.startswith("[R") and ln[2:6].isdigit() and ln[6:23] == "] presented area:":
            other_area = ln[1:6]
        if fatal is None and "FATAL" in ln:
            fatal = i + 1
        if warning is None and "WARNING" in ln:
            warning = i + 1
    # identity
    if len(banners) == 0:
        return say, bad("NO-ID")
    if len(banners) >= 2:
        return say, bad("TWO-ID", {"count": len(banners)})
    rest = banners[0][len("=== Aminds IMAGE: "):]
    tag = rest.split(" [")[0] if " [" in rest else "?"
    if tag != {False: WANT_TAG, True: S2_WANT_TAG}[bool(s2)]:
        return say, bad("WRONG-IMAGE", {"tag": tag})
    # halted board
    if init_failed:
        return say, verdict_line(say, "STOP", "INIT-FAILED", {})
    if stopped is not None:
        return say, verdict_line(say, "STOP", "DENISE-RING" if stopped == "5" else "STAGE-STOPPED", {"code": stopped})
    if dropped is not None:
        return say, verdict_line(say, "STOP", "DENISE-RING", {"rows_dropped": dropped})
    # completeness
    if unterminated is not None and unterminated.startswith("[R0449 KS] t="):
        return say, bad("TRUNCATED")
    if first_load is None or not first_load.endswith("sha256=" + SPOOKY) and (" sha256=" + SPOOKY + " ") not in first_load + " ":
        return say, bad("NOT-SPOOKY")
    while not s2:   # S1 only: the State of the Art block (one pass; S2 has no such step)
        if len(req_idx) != 1 or lines[req_idx[0]] != "[R0479] disk change requested: " + TITLE:
            return say, bad("ORDER", {"chosen": len(req_idx)})
        j = req_idx[0]
        loaded = inserted = rewound = None
        for k in range(j + 1, len(lines)):
            ln = lines[k]
            if loaded is None:
                if ln.startswith("[R0463] storage: loaded " + TITLE + " "):
                    loaded = k
                continue
            if inserted is None and ln.startswith("[R0479] inserted: " + TITLE + " - "):
                inserted = k
            if rewound is None and ln.startswith("[R0449 KS] MACHINE TIME REWOUND (reset)"):
                rewound = k
        if loaded is None or inserted is None or rewound is None:
            return say, bad("ORDER", {"chosen": 1})
        after = [t for (i, t, _) in statuses if i > rewound]
        if not after or max(after) < SCENE_END:
            return say, bad("LAST-SCENE", {"last_t": max(after) if after else 0})
        break
    if s2 and req_idx:
        say.append("S2, told not judged: disk change requested %d time(s): %s" % (len(req_idx), "; ".join(lines[x][31:] for x in req_idx)))
    lastring = rings[-1] if rings else -1
    sts_after = [i for (i, _, _) in statuses if i > lastring]
    drained = False
    for a, b in zip(sts_after, sts_after[1:]):
        if not any(is_ring(lines[x]) for x in range(a + 1, b)):
            drained = True
            break
    cut_in_ring = unterminated is not None and len(unterminated) >= 2 and (unterminated.startswith("[USBH] ") or "[USBH] ".startswith(unterminated))
    if cut_in_ring or not drained:
        return say, bad("LOG-NOT-DRAINED", {"status_after_last_record": len(sts_after)})
    # the boot line
    if other_area is not None and other_area != "R0581":
        return say, bad("WRONG-IMAGE", {"tag": other_area + "-line"})
    if not boot:
        return say, bad("BOOT-LINE-MISSING")
    if len(boot) > 1:
        return say, bad("BOOT-LINE-TWICE", {"count": len(boot)})
    g = take_boot(boot[0])
    if g is None:
        return say, bad("BOOT-LINE-GRAMMAR")
    is_tall = g["form"] == "WIDE" and g["hdr_h"] == 572 and g["tall"] is None
    if is_tall and (g["width"] < 784 or g["height"] < 572):
        return say, bad("BOOT-LINE-GRAMMAR", {"width": g["width"], "height": g["height"]})
    if g["nbuf"] != 0:
        q = g["virt_h"] // g["height"] if g["height"] else 0
        if g["nbuf"] != (q if q < 5 else 5):
            return say, bad("MALFORMED", {"nbuf": g["nbuf"], "virt_h": g["virt_h"], "height": g["height"]})
    say.append("boot line (second reader): %s %d, granted %d x %d pitch %d, in force %d / %d buffers, tall clause %s"
               % (g["form"], g["hdr_h"], g["width"], g["height"], g["pitch"], g["virt_h"], g["nbuf"], g["tall"]))
    # hard faults
    if fatal is not None and (warning is None or fatal <= warning):
        return say, verdict_line(say, "STOP", "FATAL", {"line": fatal})
    if warning is not None:
        return say, verdict_line(say, "STOP", "WARNING", {"line": warning})
    for (i, t, ln) in statuses:
        th = tokval(ln, "throttled")
        if t >= 35 and isinstance(th, int) and th != 0:
            return say, verdict_line(say, "STOP", "THROTTLED", {"line": i + 1})
        for word, cause in ((" flip: refused", "FLIP-REFUSED"), (" flip: torn", "FLIP-TORN"), (" flip: off", "FLIP-OFF")):
            if word in ln:
                return say, verdict_line(say, "STOP", cause, {"line": i + 1})
    if g["nbuf"] == 0:
        return say, verdict_line(say, "STOP", "FLIP-OFF", {"nbuf": 0})
    if statuses:
        i, _, ln = statuses[-1]
        for key, cause in (("fstall", "FSTALL"), ("fmis", "FMIS"), ("mix", "MIX")):
            if tokval(ln, key) != 0:
                return say, verdict_line(say, "STOP", cause, {"line": i + 1})
    prev = -1
    for (i, t, ln) in statuses:
        r = tokval(ln, "ratio")
        load_in = any(lines[x].startswith(("[R0479] disk change requested: ", "[R0463] storage: loaded ")) for x in range(prev + 1, i))
        prev = i
        if load_in and isinstance(r, int) and r < 100:
            say.append("card-load window t=%d ratio=%d not judged (R0579 D-16)" % (t, r))
            continue
        if t > 30 and (not isinstance(r, int) or r < 100):
            return say, verdict_line(say, "STOP", "RATIO", {"line": i + 1, "t": t})
    # the grant
    ns = []
    for (_, _, ln) in statuses:
        k = ln.find(" flip: on n=")
        if k >= 0:
            v = ln[k + len(" flip: on n="):].split(" ")[0]
            if num(v):
                ns.append(int(v))
    n_read = 0 if not ns else next((x for x in ns if x != 5), 5)
    digits = {"width": g["width"], "height": g["height"]}
    mode, why_full = "plain", None
    if is_tall:
        if n_read != 5:
            return say, verdict_line(say, "STOP", "TALL-BUT-N4", {"n": n_read, "width": g["width"], "height": g["height"]})
        if g["width"] > 784 or g["height"] > 572:
            mode = "padded"
            digits["off_x"] = "%g" % ((g["width"] - 784) / 2.0)
            digits["off_y"] = "%g" % ((g["height"] - 572) / 2.0)
            say.append("TALL-PADDED: the frame is %d x %d, the picture 784 x 572 at its top left" % (g["width"], g["height"]))
    else:
        mode = "fell"
        name = g["form"]
        if g["narrow"] is not None:
            name += "-NARROW"
        if g["hdr_h"] == 572:
            name += "-572"
        if g["tall"] is None:
            why = "NO-TALL-CAUSE"
        elif g["tall"] == "refused":
            why = "TALL-REFUSED"
        elif g["tall"] == "short":
            why = "GEOMETRY"
        else:
            th = g["tdig"].get("t_height")
            why = "GEOMETRY" if (th is not None and th != 572) else "TALL-UNDERGRANT"
        why_full = why
        if g["tall"] == "under" and g["tdig"]["t_virt_h"] == 2560 and g["tdig"]["t_nbuf"] == 4 and g["tdig"].get("t_height") in (None, 572):
            why_full = why + "; CONFIG-LINE-ABSENT-OR-NOT-HONOURED"
        digits.update(g["tdig"])
        digits["form"] = name
        digits["why"] = why
        why_full = name + "; " + why_full
        say.append("NOT TALLER (second reader): " + why_full)

    def end(v, c, extra=None):
        dd = dict(digits)
        dd.update(extra or {})
        if mode == "plain":
            return verdict_line(say, v, c, dd)
        if mode == "padded":
            return verdict_line(say, "REPORTED TALL-PADDED; " + v, c, dd)
        return verdict_line(say, "NOT TALLER", why_full + "; then " + v + ("" if c == "-" else " " + c), dd)

    # rule L
    stop_at = menu_idx if menu_idx is not None else len(lines)
    leg = [(i, t, ln) for (i, t, ln) in statuses if i < stop_at and t <= LEG_TO]
    for (i, t, ln) in statuses:
        if not (i < stop_at and t <= LEG_TO):
            le, la = lead_late(ln)
            if le is not None and le < LIMIT_US:
                say.append("not judged: t=%d lead %d late %s" % (t, le, la))
    bw, bwhy = base_windows(base)
    for (i, t, ln) in leg:
        le, la = lead_late(ln)
        r = tokval(ln, "ratio")
        th = tokval(ln, "throttled")
        broke = (le is not None and le < LIMIT_US) or r != 100 or (t >= 35 and isinstance(th, int) and th != 0)
        if broke:
            if bw is None:
                return say, end("FAIL RULE-L", "window t=%d; BASE-ABSENT; structure %s" % (t, cck), {"t": t, "lead": le, "late": la, "ratio": r})
            bl, bt = bw.get(t, (None, None))
            say.append("the base at t=%d: lead %s late %s" % (t, bl, bt))
            return say, end("FAIL RULE-L", "window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck),
                            {"t": t, "lead": le, "late": la, "ratio": r, "base_lead": bl, "base_late": bt})
    have = {t for (_, t, _) in leg}
    reach = max(have) if have else 0
    if reach < LEG_TO or not all(x in have for x in MUST_HAVE):
        if mode == "plain":
            return say, bad("RULE-L-SHORT", {"leg_last": reach})
        return say, end("INVALID", "RULE-L-SHORT", {"leg_last": reach})
    if bw is None:
        return say, end("BASE-ABSENT", bwhy.replace(" ", "-"), {"leg_last": reach})
    # the statement
    (state, why), keys = statement(stmt, S2_STATEMENT_KEYS if s2 else None)
    if state == "missing":
        return say, end("NO-STATEMENT", "MISSING")
    if state == "badkey":
        return say, end("NO-STATEMENT", "BADKEY")
    if state == "words":
        return say, end("NEEDS-KEY", why)
    decide = [] if s2 else {"plain": STATEMENT_KEYS[:4], "padded": [], "fell": ["menu_centred_as_told"]}[mode]
    if "sota_top_as_told" in decide and keys["sota_top_as_told"] == "no":
        return say, end("PARTIAL", "SOTA-TOP")
    if "sota_bottom_as_told" in decide and keys["sota_bottom_as_told"] == "no":
        return say, end("PARTIAL", "SOTA-BOTTOM")
    if "menu_centred_as_told" in decide and keys["menu_centred_as_told"] == "no":
        return say, end("PARTIAL", "MENU")
    if "lastline_notch_wrong" in decide and keys["lastline_notch_wrong"] == "yes":
        return say, end("PARTIAL", "NOTCH")
    if keys["picture_sound_usual"] == "no":
        return say, end("STOP", "SOUND-NOT-USUAL")
    if keys["stutter_or_flashing_seen"] == "yes":
        return say, end("STOP", "STUTTER")
    if keys["tearing_seen"] == "yes":
        return say, end("STOP", "TEAR")
    if keys["firmware_same"] == "no":
        return say, end("STOP", "FW-CHANGED")
    return say, end("PASS", "-", {"leg_last": reach})


def selftest():
    good = True
    t = ("[R0581] presented area: 784 x 572 (" + RECT["784 x 572"] + "); granted width=784, height=572, pitch=3136; in force: virt_h=3000, 5 buffers")
    d = take_boot(t)
    good &= d is not None and d["form"] == "WIDE" and d["height"] == 572 and d["tall"] is None
    good &= take_boot(t.replace(", height=572", "")) is None
    good &= take_boot(t.replace("[R0581]", "[R0580]")) is None
    good &= statement(None)[0][0] == "missing"
    good &= S2_WANT_TAG.startswith(WANT_TAG) and S2_WANT_TAG != WANT_TAG and len(S2_STATEMENT_KEYS) == 4 and "sota_top_as_told" not in S2_STATEMENT_KEYS
    bw, _ = base_windows(R0580_F_LOG)
    good &= bw is not None and bw.get(10) == (-1226, 43)
    print("[%s] read_s1b_r0581.py selftest (the TALL line taken apart, without its height refused, the R0580 prefix refused; no statement reads missing; the base's t=10 "
          "window -1226/43; the S2 tag and its four keys)" % ("PASS" if good else "FAIL"))
    return 0 if good else 1


def main(argv):
    if len(argv) > 1 and argv[1] == "--selftest":
        return selftest()
    pos, second, cck, base, s2 = [], False, "NOT-GIVEN", R0580_F_LOG, False
    it = iter(argv[1:])
    for a in it:
        if a == "--second":
            second = True
        elif a == "--s2":
            s2 = True
        elif a == "--cck":
            cck = next(it)
        elif a == "--base":
            base = next(it)
        else:
            pos.append(a)
    if not pos:
        print(__doc__)
        return 2
    say, _ = read(pos[0], pos[1] if len(pos) > 1 else None, second, cck, base, s2)
    print("\n".join(say))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
