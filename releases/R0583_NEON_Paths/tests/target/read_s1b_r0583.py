#!/usr/bin/env python3
"""read_s1b_r0583.py - R0583's SECOND reader of the sitting S1 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; his Q5 "a: un avvio,
guadagno non misurato (Recommended)"; specs/neon_paths.md revision 4, NP-14; docs/gate1/sitting_plan.txt revision 3, DECLARED BEFORE ANY CAPTURE). Model in force:
Opus 5.5. Written separately from read_s1_r0583.py and sharing NO function with it: this reader is built on R0581's SECOND reader's helpers (read_s1b_r0581.py,
imported by inclusion, unedited: take_boot, tokval, lead_late, status_t, is_ring, statement, num), the first on R0581's first reader's and R0582's first reader's;
one forward pass collects the facts, then every row is evaluated from them. The rows, the ladder, the ALSO APPLIES / REPORTED lines and the output contract are
read_s1_r0583.py's docstring, word for word in meaning; both readers must print the same VERDICT, ALSO APPLIES and REPORTED lines on every injected case
(inject_s1_r0583.py).
Usage: python3 -I -B read_s1b_r0583.py <capture.log> [<statement.txt>] [--second] [--cck SAME|DIFFERS] [--base FILE]
       python3 -I -B read_s1b_r0583.py --selftest
"""
import hashlib
import importlib.util
import sys

_DIR = __file__.rpartition("/")[0] or "."
_B = _DIR + "/../../../R0581_Full_Height/tests/target/read_s1b_r0581.py"
_sp = importlib.util.spec_from_file_location("read_s1b_r0581_for_r0583", _B)
B = importlib.util.module_from_spec(_sp)
sys.dont_write_bytecode = True
_sp.loader.exec_module(B)

WANT = "r0583-f"
SIMD = "simd=neon"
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
FL_STEP = 2
R0582_LOG = _DIR + "/r0582_s1_f2.log"
R0582_SHA256 = "44162d1d64c98a52064fc016aa6442004fde90c2f7ebf33fb3b7f4e5dc4a4c5f"
ASK = ["sprites_wrong", "sound_wrong", "picture_sound_usual", "stutter_or_flashing_seen", "streaks_or_tearing_seen", "firmware_same"]
LADDER = ["1", "2", "3", "3g", "3n", "4", "5", "6"]
PCLEAN = "[R0582] picture clean: core 2, rule "
PFATAL0 = "[SMP] FATAL core 0 "
PWARN = " WARNING smp: core "


def clean_of(ln):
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


def ec_of_core0(ln):
    """the core 0 FATAL line -> its ec name, or None when the line is not that line"""
    if not ln.startswith(PFATAL0) or not ln.endswith(" halted"):
        return None
    toks = ln[:-len(" halted")].split(" ")
    ecs = [t[3:] for t in toks if t.startswith("ec=")]
    esr = [t[6:] for t in toks if t.startswith("esr=0x")]          # smp_put_hex: "0x" + upper-case digits (TA-1)
    if len(ecs) != 1 or len(esr) != 1 or len(esr[0]) != 8 or any(ch not in "0123456789ABCDEF" for ch in esr[0]):
        return None
    return ecs[0]


