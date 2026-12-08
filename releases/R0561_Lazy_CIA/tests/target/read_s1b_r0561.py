#!/usr/bin/env python3
"""read_s1b_r0561.py - R0561's SECOND reader of the sitting S1 (ADR-0022 Amendment A1, RATIFIED by Francesco 2026-11-15; his answer of 2026-12-08, "a: la
porto avanti": one F boot, rule L on Spooky Town as a no-harm check; docs/risposta_rebase.md). Model in force: Opus 5.5. WRITTEN BEFORE ANY CAPTURE.
Written separately from read_s1_r0561.py and sharing NO function with it: this reader is built on R0582's SECOND reader (read_s1b_r0582.py, imported by
inclusion, unedited: its [R0582] line parse clean_line and, through it, R0581's second reader's helpers take_boot, tokval, lead_late, status_t, is_ring,
statement, num), the first on R0582's first reader's. One forward pass collects the facts, then every row is evaluated from them. The rows, the ladder, the
ALSO APPLIES / REPORTED lines and the output contract are read_s1_r0561.py's docstring, word for word in meaning; both readers must print the same VERDICT,
ALSO APPLIES and REPORTED lines on every injected case (inject_s1_r0561.py).
Usage: python3 -I -B read_s1b_r0561.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1b_r0561.py --selftest
"""
import hashlib
import importlib.util
import sys

_DIR = __file__.rpartition("/")[0] or "."
_P = _DIR + "/../../../R0582_Clean_Core2/tests/target/read_s1b_r0582.py"
_sp = importlib.util.spec_from_file_location("read_s1b_r0582_for_r0561", _P)
P = importlib.util.module_from_spec(_sp)
sys.dont_write_bytecode = True
_sp.loader.exec_module(P)
B = P.B                          # R0581's second reader's helpers, as R0582's second reader loaded them

WANT = "r0561-f"
WANT_RULE = "L1"
END_T = 390
LEG_T = 365
NEED_T = (10, 120, 350)
LIMIT = -5000
THROTTLE_FROM = 35
RATIO_AFTER = 30
BUFFERS = 5
TALL = 572
WIDE = 784
TALL_CLEAN_ROWS = 568
BASE_FILE = _DIR + "/r0582_s1_f2.log"
BASE_SHA256 = "44162d1d64c98a52064fc016aa6442004fde90c2f7ebf33fb3b7f4e5dc4a4c5f"
ASK = ["tearing_seen", "stutter_or_flashing_seen", "picture_sound_usual", "firmware_same"]
LADDER = ["1", "2", "3", "4", "5", "6", "7"]


def base_r0582(path):
    try:
        data = open(path, "rb").read()
    except OSError:
        return None, "absent"
    if hashlib.sha256(data).hexdigest() != BASE_SHA256:
        return None, "sha256 differs"
    out = {}
    for ln in data.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"):
        if ln.startswith("[R0564] menu opened"):
            return out, None
        t = B.status_t(ln)
        if t is not None:
            out[t] = B.lead_late(ln)
    return out, None


def s(v):
    return "none" if v is None else str(v)


