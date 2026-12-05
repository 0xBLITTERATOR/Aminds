#!/usr/bin/env python3
"""read_s1b_r0580.py - R0580's SECOND reader of the sitting S1 (ADR-0037 Amendment A3 and the ninth Frozen Reference correction, RATIFIED by Francesco 2026-12-04,
"a: ratifico (Recommended)"; specs/right_edge.txt section 9). Model in force: Opus 5.5. Written at Gate 3, before any capture, SEPARATELY from read_s1_r0580.py: it
imports nothing of it and shares no function with it (inject_s1_r0580.py checks both, and that neither names the other). Its method differs on purpose: ONE pass over
the capture collects the facts (a record per line kind, split on spaces with str methods, no regular expression), the hashes are read into one table keyed by field,
the FNV check word is computed with int.from_bytes over a bytes object, and the rows are decided afterwards in spec 9.1's order, with the readings read_s1_r0580.py's
docstring declares (row 2 first, row H, TA-12..TA-14, G3-F3..G3-F5). The area line is cut by R0579's SECOND reader's cut_boot (read_s1b.py), imported (spec 9.1 row 5,
m-14: R0579's grant rows are imported, not re-spelled), so that each R0580 reader rests on a different R0579 reader.

--s2 (Gate 3 round 2, the sitting S2 of sitting plan revision 5.3; written from spec revision 5.3's row 6S text, not from read_s1_r0580.py's): the P capture must
reach t = 365 (else TRUNCATED) and t = 485 (else LOG-NOT-DRAINED); in the leg the first violated window decides as in row 6, except that from t = 35 on it is
FAIL SPOOKY-365 (hard: neither T_F/T_P nor NOT ATTRIBUTED applies); a clean leg ending before t = 365 is INVALID SPOOKY-365-SHORT. Without --s2: S1, unchanged.

Output: detail lines, then exactly one line "VERDICT: <verdict> | CAUSE: <cause> | DIGITS: <k=v ...>".
Usage: python3 -I -B read_s1b_r0580.py --kind h|f|p <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--cck-r0579 SAME|DIFFERS] [--tf N] [--tp N]
                                        [--hashes FILE] [--golden MANIFEST] [--s2]
       python3 -I -B read_s1b_r0580.py --selftest
"""
import importlib.util
import os
import sys

_here = os.path.dirname(os.path.abspath(__file__))
_root = os.path.normpath(os.path.join(_here, "../../../.."))
R0579_B = os.path.join(_root, "releases", "R0579_Visible_Area", "tests", "target", "read_s1b.py")
GOLDEN_MANIFEST = os.path.join(_root, "golden", "state_of_the_art", "manifest.txt")
HASH_TABLE = os.path.join(_here, "sota_hashes_r0580.txt")

IMAGE_OF = {"h": "r0580-h", "f": "r0580-f", "p": "r0580-p"}
SPOOKY = "df13516d7e994d8d8c5cfb3a3c8c054be40874cfbb4eaff8634ba48d34f65e6a"
TITLE = "State of the Art (Spaceballs).adf"
LAST_SCENE_T = 180
P_LEG_S = 150
P_WAIT_END_S = 270
FLOOR_US = -5000
LEG_THROUGH = 125
ATTRIB_F = 125
ATTRIB_P = 45
RATIO_AFTER = 30
# the sitting S2 (sitting plan revision 5.3, Gate 3 round 2; read only under --s2): the Spooky Town leg to t >= 365 s, menu closed; HARD from t = 35; P ends at 365 + 120
SPOOKY_LEG_S = 365
SPOOKY_FROM_S = 35
P_WAIT_END_S2 = 485
WIDTH_WANTED = 784
BUFFERS = 5
CODE_CAPACITY = 5
ANSWER_KEYS = ["sota_right_strokes_shown", "right_strip_wrong", "tearing_seen", "picture_sound_usual", "stutter_or_flashing_seen", "firmware_same"]
YES_WORDS = {"yes", "si", "sì"}
RECORD_WORDS = {"up", "up2", "psi", "addr", "port", "dev", "if", "hub", "hid", "gone", "err", "note", "dead", "ifx", "epst", "rdesc", "padcls", "unknown"}
HEXDIGITS = set("0123456789abcdef")


def is_dec(s):
    return s != "" and all(c in "0123456789" for c in s)


