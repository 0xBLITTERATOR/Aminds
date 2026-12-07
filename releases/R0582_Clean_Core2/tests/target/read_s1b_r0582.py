#!/usr/bin/env python3
"""read_s1b_r0582.py - R0582's SECOND reader of the sitting S1 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the
late-field rule "L1: parte appena pulito (Recommended)"; specs/clean_core2.md revision 3, CC-17.3, DECLARED BEFORE ANY CAPTURE). Model in force: Opus 5.5.
Written separately from read_s1_r0582.py and sharing NO function with it: this reader is built on R0581's SECOND reader's helpers (read_s1b_r0581.py, imported by
inclusion, unedited: its boot-line parse take_boot, its token reader tokval, lead_late, status_t, is_ring, statement, base_windows), the first on R0581's first
reader's; one forward pass collects the facts, then every row is evaluated from them. The rows, the ladder, the ALSO APPLIES / REPORTED lines and the output
contract are read_s1_r0582.py's docstring, word for word in meaning; both readers must print the same VERDICT, ALSO APPLIES, REPORTED and R0581 lines on every
injected case (inject_s1_r0582.py).
Usage: python3 -I -B read_s1b_r0582.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1b_r0582.py --selftest
"""
import importlib.util
import sys

_DIR = __file__.rpartition("/")[0] or "."
_B = _DIR + "/../../../R0581_Full_Height/tests/target/read_s1b_r0581.py"
_sp = importlib.util.spec_from_file_location("read_s1b_r0581_for_r0582", _B)
B = importlib.util.module_from_spec(_sp)
sys.dont_write_bytecode = True
_sp.loader.exec_module(B)

WANT = "r0582-f"
WANT_RULE = "L1"
END_T = 390
LEG_T = 365
NEED_T = (10, 120, 350)
LIMIT = -5000
THROTTLE_FROM = 35
RATIO_AFTER = 30
BUFFERS = 5
TALL = 572
TALL_CLEAN_ROWS = 568
MODEL_C_US = 1800
FL_STEP = 2
SEEN_R0581 = {10: (-24110, 76, -9700, 69), 120: (-5858, 73, -1241, 53)}
ASK = ["streaks_seen", "tearing_seen", "stutter_or_flashing_seen", "lag_noticed", "picture_sound_usual", "firmware_same"]
LADDER = ["1", "2", "3", "4", "5", "6", "6b", "7", "8", "9"]
PCLEAN = "[R0582] picture clean: core 2, rule "


def clean_line(ln):
    """'[R0582] picture clean: core 2, rule Lx, base=0x<16 HEX>, len=N, stride=N' -> (rule, len) or None"""
    if not ln.startswith(PCLEAN):
        return None
    parts = ln[len(PCLEAN):].split(", ")
    if len(parts) != 4 or len(parts[0]) != 2 or parts[0][0] != "L" or not parts[0][1].isdigit():
        return None
    hx = parts[1][len("base=0x"):] if parts[1].startswith("base=0x") else ""
    if len(hx) != 16 or any(ch not in "0123456789ABCDEF" for ch in hx):
        return None
    if not parts[2].startswith("len=") or not B.num(parts[2][4:]) or not parts[3].startswith("stride=") or not B.num(parts[3][7:]):
        return None
    return parts[0], int(parts[2][4:])