def read(capture, stmt=None, second=False, cck="NOT-GIVEN", base=BASE_FILE):
    say, got, notes = [], {}, []

    def mark(r, nm, yes, ev, v=None, c=None, dg=None):
        say.append("ROW %s %s: %s - %s" % (r, nm, "applies" if yes else "no", ev))
        if yes and r not in got:
            got[r] = (v, c, dg or {})

    soft = "STOP" if second else "INVALID"
    pre = "SECOND-INVALID " if second else ""
    try:
        data = open(capture, "rb").read()
    except OSError as e:
        mark("1", "capture", True, "unreadable", "INVALID", "CAPTURE-UNREADABLE", {"why": str(e).replace(" ", "_")})
        return finish(say, got, notes)
    txt = data.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1")
    lines = txt.split("\n")
    rest = lines.pop()
    open_tail = rest if not txt.endswith("\n") else None

    ban, area, other, cleans, statuses, rings = [], [], None, [], [], []
    spooky = None
    init_fail = halted = drop = fatal = spanw = warn = None
    menu_at = None
    for i, ln in enumerate(lines):
        if ln.startswith("=== Aminds IMAGE: "):
            ban.append(ln)
        elif ln.startswith("[R0581] presented area: "):
            area.append(ln)
        elif other is None and ln.startswith("[R") and ln[2:6].isdigit() and ln[6:23] == "] presented area:":
            other = ln[1:6]
        if ln.startswith("[R0582] picture clean: "):
            cleans.append(ln)
        if spooky is None and ln.startswith("[R0463] storage: loaded "):
            spooky = (" sha256=" + B.SPOOKY + " ") in ln + " "
        t = B.status_t(ln)
        if t is not None:
            statuses.append((i, t, ln))
        if B.is_ring(ln) and not ln.startswith("[USBH] epst "):
            rings.append(i)
        if menu_at is None and ln.startswith("[R0564] menu opened"):
            menu_at = i
        if init_fail is None and ln.startswith("[R0449] fb/audio init failed"):
            init_fail = i
        if halted is None and ln.startswith("*** R0449: the Kickstart stage STOPPED (code "):
            code = ln[len("*** R0449: the Kickstart stage STOPPED (code "):].split(")")[0]
            halted = code if B.num(code) else None
        if drop is None and " rows_dropped=" in ln:
            rd = B.tokval(ln, "rows_dropped")
            if isinstance(rd, int) and rd != 0:
                drop = rd
        if fatal is None and "FATAL" in ln:
            fatal = i + 1
        if spanw is None and ln.startswith("WARNING flip-span"):
            spanw = i + 1
        if warn is None and "WARNING" in ln and not ln.startswith("WARNING flip-span"):
            warn = i + 1

    # 1 the capture
    r1 = []
    if len(ban) == 0:
        r1.append(("NO-ID", {}))
    elif len(ban) > 1:
        r1.append(("TWO-ID", {"count": len(ban)}))
    if open_tail is not None and open_tail.startswith("[R0449 KS] t="):
        r1.append(("TRUNCATED", {}))
    if not spooky:
        r1.append(("NOT-SPOOKY", {}))
    tmax = max([t for (_, t, _) in statuses] or [0])
    if tmax < END_T:
        r1.append(("SHORT-CAPTURE", {"last_t": tmax}))
    lastr = rings[-1] if rings else -1
    after = [i for (i, _, _) in statuses if i > lastr]
    drained = any(not any(B.is_ring(lines[x]) for x in range(a + 1, b)) for a, b in zip(after, after[1:]))
    torn_rec = open_tail is not None and len(open_tail) >= 2 and (open_tail.startswith("[USBH] ") or "[USBH] ".startswith(open_tail))
    if torn_rec or not drained:
        r1.append(("LOG-NOT-DRAINED", {"status_after_last_record": len(after)}))
    mark("1", "capture", len(r1) > 0, ", ".join(x for x, _ in r1) if r1 else "complete to t=%d" % tmax, soft, (pre + r1[0][0]) if r1 else None, r1[0][1] if r1 else None)

    # 2 the image
    r2 = []
    tag = None
    if len(ban) == 1:
        body = ban[0][len("=== Aminds IMAGE: "):]
        tag = body.split(" [")[0] if " [" in body else "?"
        if tag != WANT:
            r2.append(("WRONG-IMAGE", {"tag": tag}))
    if other is not None and other != "R0581":
        r2.append(("WRONG-IMAGE", {"tag": other + "-line"}))
    g = None
    if len(area) == 0:
        r2.append(("BOOT-LINE-MISSING", {}))
    elif len(area) >= 2:
        r2.append(("BOOT-LINE-TWICE", {"count": len(area)}))
    else:
        g = B.take_boot(area[0])
        if g is None:
            r2.append(("BOOT-LINE-GRAMMAR", {}))
        elif g["form"] == "WIDE" and g["hdr_h"] == TALL and g["tall"] is None and (g["width"] < WIDE or g["height"] < TALL):
            r2.append(("BOOT-LINE-GRAMMAR", {"width": g["width"], "height": g["height"]}))
            g = None
        elif g["nbuf"] != 0 and g["nbuf"] != min(BUFFERS, g["virt_h"] // max(1, g["height"])):
            r2.append(("MALFORMED", {"nbuf": g["nbuf"], "virt_h": g["virt_h"], "height": g["height"]}))
    flip_started = sum(1 for x in lines if x[:26] == "[R0546] flip core: started") > 0
    if len(cleans) == 0:
        if flip_started:
            r2.append(("CLEAN-LINE-MISSING", {}))
    elif not flip_started:
        r2.append(("CLEAN-LINE-WITHOUT-START", {}))
    elif len(cleans) >= 2:
        r2.append(("CLEAN-LINE-TWICE", {"count": len(cleans)}))
    else:
        cl = P.clean_line(cleans[0])
        if cl is None:
            r2.append(("CLEAN-LINE-GRAMMAR", {}))
        else:
            if cl[0] != WANT_RULE:
                r2.append(("CLEAN-RULE", {"rule": cl[0]}))
            if g is not None:
                rows = TALL_CLEAN_ROWS if g["height"] >= TALL else g["height"]
                if cl[1] != rows * g["pitch"]:
                    r2.append(("CLEAN-LEN", {"len": cl[1], "want": rows * g["pitch"]}))
    mark("2", "image", len(r2) > 0, ", ".join(x for x, _ in r2) if r2 else "tag %s, both boot lines" % tag, soft, (pre + r2[0][0]) if r2 else None, r2[0][1] if r2 else None)

    # 3 the hard faults
    r3 = []
    if init_fail is not None:
        r3.append(("INIT-FAILED", {}))
    elif halted is not None:
        r3.append(("DENISE-RING" if halted == "5" else "STAGE-STOPPED", {"code": halted}))
    if drop is not None:
        r3.append(("DENISE-RING", {"rows_dropped": drop}))
    if fatal is not None:
        r3.append(("FATAL", {"line": fatal}))
    if spanw is not None:
        r3.append(("SPAN", {"line": spanw}))
    if warn is not None:
        r3.append(("WARNING", {"line": warn}))
    for (i, t, ln) in statuses:
        th = B.tokval(ln, "throttled")
        if t >= THROTTLE_FROM and isinstance(th, int) and th != 0:
            r3.append(("THROTTLED", {"line": i + 1}))
            break
    for word, c in ((" flip: refused", "FLIP-REFUSED"), (" flip: torn", "FLIP-TORN"), (" flip: off", "FLIP-OFF")):
        for (i, _, ln) in statuses:
            if word in ln:
                r3.append((c, {"line": i + 1}))
                break
    if g is not None and g["nbuf"] == 0:
        r3.append(("FLIP-OFF", {"nbuf": 0}))
    if statuses:
        i, _, ln = statuses[-1]
        for key, c in (("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX")):
            v = B.tokval(ln, key)
            if not isinstance(v, int) or v != 0:
                r3.append((c, {"line": i + 1, key: v if v is not None else "absent"}))
    last_i = -1
    for (i, t, ln) in statuses:
        rt = B.tokval(ln, "ratio")
        card = any(lines[j].startswith("[R0479] disk change requested: ") or lines[j].startswith("[R0463] storage: loaded ") for j in range(last_i + 1, i))
        last_i = i
        if card and isinstance(rt, int) and rt < 100:
            continue
        if t > RATIO_AFTER and (not isinstance(rt, int) or rt < 100):
            r3.append(("RATIO", {"line": i + 1, "t": t}))
            break
    mark("3", "stop", len(r3) > 0, ", ".join(x for x, _ in r3) if r3 else "none", "STOP", r3[0][0] if r3 else None, r3[0][1] if r3 else None)

    # 4 the grant
    if g is None:
        mark("4", "grant", False, "not read")
    else:
        ns = []
        for (_, _, ln) in statuses:
            k = ln.find(" flip: on n=")
            if k >= 0:
                v = ln[k + len(" flip: on n="):].split(" ")[0]
                if B.num(v):
                    ns.append(int(v))
        n = ([x for x in ns if x != BUFFERS] + [BUFFERS])[0] if ns else 0
        tall = g["form"] == "WIDE" and g["hdr_h"] == TALL and g["tall"] is None
        if tall and n != BUFFERS:
            mark("4", "grant", True, "TALL, n=%d" % n, "STOP", "TALL-BUT-N4", {"n": n, "width": g["width"], "height": g["height"]})
        elif tall:
            mark("4", "grant", False, "TALL, n=5")
            if g["width"] > WIDE or g["height"] > TALL:
                notes.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((g["width"] - WIDE) / 2.0, (g["height"] - TALL) / 2.0))
        else:
            nm = g["form"] + ("-NARROW" if g["narrow"] is not None else "") + ("-572" if g["hdr_h"] == TALL else "")
            mark("4", "grant", True, "NOT TALLER %s" % nm, soft, pre + "NOT-TALLER", {"form": nm, "width": g["width"], "height": g["height"]})

    # 5 his answers
    (st, why), ans = B.statement(stmt, ASK)
    c5 = []
    if ans.get("tearing_seen") == "yes":
        c5.append("TEAR")
    if ans.get("stutter_or_flashing_seen") == "yes":
        c5.append("STUTTER")
    if ans.get("picture_sound_usual") == "no":
        c5.append("SOUND-NOT-USUAL")
    if ans.get("firmware_same") == "no":
        c5.append("FW-CHANGED")
    mark("5", "answers", len(c5) > 0, " + ".join(c5) if c5 else "ok", "STOP", " + ".join(c5) if c5 else None)

    # 6 rule L
    stop = menu_at if menu_at is not None else len(lines)
    legw = [(i, t, ln) for (i, t, ln) in statuses if i < stop and t <= LEG_T]
    bw, bwhy = base_r0582(base)
    first = None
    for (i, t, ln) in legw:
        ld, lt = B.lead_late(ln)
        rt = B.tokval(ln, "ratio")
        th = B.tokval(ln, "throttled")
        if (ld is not None and ld < LIMIT) or rt != 100 or (t >= THROTTLE_FROM and isinstance(th, int) and th != 0):
            first = (t, ld, lt, rt)
            break
    seen_t = [t for (_, t, _) in legw]
    legend = max(seen_t) if seen_t else 0
    if first is not None:
        t, ld, lt, rt = first
        if bw is None:
            mark("6", "rule L", True, "t=%d, the base %s" % (t, bwhy), "FAIL RULE-L", "window t=%d; BASE-ABSENT; structure %s" % (t, cck),
                 {"t": t, "lead": ld, "late": lt, "ratio": rt})
        else:
            bl, bt = bw.get(t, (None, None))
            mark("6", "rule L", True, "t=%d lead=%s" % (t, ld), "FAIL RULE-L", "window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck),
                 {"t": t, "lead": ld, "late": lt, "ratio": rt, "base_lead": bl, "base_late": bt})
    elif legend < LEG_T or [x for x in NEED_T if x not in seen_t]:
        mark("6", "rule L", True, "short leg, t=%d" % legend, soft, pre + "RULE-L-SHORT", {"leg_last": legend})
    elif bw is None:
        mark("6", "rule L", True, "base %s" % bwhy, "BASE-ABSENT", bwhy.replace(" ", "-"), {"leg_last": legend})
    else:
        mark("6", "rule L", False, "held to t=%d" % legend)

    # 7 the statement
    if st == "missing" or st == "badkey":
        mark("7", "statement", True, why, "NO-STATEMENT", "MISSING" if st == "missing" else "BADKEY")
    elif st == "words":
        mark("7", "statement", True, why, "NEEDS-KEY", why)
    else:
        mark("7", "statement", False, "ok")

    # REPORTED: each leg window against the base, then the summary
    n_cmp = up = down = same = total = 0
    w_me = w_base = None
    for (_, t, ln) in legw:
        ld, lt = B.lead_late(ln)
        bl, bt = (bw or {}).get(t, (None, None))
        df = ld - bl if (ld is not None and bl is not None) else None
        notes.append("REPORTED: R2 t=%d lead=%s base=%s diff=%s late=%s base_late=%s" % (t, s(ld), s(bl), s(df), s(lt), s(bt)))
        if df is not None:
            n_cmp += 1
            total += df
            if df > 0:
                up += 1
            elif df == 0:
                same += 1
            else:
                down += 1
        if ld is not None and (w_me is None or ld < w_me[0]):
            w_me = (ld, t)
        if bl is not None and (w_base is None or bl < w_base[0]):
            w_base = (bl, t)
    notes.append("REPORTED: R3 windows=%d compared=%d better=%d equal=%d worse=%d sum_diff=%d mean_diff_floor=%s worst=%s base_worst=%s structure=%s (recorded, not judged)"
                 % (len(legw), n_cmp, up, same, down, total, s(total // n_cmp) if n_cmp else "none",
                    ("%d@t=%d" % w_me) if w_me else "none", ("%d@t=%d" % w_base) if w_base else "none", cck))
    return finish(say, got, notes)


def finish(say, got, notes):
    top = None
    for r in LADDER:
        if r in got:
            top = r
            break
    v, c, dg = ("PASS", "-", {}) if top is None else got[top]
    say.append("VERDICT: %s | CAUSE: %s | DIGITS: %s" % (v, c, " ".join("%s=%s" % (k, dg[k]) for k in sorted(dg)) or "-"))
    for r in LADDER:
        if r in got and r != top:
            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, got[r][0], got[r][1]))
    say.extend(notes)
    return say, (v, c, dg)