def is_hex16(s):
    return len(s) == 16 and all(c in HEXDIGITS for c in s)


def number(s):
    """'-12', '0x1F', '7' -> int; anything else -> None"""
    if s.startswith("0x") and len(s) > 2 and all(c in "0123456789abcdefABCDEF" for c in s[2:]):
        return int(s[2:], 16)
    t = s[1:] if s.startswith("-") else s
    return int(s) if is_dec(t) else None


def check_word(text):
    h = 14695981039346656037
    for b in text.encode("latin-1"):
        h = ((h ^ b) * 1099511628211) % (1 << 64)
    return h.to_bytes(8, "big").hex()


def tokens(line):
    """name -> first value; plus the aw pair (lead, late) and the flip state"""
    toks = line.split(" ")
    first, lead, late, flip_n, flip_state = {}, None, None, None, None
    for k, tk in enumerate(toks):
        if "=" in tk:
            a, b = tk.split("=", 1)
            if a not in first:
                first[a] = b
            if a == "lead_min_us" and k + 1 < len(toks) and toks[k + 1].startswith("late="):
                lead, late = b, toks[k + 1][5:]
        if tk == "flip:" and k + 1 < len(toks):
            if toks[k + 1] in ("refused", "torn"):
                flip_state = toks[k + 1]
            elif toks[k + 1] == "on" and k + 2 < len(toks) and toks[k + 2].startswith("n="):
                flip_state, flip_n = "on", toks[k + 2][2:]
    return first, lead, late, flip_n, flip_state


def collect(lines):
    f = {"ids": [], "halt": None, "dropped": None, "bad": None, "boots": [], "r0550": False, "status": [], "reqs": [], "loaded": [], "inserted": [], "resets": [],
         "menu": None, "records": [], "bf": [], "drives": []}
    bf_open = True
    for i, l in enumerate(lines):
        if l.startswith("=== Aminds IMAGE: "):
            f["ids"].append(l)
        if f["halt"] is None:
            if l.startswith("[R0449] fb/audio init failed"):
                f["halt"] = ("INIT-FAILED", None)
            elif l.startswith("*** R0449: the Kickstart stage STOPPED (code "):
                c = l[len("*** R0449: the Kickstart stage STOPPED (code "):].split(")", 1)[0]
                f["halt"] = ("STAGE", c)
        if f["dropped"] is None and " rows_dropped=" in l:
            v = number(l.split(" rows_dropped=", 1)[1].split(" ", 1)[0])
            if v is not None and v != 0:
                f["dropped"] = v
        if f["bad"] is None:
            if "FATAL" in l:
                f["bad"] = ("FATAL", i)
            elif "WARNING" in l:
                f["bad"] = ("WARNING", i)
        if l.startswith("[XD] drives.txt: "):
            f["drives"].append(l[len("[XD] drives.txt: "):])
        if l.startswith("[R0579] presented area: "):
            f["boots"].append(l)
        if l.startswith("[R0550] presented area:"):
            f["r0550"] = True
        if l.startswith("[R0449 KS] t=") and "s " in l:
            ts = l[13:].split("s ", 1)[0]
            if is_dec(ts):
                vals, lead, late, n, fs = tokens(l)
                f["status"].append({"i": i, "t": int(ts), "vals": vals, "lead": lead, "late": late, "n": n, "flip": fs})
        if l.startswith("[R0479] disk change requested: "):
            f["reqs"].append((i, l[31:]))
        if l.startswith("[R0463] storage: loaded "):
            f["loaded"].append((i, l[24:]))
        if l.startswith("[R0479] inserted: "):
            f["inserted"].append((i, l[18:]))
        if l.startswith("[R0449 KS] MACHINE TIME REWOUND (reset)"):
            f["resets"].append(i)
        if l.startswith("[R0564] menu opened") and f["menu"] is None:
            f["menu"] = i
        if l.startswith("[USBH] "):
            w = l[7:].split(" ", 1)
            if len(w) == 2 and w[0] in RECORD_WORDS and w[0] != "epst" and w[1].startswith("t=") and is_dec(w[1][2:].split(" ", 1)[0]):
                f["records"].append(i)
        if bf_open and l.startswith("[BF] "):
            p = l.split(" ")
            good = (len(p) == 5 and is_dec(p[1]) and int(p[1]) == len(f["bf"]) and is_hex16(p[2]) and is_dec(p[3]) and is_hex16(p[4])
                    and check_word(l[:len(l) - 17]) == p[4])
            if good:
                f["bf"].append(p[2])
            else:
                bf_open = False
    return f