def read(capture, stmt=None, second=False, cck="NOT-GIVEN", base=B.R0580_F_LOG):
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
        return finish(say, got, notes, "not read (the capture is unreadable)")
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
    flips = [(i, t, ln) for (i, t, ln) in statuses if " flip: on " in ln]

    # 1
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

    # 2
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
        elif g["form"] == "WIDE" and g["hdr_h"] == TALL and g["tall"] is None and (g["width"] < 784 or g["height"] < TALL):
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
        cl = clean_line(cleans[0])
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

    # 3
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

    # 4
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
        n = BUFFERS if not ns else ([x for x in ns if x != BUFFERS] + [BUFFERS])[0]
        if not ns:
            n = 0
        tall = g["form"] == "WIDE" and g["hdr_h"] == TALL and g["tall"] is None
        if tall and n != BUFFERS:
            mark("4", "grant", True, "TALL, n=%d" % n, "STOP", "TALL-BUT-N4", {"n": n, "width": g["width"], "height": g["height"]})
        elif tall:
            mark("4", "grant", False, "TALL, n=5")
            if g["width"] > 784 or g["height"] > TALL:
                notes.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((g["width"] - 784) / 2.0, (g["height"] - TALL) / 2.0))
        else:
            nm = g["form"] + ("-NARROW" if g["narrow"] is not None else "") + ("-572" if g["hdr_h"] == TALL else "")
            kind = g["tall"]
            w = "NO-TALL-CAUSE" if kind is None else {"refused": "TALL-REFUSED", "under": "TALL-UNDERGRANT", "short": "GEOMETRY"}.get(kind, kind)
            td = g["tdig"]
            if kind == "under" and "t_height" in td and td["t_height"] != TALL:
                w = "GEOMETRY"
            conf = kind == "under" and td.get("t_virt_h") == 2560 and td.get("t_nbuf") == 4 and td.get("t_height", TALL) == TALL
            mark("4", "grant", False, "NOT TALLER %s" % nm)
            notes.append("REPORTED: R1 NOT TALLER form=%s why=%s%s" % (nm, w, " CONFIG-LINE-ABSENT-OR-NOT-HONOURED" if conf else ""))

    # 5
    miss = [i for (i, _, ln) in flips if not isinstance(B.tokval(ln, "fcl"), int) or not isinstance(B.tokval(ln, "fcmax"), int)]
    mark("5", "keys", len(miss) > 0, "%d line(s) without the keys" % len(miss) if miss else "present", "MALFORMED", "KEYS-ABSENT", {"line": miss[0] + 1} if miss else None)

    # 6
    (st, why), ans = B.statement(stmt, ASK)
    c6 = []
    if ans.get("streaks_seen") == "yes":
        c6.append("STREAKS")
    if ans.get("tearing_seen") == "yes":
        c6.append("TEAR")
    mark("6", "contract", len(c6) > 0, " + ".join(c6) if c6 else "no streaks, no tearing", "STOP-CONTRACT", " + ".join(c6) if c6 else None)

    # 6b
    hit6b = None
    for (_, _, la), (_, tb, lb) in zip(flips, flips[1:]):
        a, b, mx = B.tokval(la, "fl"), B.tokval(lb, "fl"), B.tokval(lb, "fcmax")
        if isinstance(a, int) and isinstance(b, int) and isinstance(mx, int) and mx == 0 and b - a >= FL_STEP:
            hit6b = (tb, b - a)
            break
    mark("6b", "noclean", hit6b is not None, "t=%d dfl=%d fcmax=0" % hit6b if hit6b else "no", "STOP-NOCLEAN", "FCMAX-0",
         {"t": hit6b[0], "dfl": hit6b[1]} if hit6b else None)

    # 7
    stop = menu_at if menu_at is not None else len(lines)
    legw = [(i, t, ln) for (i, t, ln) in statuses if i < stop and t <= LEG_T]
    bw, bwhy = B.base_windows(base)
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
        s = SEEN_R0581.get(t)
        s_txt = "R0581 S1 lead=%d late=%d, S2 lead=%d late=%d" % s if s is not None else "R0581 S1/S2 not on file at t=%d" % t
        if bw is None:
            mark("7", "rule L", True, "t=%d, the base %s" % (t, bwhy), "FAIL RULE-L", "window t=%d; BASE-ABSENT; %s; structure %s" % (t, s_txt, cck),
                 {"t": t, "lead": ld, "late": lt, "ratio": rt})
        else:
            bl, bt = bw.get(t, (None, None))
            mark("7", "rule L", True, "t=%d lead=%s" % (t, ld), "FAIL RULE-L", "window t=%d; base lead=%s late=%s; %s; structure %s" % (t, bl, bt, s_txt, cck),
                 {"t": t, "lead": ld, "late": lt, "ratio": rt, "base_lead": bl, "base_late": bt})
        r0581 = "FAIL (window t=%d lead_min_us=%s)" % (t, ld)
    elif legend < LEG_T or [x for x in NEED_T if x not in seen_t]:
        mark("7", "rule L", True, "short leg, t=%d" % legend, soft, pre + "RULE-L-SHORT", {"leg_last": legend})
        r0581 = "not read (the leg ends at t=%d)" % legend
    elif bw is None:
        mark("7", "rule L", True, "base %s" % bwhy, "BASE-ABSENT", bwhy.replace(" ", "-"), {"leg_last": legend})
        r0581 = "held (the base absent: no PASS)"
    else:
        mark("7", "rule L", False, "held to t=%d" % legend)
        r0581 = "held (windows to t=%d)" % legend

    # 8, 9
    if st == "missing" or st == "badkey":
        mark("8", "statement", True, why, "NO-STATEMENT", "MISSING" if st == "missing" else "BADKEY")
    elif st == "words":
        mark("8", "statement", True, why, "NEEDS-KEY", why)
    else:
        mark("8", "statement", False, "ok")
    c9 = []
    if ans.get("stutter_or_flashing_seen") == "yes":
        c9.append("STUTTER")
    if ans.get("picture_sound_usual") == "no":
        c9.append("SOUND-NOT-USUAL")
    if ans.get("firmware_same") == "no":
        c9.append("FW-CHANGED")
    mark("9", "health", len(c9) > 0, ", ".join(c9) if c9 else "ok", "STOP", c9[0] if c9 else None)

    # REPORTED
    vals = []
    for (_, t, ln) in flips:
        v = B.tokval(ln, "fcmax")
        if isinstance(v, int):
            vals.append((t, v))
    hi = [(t, v) for (t, v) in vals if v > MODEL_C_US]
    if hi:
        notes.append("REPORTED: R2 C-OUT-OF-MODEL fcmax_max=%d first_t=%d" % (max(v for (_, v) in hi), hi[0][0]))
    if ans.get("lag_noticed") == "yes":
        notes.append("REPORTED: R3 LAG lag_noticed=yes")
    if vals:
        pairs = []
        for (_, _, ln) in flips:
            a, b = B.tokval(ln, "fcl"), B.tokval(ln, "fl")
            if isinstance(a, int) and isinstance(b, int):
                pairs.append((a, b))
        best = 0
        for k in range(1, len(pairs)):
            dfl = pairs[k][1] - pairs[k - 1][1]
            if dfl > 0:
                best = max(best, (pairs[k][0] - pairs[k - 1][0]) * 1000 // dfl)
        fcl, fl = pairs[-1] if pairs else (0, 0)
        notes.append("REPORTED: R4 fcmax_max=%d fcl=%d fl=%d fcl_permille=%d fcl_interval_max_permille=%d (recorded, not judged; fage and fph not comparable with R0580/R0581)"
                     % (max(v for (_, v) in vals), fcl, fl, fcl * 1000 // fl if fl > 0 else 0, best))
    return finish(say, got, notes, r0581)


def finish(say, got, notes, r0581):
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
    say.append("R0581 RULE L ON THIS IMAGE: " + r0581)
    return say, (v, c, dg)


def selftest():
    good = clean_line("[R0582] picture clean: core 2, rule L1, base=0x000000003E8FA000, len=1781248, stride=64")
    ok = good == ("L1", 1781248)
    ok = ok and clean_line("[R0582] picture clean: core 2, rule L1, base=0x3e8fa000, len=1781248, stride=64") is None
    bw, _ = B.base_windows(B.R0580_F_LOG)
    ok = ok and bw is not None and bw.get(120) == (-872, 51)
    ok = ok and LADDER.index("6b") == LADDER.index("6") + 1 and LADDER.index("7") == LADDER.index("6b") + 1
    print("[%s] read_s1b_r0582.py selftest (the clean line's grammar, upper-case hex only; the base's t=120 -872/51; rank 6b between 6 and 7; the injected cases "
          "are inject_s1_r0582.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if len(argv) > 1 and argv[1] == "--selftest":
        return selftest()
    second, cck, base, pos = False, "NOT-GIVEN", B.R0580_F_LOG, []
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
