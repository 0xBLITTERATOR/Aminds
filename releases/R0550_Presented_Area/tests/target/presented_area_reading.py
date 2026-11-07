#!/usr/bin/env python3
"""R0550 (ADR-0058 Amendment A3, RATIFIED 2026-11-02; specs/presented_area.md section 8) THE READING OF THE PRESENTED-AREA SITTING ("Parte P"),
the rule declared BEFORE any capture. The sitting is Francesco's alone; this script only reads what he brings back.

    python3 -I -B presented_area_reading.py [options] --p1 CAP --p2 CAP --p3 CAP --p4 CAP --p5 CAP
        --p1 .. --p5       the five captures: P1 State of the Art (stop t=260), P2 Capricorn One (250), P3 Workbench 1.3 (200), P4 State of the Art with the
                           keyboard, on the P image (180), P5 the same on the control image r0549-bench-f (180)
        --statement FILE   statement.txt (section 9.3's fixed keys); absent or a key missing: row 3, "not a pass" (silence is not consent)
        --repeated P1,P4   the captures given are the REPEAT of an invalid boot of that number; invalid again = STOP (row 1)
        --p-name NAME      the P image's banner name (default r0550-bench-p; the integrated image of a joint visit has another name: spec 9.1 (iii))
        --no-grammar       do not run R0543's two old grammar checkers and R0546's flip grammar on P1-P4 (the self-test does not, on its synthetic text)
    python3 -I -B presented_area_reading.py --selftest
                           every row, the validity cases and the grant/keyboard cases on synthetic captures, each through the Perl second reader
                           (presented_area_reading_2.sh), which must print the same canonical line

It IMPORTS by path, without editing them, R0543's capture reader (default_flip_rule.py: R0542's picocom strip and cut-tail rule, the banner, the status
lines, the two old grammar checkers). It READS WORDS, NOT PROSE: a value that is not one of a key's words raises a usage error (exit 2) and the session asks
which word he means; it never maps his prose to a key (R0546 11.5).

VALID CAPTURES (a failed one is INVALID: the boot is repeated once; invalid again, given with --repeated, is a STOP): complete to the stop with every field
the rule reads on every status line (throttled, ratio, the five loss counters, kbd_present, kbd_packets; on P1-P3 the flip block's fstall, fmis, mix), no
duplicate t, the banner name (P image or r0549-bench-f for P5) and the title's diskette, on P1-P4 the tokens flip-core=on flip-cut=on, no research token, no
cores: block, on P1-P4 the boot line "[R0550] presented area: ..." (a missing one is an invalid image); on P4 and P5 the keyboard validity of row 6.

THE ROWS (ordered; the first that applies decides; a row whose bullets are all non-deciding does not apply):
 1 STOP     any FATAL or WARNING line (P1-P5); on P1-P3: throttled other than 0x00000000, ' flip: refused', ' flip: torn', the last status line's fstall, fmis or
            mix not 0, ratio below 100 on a status line after t=30
 2 NOT WIDENED  a P1-P4 boot line that is not the wide one (672 x 512 ...; "the standard window only" is the fallback) or n other than 5 on the first status line
 3 NOT A PASS   no statement, or a key missing
 4 STOP     tearing not 'gone' on any of the three (the worst decides)
 5 STOP     picture_sound_usual: no, or stutter_or_flashing_seen: yes, or firmware_same: no
 6 STOP / PARTIAL  the keyboard comparison, on the last status line of P4 and P5: P5 all zero and P4 any above zero = STOP (attribution by the P4 image's name);
            P5 above zero and P4 above P5 on some counter = PARTIAL; P5 above zero and P4 <= P5 on all = pre-exists (non-deciding); both zero = non-deciding
 7 PARTIAL  capricorn_p_whole: no, wb13_centred: no, sota_more_border: no, or right_strip: obvious
 8 PASS     otherwise; with lag_noticed: yes it is 'PASS, REOPENED' (waits for his word)
Exit codes: 0 PASS, 5 PASS REOPENED, 3 STOP, 4 PARTIAL, 6 NOT WIDENED, 7 NOT A PASS, 1 INVALID (a boot to repeat; no row is read), 2 usage.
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
SECOND = os.path.join(HERE, "presented_area_reading_2.sh")
FLIP_GRAMMAR = os.path.join(ROOT, "tests/check_flip_log_grammar.sh")


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


r43 = _load("r0543_rule", os.path.join(ROOT, "releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py"))

P_NAME, C_NAME = "r0550-bench-p", "r0549-bench-f"
# number -> (title key, stop t, image role)
BOOTS = {1: ("sota", 260, "P"), 2: ("capricorn", 250, "P"), 3: ("wb13", 200, "P"), 4: ("sota", 180, "P"), 5: ("sota", 180, "C")}
WARM = 30
RATIO_MIN = 100
KBD_FROM, KBD_TO, KBD_MIN_WINDOWS = 20, 170, 8
# Amendment K1 (2026-11-07, written before P4's repeat and P5 were captured; specs/presented_area.md section 8.K1): the REST windows are the three 5 s
# windows ending at t=10, 15, 20 (before the sheet's movement starts at t=20; the window ending at t=5 counts from the boot and is left out). A window between
# t=20 and t=170 carries movement when its packets exceed the highest rest window by more than 10 % (KBD_MARGIN_NUM / KBD_MARGIN_DEN, integers): the rest
# windows of the two P4 captures of 2026-11-06/07 spread 629..640 (1.7 %), the smallest movement window read 739 (17 % over 630).
KBD_REST_ENDS = (10, 15, 20)
KBD_MARGIN_NUM, KBD_MARGIN_DEN = 11, 10
LOSS = ("uart_rx_overruns", "kbd_seq_gaps", "kbd_bad_sync", "kbd_bad_frame", "in_refused")
STATUS_FIELDS = ("throttled", "ratio", "kbd_present", "kbd_packets") + LOSS
TEAR = ["gone", "less", "as-before", "worse"]
YN = ("yes", "no")
# Amendment B1 (Francesco's decision R0550 Q-BORDO, 2026-11-07; spec 8.B1): sota_more_border takes a third word, 'indistinct' (his "non si distingue"),
# which does not fire row 7 only beside the optional key wb13_border_bands: yes (the border's bands seen on Workbench 1.3, equal on both sides) and
# capricorn_p_whole: yes; without them it is row 7, PARTIAL, as 'no' is
ENUM = {"capricorn_p_whole": YN, "sota_more_border": ("yes", "no", "indistinct"), "wb13_centred": YN, "right_strip": ("none", "thin", "obvious"),
        "sota_tearing": TEAR, "capricorn_tearing": TEAR, "wb13_tearing": TEAR,
        "picture_sound_usual": YN, "stutter_or_flashing_seen": YN, "lag_noticed": YN, "firmware_same": YN}
OPTIONAL = {"wb13_border_bands": YN}
BOOT_LINE = re.compile(r"^\[R0550\] presented area: (\d+) x (\d+)(.*)$")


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


def inspect(num, path, p_name, grammar):
    """-> (facts dict, invalid list, hard list); every code is 'P<n>:<what>'"""
    title, stop, role = BOOTS[num]
    tag = "P%d" % num
    inv, hard = [], []
    if path is None or not os.path.exists(path):
        return None, [tag + ":missing"], hard
    cap = r43.load(path)
    f = {"cap": cap, "name": cap["name"], "title": title, "role": role}
    if cap["warn"]:
        hard.append(tag + ":warning")
    if cap["fatal"]:
        hard.append(tag + ":fatal")
    want = p_name if role == "P" else C_NAME
    if cap["name"] != want:
        inv.append(tag + ":name")
    if r43.title_of(cap["disk"]) != title:
        inv.append(tag + ":disk")
    if cap["t_dups"]:
        inv.append(tag + ":dup")
    if cap["cores_block"] or [t for t in cap["toks"] if t in r43.RESEARCH or t.startswith("cores-depth=")]:
        inv.append(tag + ":research")
    if role == "P" and not ("flip-core=on" in cap["toks"] and "flip-cut=on" in cap["toks"]):
        inv.append(tag + ":flags")
    st = cap["status"]
    if not st or max(t for t, _ in st) < stop:
        inv.append(tag + ":early")
    for t, l in st:
        bad = [k for k in STATUS_FIELDS if r43.fld(l, k) is None]
        if num <= 3 and flip_block(l) is None and " flip: refused" not in l and " flip: torn" not in l:
            bad.append("flip")
        if bad:
            inv.append(tag + ":fields")
            break
    # the boot line (P1-P4)
    f["boot"] = None
    if role == "P":
        for l in cap["body"].split("\n"):
            m = BOOT_LINE.match(l)
            if m:
                f["boot"] = (int(m.group(1)), int(m.group(2)), "standard window only" in m.group(3))
                break
        if f["boot"] is None:
            inv.append(tag + ":noboot")
    # row 1 facts (P1-P3)
    if num <= 3:
        for t, l in st:
            thr = re.search(r"throttled=0x([0-9a-fA-F]+)", l)
            if thr and int(thr.group(1), 16) != 0:
                hard.append(tag + ":throttled")
                break
        if any(" flip: refused" in l for _, l in st):
            hard.append(tag + ":refused")
        if any(" flip: torn" in l for _, l in st):
            hard.append(tag + ":torn")
        if any(t > WARM and (r43.num(l, "ratio") or 0) < RATIO_MIN and r43.fld(l, "ratio") is not None for t, l in st):
            hard.append(tag + ":ratio")
        last = st[-1][1] if st else ""
        blk = flip_block(last)
        if blk is not None:
            for k in ("fstall", "fmis", "mix"):
                v = first_int(blk, k)
                if v is None:
                    inv.append(tag + ":fields")
                elif v != 0:
                    hard.append(tag + ":" + k)
    # the grant: the first status line's n
    f["n"] = None
    if st:
        f["n"] = first_int(flip_block(st[0][1]), "n") if flip_block(st[0][1]) is not None else None
    # P4, P5: the keyboard
    if num >= 4:
        # K1: kbd_present is NOT read (a mouse alone never sets it: firmware/rp2040/src/main.c, tuh_hid_mount_cb, keyboard branch only)
        pk = {t: r43.num(l, "kbd_packets") for t, l in st}
        rest = [pk[t] - pk[t - 5] for t in KBD_REST_ENDS if pk.get(t) is not None and pk.get(t - 5) is not None]
        wins = 0
        if len(rest) == len(KBD_REST_ENDS):
            top = max(rest)
            wins = sum(1 for t in pk if KBD_FROM <= t - 5 and t <= KBD_TO and pk.get(t - 5) is not None and pk[t] is not None
                       and KBD_MARGIN_DEN * (pk[t] - pk[t - 5]) > KBD_MARGIN_NUM * top)
        # K1: the loss is the rise of each counter from the line at t=KBD_FROM to the last line at or before t=KBD_TO (the music with the mouse moved);
        # the boot's count (at t=KBD_FROM) is reported, never deciding
        lines = dict(st)
        l0 = lines.get(KBD_FROM)
        endt = max((t for t in lines if t <= KBD_TO), default=None)
        if len(rest) < len(KBD_REST_ENDS) or wins < KBD_MIN_WINDOWS or l0 is None or endt is None or endt < KBD_TO:
            inv.append(tag + ":kbdvalid")
        l1 = lines.get(endt, "") if endt is not None else ""
        f["loss"] = {k: (r43.num(l1, k) or 0) - (r43.num(l0 or "", k) or 0) for k in LOSS}
        f["loss_boot"] = {k: (r43.num(l0 or "", k) or 0) for k in LOSS}
        f["kbd_windows"] = wins
    if grammar and role == "P" and not [c for c in inv if c.startswith(tag + ":") and c != tag + ":noboot"]:
        msgs = r43.run_grammar(cap)
        fd, p = tempfile.mkstemp(prefix="r0550_fg.")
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
    return f, sorted(set(inv)), sorted(set(hard))


# ---------------------------------------------------------------------------------------------------------------- the keyboard comparison (row 6)
def kbd_verdict(f4, f5, p_name):
    a, b = f4["loss"], f5["loss"]
    if all(v == 0 for v in b.values()):
        if any(v > 0 for v in a.values()):
            return "stop-r0550" if f4["name"] == "r0550-bench-p" else "stop-image"
        return "none-seen"
    if any(a[k] > b[k] for k in LOSS):
        return "partial"
    return "pre-exists"


# ---------------------------------------------------------------------------------------------------------------- the rows (ordered; mutate_presented_reading.sh reorders them)
ROWS = [
    (1, "hard stop", lambda f: "STOP", lambda f: bool(f["hard"])),
    (2, "not widened", lambda f: "NOT WIDENED", lambda f: f["notwide"]),
    (3, "no statement", lambda f: "NOT A PASS", lambda f: f["nost"] or bool(f["missing"])),
    (4, "tearing not gone", lambda f: "STOP", lambda f: f["worst"] != "gone"),
    (5, "picture, sound, stutter or firmware", lambda f: "STOP",
     lambda f: f["st"].get("picture_sound_usual") == "no" or f["st"].get("stutter_or_flashing_seen") == "yes" or f["st"].get("firmware_same") == "no"),
    (6, "keyboard", lambda f: "STOP" if f["kbd"].startswith("stop") else "PARTIAL", lambda f: f["kbd"].startswith("stop") or f["kbd"] == "partial"),
    (7, "picture by his statement", lambda f: "PARTIAL",
     lambda f: f["st"].get("capricorn_p_whole") == "no" or f["st"].get("wb13_centred") == "no" or f["st"].get("sota_more_border") == "no" or f["st"].get("right_strip") == "obvious"
     or (f["st"].get("sota_more_border") == "indistinct" and f["st"].get("wb13_border_bands") != "yes")),
    (8, "otherwise", lambda f: "PASS, REOPENED" if f["st"].get("lag_noticed") == "yes" else "PASS", lambda f: True),
]
EXIT = {"PASS": 0, "PASS, REOPENED": 5, "STOP": 3, "PARTIAL": 4, "NOT WIDENED": 6, "NOT A PASS": 7, "INVALID": 1}


def evaluate(paths, statement, repeated, p_name, grammar, out=print):
    """-> (outcome, row, canonical line)"""
    facts, inv, hard = {}, [], []
    for n in range(1, 6):
        f, i, h = inspect(n, paths.get(n), p_name, grammar)
        facts[n] = f
        if i and ("P%d" % n) in repeated:
            hard.append("P%d:invalid-again" % n)
        else:
            inv += i
        hard += h
    for n in range(1, 6):
        out("  P%d: %s" % (n, "no capture" if facts[n] is None else "%s, %s, last t=%s" % (facts[n]["name"], facts[n]["title"], facts[n]["cap"]["status"][-1][0] if facts[n]["cap"]["status"] else "-")))
    for n in (4, 5):
        if facts[n] is not None and "loss" in facts[n]:
            out("  P%d keyboard: %d movement windows (t=%d..%d, floor %d); loss t=%d..%d %s; at boot (t=%d, not deciding) %s" % (
                n, facts[n]["kbd_windows"], KBD_FROM, KBD_TO, KBD_MIN_WINDOWS, KBD_FROM, KBD_TO,
                " ".join("%s=%d" % (k, facts[n]["loss"][k]) for k in LOSS), KBD_FROM, " ".join("%s=%d" % (k, facts[n]["loss_boot"][k]) for k in LOSS)))
    hard, inv = sorted(set(hard)), sorted(set(inv))
    st, missing, worst = None, [], "gone"
    if statement is not None:
        st, missing = read_statement(statement)
        if not missing:
            worst = max((st[k] for k in ("sota_tearing", "capricorn_tearing", "wb13_tearing")), key=TEAR.index)
    notwide = any(facts[n] is not None and facts[n]["boot"] is not None and (facts[n]["boot"][:2] != (672, 512) or facts[n]["boot"][2] or facts[n]["n"] != 5)
                  for n in (1, 2, 3, 4))
    kbd = "not-read"
    if facts[4] is not None and facts[5] is not None and not [c for c in inv if c[:2] in ("P4", "P5")]:
        kbd = kbd_verdict(facts[4], facts[5], p_name)
    if hard:
        row, outcome = 1, "STOP"
        for r in hard:
            out("  HARD: " + r)
    elif inv:
        row, outcome = 0, "INVALID"
        for r in inv:
            out("  INVALID: %s (the boot is repeated once)" % r)
    else:
        row, outcome = 8, "PASS"
        f = {"hard": hard, "notwide": notwide, "st": st if st is not None else {}, "nost": st is None, "missing": missing, "worst": worst, "kbd": kbd}
        for n, name, oc, pred in ROWS:
            if pred(f):
                row, outcome = n, oc(f)
                out("  row %d (%s) applies: %s" % (n, name, outcome))
                break
    if kbd.startswith("stop"):
        out("  keyboard: " + ("R0550 introduced the loss (P4 ran on the R0550-alone image)" if kbd == "stop-r0550" else "THIS IMAGE introduced the loss (P4 is not the R0550-alone image; R0550 and R0551 are not told apart here)"))
    elif kbd != "not-read":
        out("  keyboard: " + {"partial": "PARTIAL: P4 above the control on a counter", "pre-exists": "the loss pre-exists on the control; R-KBD-SOTA confirmed, owner R-HOOK-L2",
                             "none-seen": "no loss seen in one boot each with the mouse moved (never 'proved absent')"}[kbd])
    canon = "canonical: row=%d outcome=%s exit=%d kbd=%s invalid=%s hard=%s" % (
        row, outcome.replace(" ", "_").replace(",", ""), EXIT[outcome], kbd, ",".join(inv) or "-", ",".join(hard) or "-")
    return outcome, row, canon


# ---------------------------------------------------------------------------------------------------------------- synthetic captures (self-test)
def banner(name, disk, extra=""):
    flags = " flip-core=on flip-cut=on"
    return "=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on%s%s disk=%s] ===" % (name, flags, extra, disk)


DISK = {"sota": "State of the Art (Spaceballs).adf", "capricorn": "Capricorn One (Cydonia).adf", "wb13": "Wb13_1.adf"}
BLOCK = (" flip: on n=%d cut=1 mode=O2 phi=0 m=1000 fl=%d fp=%d cdrop=0 fdrop=3 frep=4 fskip=0 fmis=%d fage=900/1800 fph=100/9800/19500 fskew=1/2/5/9 "
         "frt=150/180/240/260 hrt=300/450 hfail=0 fL=19000 fanc=3 fsync=1 fancbad=0 fstall=%d late=0 early=0 mix=%d hage_ms=400 fstkhw=688")


def synth(num, stop=None, name=None, boot="wide", n=5, thr_at=None, ratio_at=None, fstall=0, fmis=0, mix=0, extra_line=None, kbd="moving", loss=None,
          present=True, boot_loss=None, late_loss=None, rest=630, disk=None, drop_field=None, banner_extra="", flags=True, torn_at=None, refused=False, cut_tail=False):
    title, st, role = BOOTS[num]
    stop = st if stop is None else stop
    nm = name or (P_NAME if role == "P" else C_NAME)
    b = banner(nm, disk or DISK[title], banner_extra)
    if not flags:
        b = b.replace(" flip-core=on flip-cut=on", "")
    L = [b, "=== Aminds R0374 - Target Configuration ==="]
    if role == "P" and boot:
        L.append({"wide": "[R0550] presented area: 672 x 512 (periods 242..913, lines 44..299; AHRM node006F: the standard window and 8 lores pixels each side; machine data to period 907, columns 0..665 black)",
                  "std672": "[R0550] presented area: 672 x 512 (periods 258..897, the standard window only): the firmware granted width=672 for the 672 x 512 request",
                  "std": "[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): the 672 x 512 request was refused; 640 x 512 requested again"}[boot])
    L += ["[R0546] flip core: grant ok (virt_h=3072)", "[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)", "[R0546] flip core: anchored period_us=19994 r12=12345"]
    K = ("uart_rx_overruns", "kbd_seq_gaps", "kbd_bad_sync", "kbd_bad_frame", "in_refused")
    for t in range(5, stop + 1, 5):
        # K1: boot_loss is there from t=5; loss rises at t=25 (inside the music); late_loss rises at t=175 (after the window)
        lossd = {k: (boot_loss or {}).get(k, 0) + ((loss or {}).get(k, 0) if t >= 25 else 0) + ((late_loss or {}).get(k, 0) if t >= 175 else 0) for k in K}
        thx = 0x50005 if t == thr_at else 0
        ratio = 99 if t == ratio_at else 100
        if refused:
            blk = " flip: refused"
        elif t == torn_at:
            blk = " flip: torn"
        else:
            blk = BLOCK % (n if t == 5 else 5, t * 10, t * 10, fmis if t == stop else 0, fstall if t == stop else 0, mix if t == stop else 0)
        # K1: the packets rise by `rest` in every 5 s window (the RP2040's traffic at rest); movement adds `extra` in the windows after t=20 it covers:
        # "moving" every window, "wK" the first K windows (t = 25 .. 20 + 5 K), "still" none, "dead" no packets at all; "edge" / "edge1" every window,
        # by exactly 10 % of rest (not counted: the test is strict) / by one packet more (counted)
        if kbd == "dead":
            pk = 0
        else:
            extra = {"moving": 300, "still": 0, "edge": rest // 10, "edge1": rest // 10 + 1}.get(kbd)
            covered = 30 if extra is not None else int(kbd[1:])
            extra = 300 if extra is None else extra
            pk = rest * (t // 5) + extra * max(0, min((t - 20) // 5, covered))
        line = ("[R0449 KS] t=%ds frame=%d ratio=%d smp=3/3 wk=%d/2/1 fifo_empty_drains=0 max_drain_gap_us=9894%s aw: fields=250 kbd_present=%s kbd_bad_sync=%d kbd_bad_frame=%d "
                "kbd_seq_gaps=%d uart_rx_overruns=%d in_refused=%d kbd_packets=%d tx_stalls=0 throttled=0x%08x temp_mC=40000") % (
                    t, t * 50, ratio, 12000 * (t // 5), blk, "true" if present else "false", lossd["kbd_bad_sync"], lossd["kbd_bad_frame"], lossd["kbd_seq_gaps"],
                    lossd["uart_rx_overruns"], lossd["in_refused"], pk, thx)
        if drop_field and t == 40:
            line = line.replace(" " + drop_field + "=", " x" + drop_field + "=", 1)
        L.append(line)
    if extra_line:
        L.append(extra_line)
    txt = "\n".join(L) + "\n"
    if cut_tail:
        txt += "[R0449 KS] t=999s frame=1 pc=$000"
    return txt


STMT_OK = {"capricorn_p_whole": "yes", "sota_more_border": "yes", "wb13_centred": "yes", "right_strip": "thin", "sota_tearing": "gone", "capricorn_tearing": "gone",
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
    o = {"paths": {}, "statement": None, "repeated": set(), "p_name": P_NAME, "grammar": True}
    i = 0
    while i < len(argv):
        a = argv[i]
        m = re.fullmatch(r"--p([1-5])", a)
        if m:
            o["paths"][int(m.group(1))] = argv[i + 1]; i += 2
        elif a == "--statement":
            o["statement"] = argv[i + 1]; i += 2
        elif a == "--repeated":
            o["repeated"] = set(x.strip() for x in argv[i + 1].split(",") if x.strip()); i += 2
        elif a == "--p-name":
            o["p_name"] = argv[i + 1]; i += 2
        elif a == "--no-grammar":
            o["grammar"] = False; i += 1
        else:
            raise Usage("unknown argument %r" % a)
    for r in o["repeated"]:
        if not re.fullmatch(r"P[1-5]", r):
            raise Usage("--repeated: %r is not P1..P5" % r)
    return o


def selftest():
    failfast = os.environ.get("PAR_FAILFAST") == "1"
    n_ok, n_bad = 0, 0
    td = tempfile.mkdtemp(prefix="r0550_par.")
    atexit.register(shutil.rmtree, td, True)
    cnt = [0]

    def write(text):
        cnt[0] += 1
        p = os.path.join(td, "c%d.log" % cnt[0])
        open(p, "w", encoding="utf-8").write(text)
        return p

    def case(name, caps, want_outcome, want_row, statement=STMT_OK, st_kw=None, repeated=(), p_name=P_NAME, raw_statement=None, want_kbd=None):
        nonlocal n_ok, n_bad
        paths = {n: write(c) for n, c in caps.items()}
        sp = None
        if raw_statement is not None:
            sp = write(raw_statement)
        elif statement is not None:
            sp = write(stmt_text(**(st_kw or {})))
        lines = []
        try:
            outcome, row, canon = evaluate(paths, sp, set(repeated), p_name, False, out=lines.append)
        except Usage as e:
            outcome, row, canon = "USAGE", 0, "canonical: usage"
            lines.append(str(e))
        argv = []
        for n, p in sorted(paths.items()):
            argv += ["--p%d" % n, p]
        if sp:
            argv += ["--statement", sp]
        if repeated:
            argv += ["--repeated", ",".join(sorted(repeated))]
        argv += ["--p-name", p_name, "--no-grammar"]
        s2 = second_reader(argv)
        ok = outcome == want_outcome and row == want_row and (want_kbd is None or ("kbd=" + want_kbd) in canon)
        why = "" if ok else " (got %s row %d; want %s row %d)" % (outcome, row, want_outcome, want_row)
        if s2 is None:
            ok, why = False, " (second reader missing)"
        else:
            c2 = next((l for l in s2[1].splitlines() if l.startswith("canonical:")), None)
            if outcome != "USAGE" and c2 != canon:
                ok, why = False, why + " (second reader differs: %r vs %r)" % (c2, canon)
            if outcome == "USAGE" and s2[0] != 2:
                ok, why = False, why + " (second reader did not refuse: exit %d)" % s2[0]
        print("  [%s] %s -> %s%s%s" % ("PASS" if ok else "FAIL", name, outcome, " row %d" % row if row else "", why))
        if ok:
            n_ok += 1
        else:
            n_bad += 1
            if failfast:
                print("[FAIL] fail-fast: %s" % name)
                sys.exit(1)

    def good(**ov):
        c = {1: synth(1), 2: synth(2), 3: synth(3), 4: synth(4), 5: synth(5)}
        for k, v in ov.items():
            c[int(k[1:])] = v
        return c

    case("all clean, every key as designed", good(), "PASS", 8)
    case("lag_noticed: yes beside it", good(), "PASS, REOPENED", 8, st_kw={"lag_noticed": "yes"})
    case("right_strip: none is as designed", good(), "PASS", 8, st_kw={"right_strip": "none"})
    case("the statement's note is free text", good(), "PASS", 8, st_kw={"note": "a: b c"})
    case("a capture ending in a cut tail still reads", good(P3=synth(3, cut_tail=True)), "PASS", 8)
    # row 1
    case("row 1: a FATAL line on P2", good(P2=synth(2, extra_line="FATAL cores-stall x")), "STOP", 1)
    case("row 1: a WARNING line on the control P5", good(P5=synth(5, extra_line="WARNING flip-mbox: x")), "STOP", 1)
    case("row 1: throttled on P1", good(P1=synth(1, thr_at=100)), "STOP", 1)
    case("row 1: throttled on P4 is not row 1 (P1-P3 only)", good(P4=synth(4, thr_at=100)), "PASS", 8)
    case("row 1: flip: refused on P3", good(P3=synth(3, refused=True)), "STOP", 1)
    case("row 1: flip: torn on P2", good(P2=synth(2, torn_at=120)), "STOP", 1)
    case("row 1: fstall on the last line of P1", good(P1=synth(1, fstall=1)), "STOP", 1)
    case("row 1: fmis on the last line of P2", good(P2=synth(2, fmis=2)), "STOP", 1)
    case("row 1: mix on the last line of P3", good(P3=synth(3, mix=1)), "STOP", 1)
    case("row 1: ratio 99 after t=30 on P1", good(P1=synth(1, ratio_at=40)), "STOP", 1)
    case("row 1: ratio 99 at t=30 itself is not after t=30", good(P1=synth(1, ratio_at=30)), "PASS", 8)
    case("row 1: ratio 99 at t=35 is after t=30", good(P2=synth(2, ratio_at=35)), "STOP", 1)
    case("row 1: ratio 99 on the control P5 is not row 1", good(P5=synth(5, ratio_at=40)), "PASS", 8)
    case("row 1: a repeated boot invalid again", good(P3=synth(3, name="r0550-bench-q")), "STOP", 1, repeated=("P3",))
    # row 2
    case("row 2: the boot line says the standard window only", good(P1=synth(1, boot="std")), "NOT WIDENED", 2)
    case("row 2: the words 'standard window only' alone decide, whatever the width", good(P3=synth(3, boot="std672")), "NOT WIDENED", 2)
    case("row 2: n other than 5 on the first status line", good(P2=synth(2, n=6)), "NOT WIDENED", 2)
    case("row 2: the fallback on P4 too", good(P4=synth(4, boot="std")), "NOT WIDENED", 2)
    case("row 2 comes before row 3 (no statement)", good(P1=synth(1, boot="std")), "NOT WIDENED", 2, statement=None)
    case("row 2 comes after row 1", good(P1=synth(1, boot="std"), P2=synth(2, extra_line="WARNING x")), "STOP", 1)
    # row 3
    case("row 3: no statement", good(), "NOT A PASS", 3, statement=None)
    case("row 3: a key missing", good(), "NOT A PASS", 3, st_kw={"firmware_same": None})
    # row 4 and the worst
    case("row 4: tearing less on one of three", good(), "STOP", 4, st_kw={"wb13_tearing": "less"})
    case("row 4: tearing as-before on sota", good(), "STOP", 4, st_kw={"sota_tearing": "as-before"})
    case("row 4: worse", good(), "STOP", 4, st_kw={"capricorn_tearing": "worse"})
    # row 5
    case("row 5: picture_sound_usual: no", good(), "STOP", 5, st_kw={"picture_sound_usual": "no"})
    case("row 5: stutter_or_flashing_seen: yes", good(), "STOP", 5, st_kw={"stutter_or_flashing_seen": "yes"})
    case("row 5: firmware_same: no", good(), "STOP", 5, st_kw={"firmware_same": "no"})
    case("row 4 before row 5", good(), "STOP", 4, st_kw={"wb13_tearing": "less", "picture_sound_usual": "no"})
    # row 6
    lossy = {"kbd_seq_gaps": 3}
    case("row 6: control clean, P4 loses, P4 is the R0550-alone image", good(P4=synth(4, loss=lossy)), "STOP", 6, want_kbd="stop-r0550")
    case("row 6: the same on the integrated image (name differs): this image", good(P1=synth(1, name="r0551-bench-i"), P2=synth(2, name="r0551-bench-i"), P3=synth(3, name="r0551-bench-i"),
         P4=synth(4, name="r0551-bench-i", loss=lossy)), "STOP", 6, p_name="r0551-bench-i", want_kbd="stop-image")
    case("row 6: the loss pre-exists (P5 > 0, P4 <= P5 on all) is not deciding", good(P5=synth(5, loss={"kbd_seq_gaps": 5}), P4=synth(4, loss=lossy)), "PASS", 8, want_kbd="pre-exists")
    case("row 6: P5 > 0 and P4 above it on some counter: PARTIAL", good(P5=synth(5, loss={"kbd_seq_gaps": 2}), P4=synth(4, loss={"kbd_seq_gaps": 2, "in_refused": 1})), "PARTIAL", 6)
    case("row 6: equal loss on both is pre-existing, not PARTIAL", good(P5=synth(5, loss=lossy), P4=synth(4, loss=lossy)), "PASS", 8, want_kbd="pre-exists")
    case("row 5 comes before row 6", good(P4=synth(4, loss=lossy)), "STOP", 5, st_kw={"picture_sound_usual": "no"})
    case("text before the banner and after the last newline (a terminal program's header and trailer) is not read", good(P1="picocom v3.1\n\nport is        : /dev/ttyUSB0\nflowcontrol    : none\n\nType [C-a] [C-h] to see available commands\nTerminal ready\n" + synth(1) + "\nThanks for using picocom\n"), "PASS", 8)
    case("row 6: both clean is non-deciding", good(), "PASS", 8, want_kbd="none-seen")
    case("row 6: in_refused alone counts", good(P4=synth(4, loss={"in_refused": 1})), "STOP", 6)
    case("row 6 comes before row 7", good(P4=synth(4, loss=lossy)), "STOP", 6, st_kw={"capricorn_p_whole": "no"})
    # row 7
    case("row 7: capricorn_p_whole: no", good(), "PARTIAL", 7, st_kw={"capricorn_p_whole": "no"})
    case("row 7: wb13_centred: no", good(), "PARTIAL", 7, st_kw={"wb13_centred": "no"})
    case("row 7: sota_more_border: no", good(), "PARTIAL", 7, st_kw={"sota_more_border": "no"})
    case("B1: indistinct beside wb13_border_bands: yes is PASS", good(), "PASS", 8, st_kw={"sota_more_border": "indistinct", "wb13_border_bands": "yes"})
    case("B1: indistinct without wb13_border_bands is row 7", good(), "PARTIAL", 7, st_kw={"sota_more_border": "indistinct"})
    case("B1: indistinct beside wb13_border_bands: no is row 7", good(), "PARTIAL", 7, st_kw={"sota_more_border": "indistinct", "wb13_border_bands": "no"})
    case("B1: indistinct and the p not whole is row 7", good(), "PARTIAL", 7, st_kw={"sota_more_border": "indistinct", "wb13_border_bands": "yes", "capricorn_p_whole": "no"})
    case("B1: wb13_border_bands: no beside sota_more_border: yes does not decide", good(), "PASS", 8, st_kw={"wb13_border_bands": "no"})
    case("B1 usage: wb13_border_bands in prose is refused", good(), "USAGE", 0, st_kw={"wb13_border_bands": "fasce blu"})
    case("row 7: right_strip: obvious", good(), "PARTIAL", 7, st_kw={"right_strip": "obvious"})
    # validity
    case("invalid: P3 missing", {1: synth(1), 2: synth(2), 4: synth(4), 5: synth(5)}, "INVALID", 0)
    case("invalid: P2 ends early", good(P2=synth(2, stop=200)), "INVALID", 0)
    case("invalid: P1 wrong diskette", good(P1=synth(1, disk=DISK["wb13"])), "INVALID", 0)
    case("invalid: P1 wrong image name", good(P1=synth(1, name="r0549-bench-f")), "INVALID", 0)
    case("invalid: P5 is not the control image", good(P5=synth(5, name=P_NAME)), "INVALID", 0)
    case("invalid: no boot line on P2", good(P2=synth(2, boot=None)), "INVALID", 0)
    case("invalid: a research token", good(P3=synth(3, banner_extra=" cores-k=on")), "INVALID", 0)
    case("invalid: flip-core/flip-cut missing in the banner of P1", good(P1=synth(1, flags=False)), "INVALID", 0)
    case("invalid: a status line missing kbd_packets", good(P4=synth(4, drop_field="kbd_packets")), "INVALID", 0)
    case("invalid: a status line missing throttled on P2", good(P2=synth(2, drop_field="throttled")), "INVALID", 0)
    case("K1 valid: kbd_present false on P4 and P5 (a mouse alone never sets it)", good(P4=synth(4, present=False), P5=synth(5, present=False)), "PASS", 8)
    case("K1 invalid: P4 at rest only (packets rise, no movement)", good(P4=synth(4, kbd="still")), "INVALID", 0)
    case("K1 invalid: P5 at rest only", good(P5=synth(5, kbd="still")), "INVALID", 0)
    case("K1 invalid: every window exactly 10 % over rest (the test is strict)", good(P4=synth(4, kbd="edge")), "INVALID", 0)
    case("K1 valid: every window one packet over the 10 %", good(P4=synth(4, kbd="edge1")), "PASS", 8)
    case("K1 valid: a higher rest level scales the bar", good(P4=synth(4, rest=1000)), "PASS", 8)
    case("K1: a loss at boot alone (before t=20) is not deciding", good(P4=synth(4, boot_loss={"uart_rx_overruns": 1})), "PASS", 8, want_kbd="none-seen")
    case("K1: a boot loss on P5 does not make P4's music loss pre-existing", good(P5=synth(5, boot_loss={"uart_rx_overruns": 3}), P4=synth(4, loss={"uart_rx_overruns": 1})), "STOP", 6, want_kbd="stop-r0550")
    case("K1: a loss after t=170 is not counted", good(P4=synth(4, late_loss={"kbd_seq_gaps": 2})), "PASS", 8, want_kbd="none-seen")
    case("K1 invalid: P4 cut before t=170", good(P4=synth(4, stop=165)), "INVALID", 0)
    case("invalid: no keyboard traffic on P5 (packets never rise)", good(P5=synth(5, kbd="dead")), "INVALID", 0)
    case("invalid: P4 traffic in 5 windows", good(P4=synth(4, kbd="w5")), "INVALID", 0)
    case("invalid: P4 traffic in 7 windows (the floor is 8)", good(P4=synth(4, kbd="w7")), "INVALID", 0)
    case("valid: P4 traffic in exactly 8 windows", good(P4=synth(4, kbd="w8")), "PASS", 8)
    case("valid: P5 traffic in exactly 8 windows", good(P5=synth(5, kbd="w8")), "PASS", 8)
    case("invalid is read before the statement", good(P2=synth(2, stop=200)), "INVALID", 0, statement=None)
    # usage: his words
    case("usage: tearing in prose is refused, never mapped", good(), "USAGE", 0, st_kw={"sota_tearing": "quasi sparito"})
    case("usage: a yes/no key given other words", good(), "USAGE", 0, st_kw={"lag_noticed": "forse"})
    case("usage: a line that is not key: value", good(), "USAGE", 0, raw_statement="capricorn_p_whole yes\n")
    # structural: the ordered rows
    order = [r[0] for r in ROWS]
    ok = order == [1, 2, 3, 4, 5, 6, 7, 8]
    print("  [%s] structure: the rows are in the order 1..8 (%s)" % ("PASS" if ok else "FAIL", order))
    n_ok, n_bad = (n_ok + 1, n_bad) if ok else (n_ok, n_bad + 1)
    if not ok and failfast:
        print("[FAIL] fail-fast: row order")
        sys.exit(1)
    # the real flip grammar checker accepts the synthetic text (the fixtures are not a looser grammar than the board's)
    p = write(synth(1))
    r = subprocess.run(["bash", FLIP_GRAMMAR, p], capture_output=True, text=True)
    ok = r.returncode == 0
    print("  [%s] fixture: check_flip_log_grammar.sh accepts the synthetic P1 capture" % ("PASS" if ok else "FAIL"))
    n_ok, n_bad = (n_ok + 1, n_bad) if ok else (n_ok, n_bad + 1)
    if not ok and failfast:
        print("[FAIL] fail-fast: grammar fixture")
        sys.exit(1)
    print("presented_area_reading --selftest: %d PASS, %d FAIL" % (n_ok, n_bad))
    return 0 if n_bad == 0 else 1


def main(argv):
    if argv[:1] == ["--selftest"]:
        return selftest()
    try:
        o = parse_args(argv)
        outcome, row, canon = evaluate(o["paths"], o["statement"], o["repeated"], o["p_name"], o["grammar"])
    except Usage as e:
        print("usage error: %s" % e)
        return 2
    print("OUTCOME = %s (row %d)" % (outcome, row))
    print(canon)
    return EXIT[outcome]


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