def hash_table(path, manifest):
    """-> ({field: [new, old, b30]}, header) ; '-' in the file means 'equal to new'"""
    tab, endtotal = {}, None
    with open(manifest, encoding="latin-1") as fh:
        for l in fh:
            p = l.split()
            if p and p[0] == "F":
                tab[int(p[1])] = [p[2], p[2], p[2]]
            elif p and p[0] == "END":
                endtotal = p[-1]
    head = {}
    with open(path, encoding="latin-1") as fh:
        for l in fh:
            if l.startswith("#="):
                kv = l[2:].strip().split(" ", 1)
                head[kv[0]] = kv[1] if len(kv) > 1 else ""
            elif l.strip() and not l.startswith("#"):
                n, o, b = l.split()
                row = tab.setdefault(int(n), [None, None, None])
                if o != "-":
                    row[1] = o
                if b != "-":
                    row[2] = b
    if head.get("new_total") != endtotal:
        raise SystemExit("[REFUSED] the hash table does not belong to this golden (END total %s, table %s)" % (endtotal, head.get("new_total")))
    return tab, head


def answers(path):
    if path is None or not os.path.isfile(path):
        return "missing", {}, "-"
    got, bad, prose = {}, [], []
    with open(path, encoding="utf-8") as fh:
        for raw in fh.read().splitlines():
            s = raw.strip()
            if s == "" or s[0] == "#":
                continue
            k, sep, v = s.partition(":")
            if not sep:
                bad.append(s)
                continue
            k, v = k.strip(), v.strip().lower()
            if k == "note":
                continue
            if k not in ANSWER_KEYS:
                bad.append(k)
            elif v in YES_WORDS:
                got[k] = "yes"
            elif v == "no":
                got[k] = "no"
            elif len(v.split()) > 1:
                prose.append(k)
            else:
                bad.append(k)
    if bad:
        return "badkey", got, bad[0]
    if [k for k in ANSWER_KEYS if k not in got and k not in prose]:
        return "missing", got, "-"
    if prose:
        return "words", got, prose[0]
    return "ok", got, "-"


def say_verdict(out, v, c, d):
    out.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, d[k]) for k in sorted(d)) or "-"))
    return v, c, d