def latched_faults(ln):
    """every ' WARNING smp: core N fault esr=0xHHHHHHHH ' on a line -> [(core, ec)] (smp_put_hex's form, TA-1)"""
    out, k = [], 0
    while True:
        k = ln.find(PWARN, k)
        if k < 0:
            return out
        rest = ln[k + len(PWARN):].split(" ")
        k += len(PWARN)
        if len(rest) >= 3 and rest[0].isdigit() and len(rest[0]) == 1 and rest[1] == "fault" and rest[2].startswith("esr=0x"):
            h = rest[2][6:]
            if len(h) == 8 and all(ch in "0123456789ABCDEF" for ch in h):
                out.append((int(rest[0]), int(h, 16) // (1 << 26) % 64))


def r0582_windows(path):
    try:
        data = open(path, "rb").read()
    except OSError:
        return None, "absent"
    if hashlib.sha256(data).hexdigest() != R0582_SHA256:
        return None, "sha256 differs"
    out = {}
    for ln in data.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n"):
        if ln.startswith("[R0564] menu opened"):
            break
        t = B.status_t(ln)
        if t is not None:
            out[t] = B.lead_late(ln)
    return out, None


def mid(xs):
    s = sorted(xs)
    n = len(s)
    return s[n // 2] if n % 2 else (s[n // 2 - 1] + s[n // 2]) / 2.0


def fmt_mid(m):
    return "%d" % m if float(m) == int(m) else "%.1f" % m


def read(capture, stmt=None, second=False, cck="NOT-GIVEN", base=R0582_LOG):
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
    init_fail = halted = drop = None
    neon = stall = fatal = spanw = warn = None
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
        e0 = ec_of_core0(ln)
        neon_here = False
        if neon is None:
            if e0 == "fp-simd-trap":
                neon, neon_here = (0, i + 1), True
            else:
                for core, ec in latched_faults(ln):
                    if ec == 7:
                        neon, neon_here = (core, i + 1), True
                        break
        if stall is None and ln.startswith("FATAL cores-stall "):
            stall = i + 1
        elif fatal is None and "FATAL" in ln and not ln.startswith("FATAL cores-stall ") and not (neon_here and neon[0] == 0):
            fatal = (i + 1, e0 if e0 is not None else "none")
        if spanw is None and ln.startswith("WARNING flip-span"):
            spanw = i + 1
        if warn is None and "WARNING" in ln and not ln.startswith("WARNING flip-span") and not (neon_here and neon[0] != 0):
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
    if tmax < END_T:   # a halted board's capture too (R0582's ranking, his "lascia cosi'" on its F-7; Gate 3 TA-6)
        r1.append(("SHORT-CAPTURE", {"last_t": tmax}))
    lastr = rings[-1] if rings else -1
    after = [i for (i, _, _) in statuses if i > lastr]
    drained = any(not any(B.is_ring(lines[x]) for x in range(a + 1, b)) for a, b in zip(after, after[1:]))
    torn_rec = open_tail is not None and len(open_tail) >= 2 and (open_tail.startswith("[USBH] ") or "[USBH] ".startswith(open_tail))
    if torn_rec or not drained:
        r1.append(("LOG-NOT-DRAINED", {"status_after_last_record": len(after)}))
    mark("1", "capture", len(r1) > 0, ", ".join(x for x, _ in r1) if r1 else ("complete to t=%d" % tmax), soft, (pre + r1[0][0]) if r1 else None, r1[0][1] if r1 else None)

    # 2
    r2 = []
    tag = None
    if len(ban) == 1:
        body = ban[0][len("=== Aminds IMAGE: "):]
        tag = body.split(" [")[0] if " [" in body else "?"
        if tag != WANT:
            r2.append(("WRONG-IMAGE", {"tag": tag}))
        inside = body[body.find(" [") + 2:body.rfind("]")] if " [" in body and "]" in body else ""
        n_simd = inside.split(" ").count(SIMD)
        if n_simd != 1:
            r2.append(("WRONG-IMAGE", {"simd": "absent" if n_simd == 0 else "twice"}))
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
        cl = clean_of(cleans[0])
        if cl is None:
            r2.append(("CLEAN-LINE-GRAMMAR", {}))
        else:
            if cl[0] != WANT_RULE:
                r2.append(("CLEAN-RULE", {"rule": cl[0]}))
            if g is not None:
                rows = TALL_CLEAN_ROWS if g["height"] >= TALL else g["height"]
                if cl[1] != rows * g["pitch"]:
                    r2.append(("CLEAN-LEN", {"len": cl[1], "want": rows * g["pitch"]}))
    miss = [i for (i, _, ln) in flips if not isinstance(B.tokval(ln, "fcl"), int) or not isinstance(B.tokval(ln, "fcmax"), int)]
    if miss:
        r2.append(("KEYS-ABSENT", {"line": miss[0] + 1}))
    mark("2", "image", len(r2) > 0, ", ".join(x for x, _ in r2) if r2 else "tag %s, simd=neon once, both boot lines, the keys" % tag, soft,
         (pre + r2[0][0]) if r2 else None, r2[0][1] if r2 else None)

    # 3
    r3 = []
    if neon is not None:
        r3.append(("NEON-NOT-EXECUTED", {"core": neon[0], "line": neon[1]}))
    if stall is not None:
        r3.append(("CORES-STALL", {"line": stall}))
    if fatal is not None:
        r3.append(("FATAL", {"line": fatal[0], "ec": fatal[1]}))
    if spanw is not None:
        r3.append(("SPAN", {"line": spanw}))
    if warn is not None:
        r3.append(("WARNING", {"line": warn}))
    if init_fail is not None:
        r3.append(("INIT-FAILED", {}))
    elif halted is not None:
        r3.append(("DENISE-RING" if halted == "5" else "STAGE-STOPPED", {"code": halted}))
    if drop is not None:
        r3.append(("DENISE-RING", {"rows_dropped": drop}))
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

    # 3g
    if g is None:
        mark("3g", "grant", False, "not read")
    else:
        ns = []
        for (_, _, ln) in statuses:
            k = ln.find(" flip: on n=")
            if k >= 0:
                v = ln[k + len(" flip: on n="):].split(" ")[0]
                if B.num(v):
                    ns.append(int(v))
        n = 0 if not ns else ([x for x in ns if x != BUFFERS] + [BUFFERS])[0]
        tall = g["form"] == "WIDE" and g["hdr_h"] == TALL and g["tall"] is None
        if not ns:
            # Gate 3 TA-4 (the RED run, I-G2-C0-BOOT): no status line, no n - not read, never n=0
            mark("3g", "grant", False, "not read (no n on any status line)")
        elif tall and n != BUFFERS:
            mark("3g", "grant", True, "TALL, n=%d" % n, "STOP", "TALL-BUT-N4", {"n": n})
        elif tall:
            mark("3g", "grant", False, "TALL, n=5")
            if g["width"] > 784 or g["height"] > TALL:
                notes.append("REPORTED: R1 TALL-PADDED off_x=%g off_y=%g" % ((g["width"] - 784) / 2.0, (g["height"] - TALL) / 2.0))
        else:
            nm = g["form"] + ("-NARROW" if g["narrow"] is not None else "") + ("-572" if g["hdr_h"] == TALL else "")
            mark("3g", "grant", False, "NOT TALLER %s" % nm)
            notes.append("REPORTED: R1 NOT TALLER form=%s" % nm)

    # 3n
    hit3n = None
    for (_, _, la), (_, tb, lb) in zip(flips, flips[1:]):
        a, b, mx = B.tokval(la, "fl"), B.tokval(lb, "fl"), B.tokval(lb, "fcmax")
        if isinstance(a, int) and isinstance(b, int) and isinstance(mx, int) and mx == 0 and b - a >= FL_STEP:
            hit3n = (tb, b - a)
            break
    mark("3n", "noclean", hit3n is not None, "t=%d dfl=%d fcmax=0" % hit3n if hit3n else "no", "STOP-NOCLEAN", "FCMAX-0",
         {"t": hit3n[0], "dfl": hit3n[1]} if hit3n else None)

    # 4
    (st, why), ans = B.statement(stmt, ASK)
    c4 = []
    if ans.get("sprites_wrong") == "yes":
        c4.append("SPRITES")
    if ans.get("sound_wrong") == "yes":
        c4.append("SOUND")
    if ans.get("streaks_or_tearing_seen") == "yes":
        c4.append("STREAKS-TEAR")
    if ans.get("picture_sound_usual") == "no":
        c4.append("NOT-USUAL")
    mark("4", "words", len(c4) > 0, " + ".join(c4) if c4 else "as expected", "STOP-STATEMENT", " + ".join(c4) if c4 else None)

    # 5
    stop = menu_at if menu_at is not None else len(lines)
    legw = [(i, t, ln) for (i, t, ln) in statuses if i < stop and t <= LEG_T]
    bw, bwhy = r0582_windows(base)
    first, low = None, None
    leads = []
    for (i, t, ln) in legw:
        ld, lt = B.lead_late(ln)
        rt = B.tokval(ln, "ratio")
        th = B.tokval(ln, "throttled")
        if isinstance(ld, int):
            leads.append((t, ld))
            if low is None or ld < low[1]:
                low = (t, ld)
        if first is None and ((ld is not None and ld < LIMIT) or rt != 100 or (t >= THROTTLE_FROM and isinstance(th, int) and th != 0)):
            first = (t, ld, lt, rt)
    seen_t = [t for (_, t, _) in legw]
    legend = max(seen_t) if seen_t else 0
    if first is not None:
        t, ld, lt, rt = first
        dg = {"t": t, "lead": ld, "late": lt, "ratio": rt}
        if low is not None:
            dg["worst_t"], dg["worst_lead"] = low
        if bw is None:
            mark("5", "rule L", True, "t=%d, R0582's capture %s" % (t, bwhy), "FAIL RULE-L", "window t=%d; BASE-ABSENT; structure %s" % (t, cck), dg)
        else:
            bl, bt = bw.get(t, (None, None))
            dg["r0582_lead"], dg["r0582_late"] = bl, bt
            mark("5", "rule L", True, "t=%d lead=%s" % (t, ld), "FAIL RULE-L", "window t=%d; R0582 lead=%s late=%s; structure %s" % (t, bl, bt, cck), dg)
    elif legend < LEG_T or [x for x in NEED_T if x not in seen_t]:
        mark("5", "rule L", True, "short leg, t=%d" % legend, soft, pre + "RULE-L-SHORT", {"leg_last": legend})
    elif bw is None:
        mark("5", "rule L", True, "R0582's capture %s" % bwhy, "BASE-ABSENT", bwhy.replace(" ", "-"), {"leg_last": legend})
    else:
        mark("5", "rule L", False, "held to t=%d" % legend)
    # R2, the context against R0582
    if not leads:
        notes.append("REPORTED: R2 VS-R0582 no window with a lead_min_us")
    else:
        wt, wv = sorted(leads, key=lambda p: (p[1], p[0]))[0]
        r2txt = "REPORTED: R2 VS-R0582 windows=%d negative=%d worst=%d@t=%d median=%s" % (len(leads), len([1 for _, v in leads if v < 0]), wv, wt,
                                                                                          fmt_mid(mid([v for _, v in leads])))
        if bw is None:
            r2txt += " (R0582's capture absent or altered: no comparison)"
        else:
            bl = [(t, v[0]) for t, v in sorted(bw.items()) if t <= LEG_T and isinstance(v[0], int)]
            bwt, bwv = sorted(bl, key=lambda p: (p[1], p[0]))[0]
            r2txt += " | R0582 windows=%d negative=%d worst=%d@t=%d median=%s" % (len(bl), len([1 for _, v in bl if v < 0]), bwv, bwt, fmt_mid(mid([v for _, v in bl])))
            ch = [(t, v - bw[t][0]) for t, v in leads if t in bw and isinstance(bw[t][0], int)]
            if ch:
                dn = sorted(ch, key=lambda p: (p[1], p[0]))[0]
                up = sorted(ch, key=lambda p: (-p[1], p[0]))[0]
                r2txt += " | change: largest fall %d@t=%d, largest rise %+d@t=%d, %d windows compared (a rise is not a gain of the kernel)" % (dn[1], dn[0], up[1], up[0], len(ch))
        notes.append(r2txt)

    # 6
    if st == "missing" or st == "badkey":
        mark("6", "statement", True, why, "NO-STATEMENT", "MISSING" if st == "missing" else "BADKEY")
    elif st == "words":
        mark("6", "statement", True, why, "NEEDS-KEY", why)
    else:
        mark("6", "statement", False, "ok")

    # REPORTED R3, R4, R5
    if ans.get("stutter_or_flashing_seen") == "yes":
        notes.append("REPORTED: R3 STUTTER stutter_or_flashing_seen=yes")
    if ans.get("firmware_same") == "no":
        notes.append("REPORTED: R4 FW-CHANGED firmware_same=no")
    mx = [B.tokval(ln, "fcmax") for (_, _, ln) in flips]
    mx = [v for v in mx if isinstance(v, int)]
    if mx:
        pairs = [(B.tokval(ln, "fcl"), B.tokval(ln, "fl")) for (_, _, ln) in flips]
        pairs = [(a, b) for a, b in pairs if isinstance(a, int) and isinstance(b, int)]
        fcl, fl = pairs[-1] if pairs else (0, 0)
        notes.append("REPORTED: R5 fcmax_max=%d fcl=%d fl=%d (recorded, not judged)" % (max(mx), fcl, fl))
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
            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s | DIGITS: %s" % (r, got[r][0], got[r][1], " ".join("%s=%s" % (k, got[r][2][k]) for k in sorted(got[r][2])) or "-"))
    say.extend(notes)
    return say, (v, c, dg)


def selftest():
    ok = ec_of_core0("[SMP] FATAL core 0 el=1 vec=0 esr=0x1E000000 elr=0x0000000000081234 far=0x0000000000000000 spsr=0x00000000600003C5 ec=fp-simd-trap halted") == "fp-simd-trap"
    ok = ok and ec_of_core0("[SMP] FATAL core 0 el=1 vec=0 esr=1E000000 elr=0x0 far=0x0 spsr=0x0 ec=fp-simd-trap halted") is None
    ok = ok and ec_of_core0("[SMP] FATAL core 0 el=1 vec=0 esr=0x96000045 elr=0x0 far=0x0 spsr=0x0 ec=dabt-same halted") == "dabt-same"
    ok = ok and latched_faults("x smp=3/3 wk=1/2/3 WARNING smp: core 1 fault esr=0x1E000000 elr=0x0 far=0x0 el=1 vec=0 benchmark=void") == [(1, 7)]
    ok = ok and latched_faults("x WARNING smp: core 3 fault esr=0x96000045 elr=0x0") == [(3, 0x25)]
    bw, _ = r0582_windows(R0582_LOG)
    ok = ok and bw is not None and bw.get(10) == (78, 0) and bw.get(110) == (-1920, 1)
    ok = ok and LADDER.index("4") == LADDER.index("3n") + 1 and LADDER.index("5") == LADDER.index("4") + 1
    print("[%s] read_s1b_r0583.py selftest (the core-0 FATAL's ec, the latched fault's EC from esr; R0582's capture pinned, t=10 +78/0, t=110 -1920/1; his words before "
          "rule L; the injected cases are inject_s1_r0583.py's)" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if len(argv) > 1 and argv[1] == "--selftest":
        return selftest()
    second, cck, base, pos = False, "NOT-GIVEN", R0582_LOG, []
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