def selftest():
    bw, _ = base_r0582(BASE_FILE)
    ok = bw is not None and bw.get(350) == (-1385, 1) and bw.get(5) == (6190, 0) and sum(1 for t in bw if t <= LEG_T) == 73
    ok = ok and P.clean_line("[R0582] picture clean: core 2, rule L1, base=0x000000003E2FB000, len=1781248, stride=64") == ("L1", 1781248)
    ok = ok and LADDER.index("5") + 1 == LADDER.index("6") and LADDER.index("4") == LADDER.index("3") + 1
    print("[%s] read_s1b_r0561.py selftest (the base r0582_s1_f2.log by its sha256: t=5 +6190/0, t=350 -1385/1, 73 windows to t=365; the base's own [R0582] "
          "line parses; rank 5 just above rule L; the injected cases are inject_s1_r0561.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if len(argv) > 1 and argv[1] == "--selftest":
        return selftest()
    second, cck, base, pos = False, "NOT-GIVEN", BASE_FILE, []
    k = 1
    while k < len(argv):
        if argv[k] == "--second":
            second = True
        elif argv[k] == "--cck":
            cck = argv[k + 1]; k += 1
        elif argv[k] == "--base":
            base = argv[k + 1]; k += 1
        else:
            pos.append(argv[k])
        k += 1
    if not pos:
        print(__doc__)
        return 2
    say, _ = read(pos[0], pos[1] if len(pos) > 1 else None, second, cck, base)
    print("\n".join(say))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