def read(kind, capture, statement=None, second=False, cck="SAME", cck79="SAME", tf=ATTRIB_F, tp=ATTRIB_P, table=HASH_TABLE, manifest=GOLDEN_MANIFEST, s2=False):
    out = []
    p_leg, p_end = (SPOOKY_LEG_S, P_WAIT_END_S2) if s2 else (P_LEG_S, P_WAIT_END_S)
    try:
        with open(capture, "rb") as fh:
            data = fh.read()
    except OSError as e:
        return out, say_verdict(out, "INVALID", "CAPTURE-UNREADABLE", {"why": str(e).replace(" ", "_")})
    text = data.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1")
    complete = text.endswith("\n")
    lines = text.split("\n")
    tail = "" if complete else lines[-1]
    lines = lines[:-1]
    f = collect(lines)
    st = f["status"]

    def bad_capture(cause, d=None):
        return say_verdict(out, "STOP" if second else "INVALID", ("SECOND-INVALID " + cause) if second else cause, d or {})

    # row 2
    if len(f["ids"]) == 0:
        return out, bad_capture("NO-ID")
    if len(f["ids"]) >= 2:
        return out, bad_capture("TWO-ID", {"count": len(f["ids"])})
    rest = f["ids"][0][len("=== Aminds IMAGE: "):]
    tag = rest.split(" ", 1)[0] if " [" in rest else "?"
    if tag != IMAGE_OF[kind]:
        return out, bad_capture("WRONG-IMAGE", {"tag": tag})
    if kind == "h" and "board-hash=on id=" not in rest:
        return out, bad_capture("WRONG-IMAGE", {"tag": tag + "-without-board-hash"})
    # row H
    if f["halt"] is not None:
        what, code = f["halt"]
        if what == "INIT-FAILED":
            return out, say_verdict(out, "STOP", "INIT-FAILED", {})
        if number(code) == CODE_CAPACITY:
            return out, say_verdict(out, "STOP", "DENISE-RING", {"code": code})
        return out, say_verdict(out, "STOP", "STAGE-STOPPED", {"code": code})
    if f["dropped"] is not None:
        return out, say_verdict(out, "STOP", "DENISE-RING", {"rows_dropped": f["dropped"]})
    # row 1
    if tail.startswith("[R0449 KS] t="):
        return out, bad_capture("TRUNCATED")
    if kind != "h":
        if not f["loaded"] or (" sha256=" + SPOOKY) not in f["loaded"][0][1]:
            return out, bad_capture("NOT-SPOOKY")
    last_t = st[-1]["t"] if st else 0
    if kind == "p":
        if last_t < p_leg:
            return out, bad_capture("TRUNCATED", {"last_t": last_t})
        if tail != "" or last_t < p_end:
            return out, bad_capture("LOG-NOT-DRAINED", {"last_t": last_t})
    if kind == "f":
        if [n for _, n in f["reqs"]] != [TITLE]:
            return out, bad_capture("ORDER", {"chosen": len(f["reqs"])})
        r0 = f["reqs"][0][0]
        loaded = [i for i, s in f["loaded"] if i > r0 and s.startswith(TITLE + " ")]
        if not loaded:
            return out, bad_capture("ORDER", {"chosen": 1})
        jl = loaded[0]
        ins = [i for i, s in f["inserted"] if i > jl and s.startswith(TITLE + " - ")]
        rst = [i for i in f["resets"] if i > jl]
        if not ins or not rst:
            return out, bad_capture("ORDER", {"chosen": 1})
        after = [s["t"] for s in st if s["i"] > rst[0]]
        if not after or max(after) < LAST_SCENE_T:
            return out, bad_capture("LAST-SCENE", {"last_t": max(after) if after else 0})
        lastrec = f["records"][-1] if f["records"] else -1
        later = [s["i"] for s in st if s["i"] > lastrec]
        quiet = False
        for a, b in zip(later, later[1:]):
            if not [r for r in f["records"] if a < r < b]:
                quiet = True
                break
        cut_record = tail != "" and (tail.startswith("[USBH] ") or (len(tail) >= 2 and "[USBH] ".startswith(tail)))
        if cut_record or not quiet:
            return out, bad_capture("LOG-NOT-DRAINED", {"status_after_last_record": len(later)})
    if kind == "h":
        # G3-F9 / TA-24 (the first reader's docstring declares the row): the drives' line, exactly one, in one of ADR-0092 D2.7's two forms; DF1..DF3 connected is
        # not the DF0-only golden's machine
        if len(f["drives"]) != 1:
            return out, bad_capture("XD-LINE", {"count": len(f["drives"])})
        rest = f["drives"][0]
        words = rest.split(" ")
        accepted = (len(words) == 2 and words[0].startswith("external=") and is_dec(words[0][9:]) and words[1].startswith("profile=") and len(words[1]) > 8)
        refused = (not accepted and rest.endswith(" - profile a500_pal") and len(rest) > len(" - profile a500_pal") and not rest.startswith(" "))
        if not accepted and not refused:
            return out, bad_capture("XD-LINE", {"count": 1})
        if accepted and int(words[0][9:]) != 0:
            return out, bad_capture("DF1-CONNECTED", {"external": words[0][9:]})
        out.append("H: the drives' line: " + rest)
        tab, head = hash_table(table, manifest)
        need = int(head["H_NEED"])
        out.append("H: %d valid [BF] lines; the capture must reach field %d" % (len(f["bf"]), need))
        if len(f["bf"]) <= need:
            return out, bad_capture("SHORT-CAPTURE", {"fields": len(f["bf"]), "need": need})
    # row 3
    if f["bad"] is not None:
        return out, say_verdict(out, "STOP", f["bad"][0], {"line": f["bad"][1] + 1})
    for s in st:
        thr = s["vals"].get("throttled")
        if thr is not None and number(thr) != 0:
            return out, say_verdict(out, "STOP", "THROTTLED", {"line": s["i"] + 1})
        if s["flip"] == "refused":
            return out, say_verdict(out, "STOP", "FLIP-REFUSED", {"line": s["i"] + 1})
        if s["flip"] == "torn":
            return out, say_verdict(out, "STOP", "FLIP-TORN", {"line": s["i"] + 1})
    if st and kind != "h":
        endv = st[-1]["vals"]
        for nm, cause in (("fstall", "FSTALL"), ("fmis", "FMIS"), ("mix", "MIX")):
            if endv.get(nm) is None or number(endv[nm]) != 0:
                return out, say_verdict(out, "STOP", cause, {"line": st[-1]["i"] + 1})
    swap_lines = sorted([i for i, _ in f["reqs"]] + [i for i, _ in f["loaded"]])
    prev_i, listed = -1, []
    for s in st:
        r = number(s["vals"].get("ratio", ""))
        in_swap = any(prev_i < j < s["i"] for j in swap_lines)
        prev_i = s["i"]
        if in_swap and r is not None and r < 100:
            listed.append("t=%d ratio=%d" % (s["t"], r))
        elif s["t"] > RATIO_AFTER and (r is None or r < 100):
            return out, say_verdict(out, "STOP", "RATIO", {"line": s["i"] + 1, "t": s["t"]})
    if listed:
        out.append("row 3: the swap windows' ratio, listed and not judged (R0579 D-16): " + ", ".join(listed))
    # row 4
    if kind == "h":
        compared = 0
        for n, h in enumerate(f["bf"]):
            row = tab.get(n)
            if row is None or row[0] is None:
                break
            compared += 1
            if h == row[0]:
                continue
            if h == row[1] and row[1] != row[0]:
                return out, bad_capture("WRONG-BEHAVIOUR", {"field": n})
            if h == row[2] and row[2] != row[0]:
                return out, say_verdict(out, "FAIL ORACLE", "WRONG PICTURE-END CONSTANT", {"field": n})
            return out, say_verdict(out, "FAIL ORACLE", "field %d" % n, {"field": n})
        return out, say_verdict(out, "PASS (H)", "-", {"fields": compared})
    # row 5
    if f["r0550"]:
        return out, bad_capture("WRONG-IMAGE", {"tag": "R0550-line"})
    if len(f["boots"]) != 1:
        return out, bad_capture("BOOT-LINE-MISSING" if not f["boots"] else "BOOT-LINE-TWICE", {} if not f["boots"] else {"count": len(f["boots"])})
    sp = importlib.util.spec_from_file_location("r0579_read_s1b", R0579_B)
    r79 = importlib.util.module_from_spec(sp)
    sys.dont_write_bytecode = True
    sp.loader.exec_module(r79)
    b = r79.cut_boot(f["boots"][0])
    if b is None:
        return out, bad_capture("BOOT-LINE-GRAMMAR")
    form, width = b["form"], b["width"]
    out.append("area line (R0579's cut_boot): %s width %d pitch %d" % (form, width, b["pitch"]))
    if form == "WIDE" and width < WIDTH_WANTED:
        return out, bad_capture("BOOT-LINE-GRAMMAR", {"width": width})
    ns = [s["n"] for s in st if s["n"] is not None]
    odd = [x for x in ns if x != str(BUFFERS)]
    n_seen = int(odd[0]) if odd else (BUFFERS if ns else 0)
    mode, keys_read, carry = "plain", True, {"width": width}
    if form == "WIDE":
        if n_seen != BUFFERS:
            return out, say_verdict(out, "STOP", "WIDE-BUT-N4", {"n": n_seen, "width": width})
        if width > WIDTH_WANTED:
            mode = "padded"
            carry["offset"] = "%g" % ((width - WIDTH_WANTED) / 2.0)
            out.append("REPORTED WIDE-PADDED")
    else:
        mode, keys_read = "narrow", False
        out.append("NOT WIDENED %s (reported; the strokes cannot show)" % form)

    def end(v, c, extra=None):
        d = dict(carry)
        d.update(extra or {})
        if mode == "narrow":
            return say_verdict(out, "NOT WIDENED", "%s; then %s%s" % (form, v, "" if c == "-" else " " + c), d)
        if mode == "padded":
            return say_verdict(out, "REPORTED WIDE-PADDED; " + v, c, d)
        return say_verdict(out, v, c, d)

    # row 6
    upto = f["menu"] if f["menu"] is not None else len(lines)
    leg = [s for s in st if s["i"] < upto]
    if kind == "f" and len(leg) == 0:
        return out, end("INVALID", "NO-LEG")
    for s in st:
        if s["i"] > upto and s["lead"] is not None and number(s["lead"]) is not None and number(s["lead"]) < FLOOR_US:
            out.append("INFORMATION: after the menu, t=%d lead_min_us=%s late=%s" % (s["t"], s["lead"], s["late"]))
    limit = tf if kind == "f" else tp
    base_name = "FAIL RULE-L" if kind == "f" else "FAIL RULE-L-PICO"
    for s in leg:
        lead = None if s["lead"] in (None, "none") else number(s["lead"])
        late = None if s["late"] is None else number(s["late"])
        r = number(s["vals"].get("ratio", ""))
        thr = s["vals"].get("throttled")
        if (lead is not None and lead < FLOOR_US) or r != 100 or (thr is not None and number(thr) != 0):
            where = "structure " + cck if kind == "f" else "structure base %s, r0579-arm %s" % (cck, cck79)
            d = {"t": s["t"], "lead": lead, "late": late, "ratio": r}
            if s2 and not s["t"] < SPOOKY_FROM_S:     # row 6S (S2): hard from t = 35, whatever T_F / T_P say
                return out, end("FAIL SPOOKY-365", "window t=%d; %s" % (s["t"], where), d)
            if s["t"] > limit:
                out.append("proposed before any remedy: ONE reading of %s, Spooky Town >= 150 s, menu closed (RE-L.3b (4))"
                           % ("kernel8-r0579-shipped" if kind == "f" else "kernel8-r0575-shipped"))
                return out, end(base_name + ", NOT ATTRIBUTED", "window t=%d; %s" % (s["t"], where), d)
            return out, end(base_name, "window t=%d; %s" % (s["t"], where), d)
    through = max([s["t"] for s in leg] or [0])
    out.append("rule L held over %d windows through t=%d (limit %d)" % (len(leg), through, limit))
    short_cause, short_at = ("SPOOKY-365-SHORT", SPOOKY_LEG_S) if s2 else ("RULE-L-SHORT", LEG_THROUGH)
    if through < short_at:
        if mode == "plain":
            return out, bad_capture(short_cause, {"leg_last": through})
        return out, end("INVALID", short_cause, {"leg_last": through})
    if kind == "p":
        return out, end("PASS (P)", "-", {"leg_last": through})
    # rows 7-10
    state, got, which = answers(statement)
    if state == "missing":
        return out, end("NO-STATEMENT", "MISSING")
    if state == "badkey":
        return out, end("NO-STATEMENT", "BADKEY")
    if state == "words":
        return out, end("NEEDS-KEY", which)
    if keys_read and got["sota_right_strokes_shown"] == "no":
        return out, end("PARTIAL", "STROKES")
    if keys_read and got["right_strip_wrong"] == "yes":
        return out, end("PARTIAL", "RIGHT-STRIP")
    table9 = [("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ("stutter_or_flashing_seen", "yes", "STUTTER"), ("tearing_seen", "yes", "TEAR"), ("firmware_same", "no", "FW-CHANGED")]
    for k, v, c in table9:
        if got[k] == v:
            return out, end("STOP", c)
    return out, end("PASS", "-", {"leg_last": through})


def selftest():
    ok = check_word("[BF] 1 8da697b7b2969deb 312") == "1d48962b22048e45"   # R0542 sitting_b1/01-h-sota.log's second [BF] line
    ok = ok and answers(None)[0] == "missing"
    print("[%s] read_s1b_r0580.py selftest (the check word on a real [BF] line; a missing statement; the injected cases are inject_s1_r0580.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if len(argv) > 1 and argv[1] == "--selftest":
        return selftest()
    want = {"--kind": None, "--cck": "SAME", "--cck-r0579": "SAME", "--tf": str(ATTRIB_F), "--tp": str(ATTRIB_P), "--hashes": HASH_TABLE, "--golden": GOLDEN_MANIFEST}
    pos, second, s2, it = [], False, False, iter(argv[1:])
    for a in it:
        if a in want:
            want[a] = next(it)
        elif a == "--second":
            second = True
        elif a == "--s2":
            s2 = True
        else:
            pos.append(a)
    if not pos or want["--kind"] not in IMAGE_OF:
        print(__doc__)
        return 2
    out, _ = read(want["--kind"], pos[0], pos[1] if len(pos) > 1 else None, second, want["--cck"], want["--cck-r0579"], int(want["--tf"]), int(want["--tp"]),
                  want["--hashes"], want["--golden"], s2)
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
