#!/usr/bin/env python3
# cores_sitting_rule.py - R0542 (ADR-0081 D14, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 4.5, 6.7): THE VERDICTS OF SITTING (b) and, mode `c` (R0542 Part B), SITTING (c), the tripwire.
#
# The rule exactly as ratified (ADR-0080 D14, restated by ADR-0081 D14; Francesco's R0541 Q5 "sì"), with A-Q3 = (c) applied:
#   "Sitting (b): the hash image, State of the Art, two cold boots to at least 3,000 fields; PASS iff board_compare.sh prints `PASS over n
#    fields` with n >= 3,000 on each, the two boots' [BH] lines are identical over the common prefix, no FATAL or WARNING, and every [BF]
#    equals the host's frame hash; plus a forced-wait pair of boots ... that must show the same stream and fqw > 0 and ww > 0 (a pair that
#    never waited is INVALID, not a pass)."
#   A-Q3 = (c), Francesco 2026-10-12: the forced-wait pair is valid only if fqw > 0 AND wws > 0 (ww read as the wrap waits that really
#   waited, printed as wws in the cores: block). "Every [BF]" is read as every [BF] the host script determines (ADR-0081 D8.5, N1): those
#   board_compare.sh's step 6 compares, its line `BF: <k> lines equal, <u> not compared`.
# The script implements exactly this and adds nothing to it - but for one reading Francesco made BEFORE any capture, 2026-10-12, "R0542
# riga tagliata: a.": the capture's LAST line, if the file does not end with a newline, is the cut of the power-off; it is set aside (its
# bytes and first characters printed, "not compared") and the rule reads everything before it. Only the final line, and only if it is
# unterminated; a terminated damaged line, a damaged line anywhere else, a lost line and a NUL stay DAMAGED as before. The 3,000 fields
# are board_compare.sh's `PASS over n fields` over the lines before the tail; its output must carry the `cut tail (power-off)` note (the
# tool sets the same tail aside), else the boot is a FAIL (a comparison made without the ruling did not see the tail as the ruling reads it).
#
# Inputs: the four captures (roles from the banners: H, or W by ` cores-fw=on`) and the four board_compare.sh outputs, each the tool's
# stdout and stderr followed by one line `EXIT <status>` (the run sheet's command writes it). Per boot: (i) the banner is a cores hash
# image (` smp-cores=on`, ` board-hash=on`; W also ` cores-fw=on`); (ii) the capture passes tests/check_cores_log_grammar.sh; (iii)
# board_compare.sh printed `PASS over n fields` with n >= 3,000, `EXIT 0` and its `BF: k lines equal, u not compared` line (fewer than
# 3,000 fields is a FAIL by the ratified rule; u is reported); (iv) no FATAL and no WARNING line; (v) the firmware (start4.elf of
# 2026-06-18, no armstub*.bin) is Francesco's statement - printed as a reminder, not checked. Per pair: boots 1-2 (H) - the [BH] lines
# identical over the common prefix, byte for byte, in order; boots 3-4 (W) - the same against boots 1-2's, and fqw > 0 and wws > 0 on the
# last valid status line of each W boot (cores: is cumulative), else the pair is INVALID. Reported, not judged: fqw > 0 on an H boot
# (R-QUEUE-WAIT-READING: a finding); ww; pres_inline is not read.
# Verdict: `SITTING (b): PASS | FAIL | INVALID | DAMAGED`, exit 0, 1, 4, 3. FAIL outranks DAMAGED, which outranks INVALID: a boot whose
# board_compare.sh output says DAMAGED (exit 3) is DAMAGED (a capture with a lost byte is repeated, never repaired), and a grammar failure
# in that same boot is read as its damage; any other failure is a FAIL.
# --selftest: an all-pass synthetic set and the mutants of SPEC 4.5 (a [BH] digit changed in boot 2; fqw = 0 in a W boot; wws = 0 with ww
# and fqw above 0; fqw = 0 with wws above 0; a FATAL line; n = 2,999; a missing BF: line; the roles swapped; a damaged comparison), each
# under the three readings A-Q3 offered (a: fqw alone, b: fqw or wws, c: fqw and wws - the ratified one, the only one the verdict uses), and
# each also through the second reader (cores_sitting_rule_b2.sh), which must give the same verdict under (c).
# [R0542 A1 (ADR-0081 Amendment A1 D21.2, D22.1, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a;
# A1-Q4 a."; Amends A1-4): a W boot's banner must also hold ` cores-depth=32` (the W image's working depth): a W capture without it is AN
# OLD W IMAGE (the retired forced-wait image of 63fee210, whose pair could not wait at a full queue) and the boot is a FAIL, so the retired
# boots can never be mixed into the new pair. The role is still read from ` cores-fw=on`; the rule is otherwise unchanged. The second
# reader requires and refuses the same; the self-test's "old W image" cases show both.]
# Mode c (sitting (c), R0542 Part B): the rule, its readings and its verdict are the comment block above verdict_c below; its self-test
# (selftest_c: SPEC 6.7's planted defects, each also through the second reader cores_sitting_rule_c2.sh) runs with --selftest.
# Usage: python3 -I -B cores_sitting_rule.py b <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4>
#        python3 -I -B cores_sitting_rule.py c <capricorn-boot-1> <capricorn-boot-2> <state-of-the-art-boot>
#        python3 -I -B cores_sitting_rule.py --selftest
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
GRAMMAR = os.path.join(ROOT, "tests/check_cores_log_grammar.sh")
SECOND = os.path.join(HERE, "cores_sitting_rule_b2.sh")
AQ3 = "c"   # Francesco, 2026-10-12: "A-Q3 c."
MIN_FIELDS = 3000
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
CORES = re.compile(r" cores: kind=(h|w|k) fqw=([0-9]+) ww=([0-9]+) wws=([0-9]+) mw=([0-9]+) fqt=([0-9]+) wwt=([0-9]+) mwt=([0-9]+) pend=([0-9]+) stkhw=([0-9]+)$")
EXIT = {"PASS": 0, "FAIL": 1, "DAMAGED": 3, "INVALID": 4}


def pair_valid(fqw, ww, wws, mode):
    """the forced-wait pair's validity under one of A-Q3's readings; the verdict uses AQ3 = c alone"""
    return {"a": fqw > 0, "b": fqw > 0 or wws > 0, "c": fqw > 0 and wws > 0}[mode]


# R0542, Francesco's decision D1 (2026-10-12, "R0542 seduta b: D1 a"): picocom's OWN text is not board output. Its header at the very start of
# the capture (26 lines, "picocom v3.1" through "Terminal ready", the port line's device the only variable word) and its closing block at the very
# end ("\r\n", "Terminating...", "Skipping tty reset...", "Thanks for using picocom", each line ending with a newline) are removed, matched by
# exact text and only there; a line like these anywhere else is a board line. The cut-tail rule then applies unchanged to what is left.
PC_HDR = ["picocom v3.1", "", "port is        : ", "flowcontrol    : none", "baudrate is    : 115200", "parity is      : none", "databits are   : 8",
          "stopbits are   : 1", "escape is      : C-a", "local echo is  : no", "noinit is      : no", "noreset is     : no", "hangup is      : no",
          "nolock is      : no", "send_cmd is    : sz -vv", "receive_cmd is : rz -vv -E", "imap is        : ", "omap is        : ",
          "emap is        : crcrlf,delbs,", "logfile is     : none", "initstring     : none", "exit_after is  : not set", "exit is        : no", "",
          "Type [C-a] [C-h] to see available commands", "Terminal ready"]
PC_TRL = ["Terminating...", "Skipping tty reset...", "Thanks for using picocom"]
PC_PORT = re.compile(r"^port is        : /dev/[A-Za-z0-9_./-]+$")


def pc_line_ok(i, l):
    l = l.rstrip("\r")
    return PC_PORT.match(l) is not None if i == 2 else l == PC_HDR[i]


def strip_picocom(raw):
    """(raw without picocom's header at its start and closing block at its end, the notes): exact text, only at the start and the end"""
    notes = []
    ls = raw.split("\n")
    h0 = 0                                                          # PC-START: the header is the capture's first 26 lines
    if len(ls) > h0 + len(PC_HDR) and all(pc_line_ok(i, ls[h0 + i]) for i in range(len(PC_HDR))):   # PC-EXACT-H: every line, byte for byte
        ls = ls[:h0] + ls[h0 + len(PC_HDR):]
        notes.append("picocom header removed (not board output): %d lines" % len(PC_HDR))
    t0 = len(ls) - 5                                                # PC-END: the board's last chunk, the three lines, the piece after the last newline
    if t0 >= 0 and [x.rstrip("\r") for x in ls[t0 + 1:t0 + 4]] == PC_TRL and ls[t0 + 4:] == [""]:   # PC-EXACT-T: every line, and nothing after
        pre = "\n".join(ls[:t0 + 1])
        raw = pre[:-1] if pre.endswith("\r") else pre              # the "\r\n" picocom prints before "Terminating..." goes with the block
        notes.append("picocom trailer removed (not board output): %d lines" % len(PC_TRL))
    else:
        raw = "\n".join(ls)
    return raw, notes


def split_tail3(path, pico=True):
    """(the capture's text before its cut tail, the cut tail, the picocom notes): picocom's own header and closing block (D1) are removed first, then
    the tail is the final line iff the file does not end with a newline. pico=False for a file that is not a capture (board_compare.sh's output)."""
    raw = open(path, "rb").read().decode("utf-8", errors="replace").replace("\r", "").replace("\0", "")
    notes = []
    if pico:
        raw, notes = strip_picocom(raw)
    if raw != "" and not raw.endswith("\n"):                      # CT-UNTERMINATED: only a file that does not end with a newline
        k = raw.rfind("\n") + 1                                    # CT-LASTONLY: only the final line
        return raw[:k], raw[k:], notes
    return raw, "", notes


def split_tail(path, pico=True):
    return split_tail3(path, pico)[:2]


def lines_of(path):
    return split_tail(path)[0].split("\n")


def read_boot(cap, cmp_):
    body, tail, pnotes = split_tail3(cap)
    L = body.split("\n")
    b = {"tail": tail, "pico": pnotes, "cap": cap, "name": "?", "cfg": "", "role": None, "bh": [l for l in L if l.startswith("[BH] ")], "fatal": [], "warn": [], "last": None,
         "hfqw": 0}
    for l in L:
        m = BANNER.match(l)
        if m and b["name"] == "?":
            b["name"], b["cfg"] = m.group(1), m.group(2)
        if l.startswith("FATAL") or " FATAL" in l or "[FAIL]" in l:
            b["fatal"].append(l)
        if "WARNING" in l:
            b["warn"].append(l)
        if l.startswith("[R0449 KS] t=") or l.startswith(" cores: kind="):   # part B: the t=60 status line's block, alone after the D8 block
            m = CORES.search(l)
            if m:
                b["last"] = tuple(int(m.group(i)) for i in range(2, 5))   # fqw, ww, wws
    t = b["cfg"].split()
    b["cores_hash"] = "smp-cores=on" in t and "board-hash=on" in b["cfg"]
    b["role"] = "W" if "cores-fw=on" in t else "H"
    b["depth32"] = "cores-depth=32" in t   # R0542 A1 (D21.2): the new W image says its working depth
    out = "\n".join(split_tail(cmp_, pico=False)[0].split("\n"))
    b["pnote"] = (re.search(r"^picocom header removed \(not board output\)", out, re.M) is not None) == any(n.startswith("picocom header") for n in pnotes) \
        and (re.search(r"^picocom trailer removed \(not board output\)", out, re.M) is not None) == any(n.startswith("picocom trailer") for n in pnotes)
    b["note"] = re.search(r"^cut tail \(power-off\), not compared: ", out, re.M) is not None
    m = re.search(r"^PASS over ([0-9]+) fields", out, re.M)
    b["n"] = int(m.group(1)) if m else None
    m = re.search(r"^BF: ([0-9]+) lines equal, ([0-9]+) not compared$", out, re.M)
    b["bf"] = (int(m.group(1)), int(m.group(2))) if m else None
    m = re.search(r"^EXIT ([0-9]+)\s*$", out, re.M)
    b["exit"] = int(m.group(1)) if m else None
    b["cmp_fail"] = [l for l in out.split("\n") if l.startswith(("FAIL", "REFUSED", "DAMAGED"))]
    r = subprocess.run(["bash", GRAMMAR, cap], capture_output=True, text=True)
    b["grammar"] = r.returncode == 0
    b["grammar_why"] = next((l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l), "")
    return b


def verdict_b(caps, cmps, out=print, mode=AQ3):
    boots = [read_boot(c, k) for c, k in zip(caps, cmps)]
    fails, damaged, invalid = [], [], []
    want = ["H", "H", "W", "W"]
    for i, b in enumerate(boots, 1):
        why = []
        if not b["cores_hash"]:
            why.append("not a cores hash image (the banner lacks smp-cores=on or board-hash=on)")
        if b["role"] != want[i - 1]:
            why.append("its banner says %s, boot %d is %s (the order is H H W W)" % (b["role"], i, want[i - 1]))
        if b["role"] == "W" and not b["depth32"]:   # R0542 A1 (ADR-0081 Amendment A1 D21.2): the retired W image is refused
            why.append("an old W image: its banner lacks cores-depth=32 (the retired forced-wait image; ADR-0081 A1 D21.2)")
        dmg = b["exit"] == 3
        if not b["grammar"] and not dmg:
            why.append("the grammar checker fails it: %s" % b["grammar_why"][:100])
        if b["fatal"]:
            why.append("a FATAL or [FAIL] line: %s" % b["fatal"][0][:90])
        if b["warn"]:
            why.append("a WARNING: %s" % b["warn"][0][:90])
        if b["exit"] not in (0, 3):
            why.append("board_compare.sh exit %s: %s" % (b["exit"], "; ".join(b["cmp_fail"])[:120] or "no EXIT line"))
        if b["n"] is None or b["n"] < MIN_FIELDS:
            why.append("PASS over %s fields (at least %d)" % (b["n"], MIN_FIELDS))
        if b["tail"] and not b["note"] and not dmg:
            why.append("the capture ends with an unterminated line but board_compare.sh's output has no 'cut tail (power-off), not compared' note")
        if b["pico"] and not b["pnote"] and not dmg:
            why.append("the capture holds picocom's own header or closing block but board_compare.sh's output does not say it removed them (a comparison made without D1)")
        if b["bf"] is None and not dmg:
            why.append("no 'BF: k lines equal, u not compared' line")
        state = "FAIL" if why else ("DAMAGED" if dmg else "ok")
        if why:
            fails.append(i)
        elif dmg:
            damaged.append(i)
        last = b["last"] or (0, 0, 0)
        out("boot %d (%s, %s): %s; PASS over %s fields; BF %s; exit %s; fqw %d ww %d wws %d%s%s" % (
            i, b["role"], b["name"], state, b["n"], ("%d equal, %d not compared" % b["bf"]) if b["bf"] else "-", b["exit"], last[0], last[1], last[2],
            "; " + "; ".join(why) if why else "", "; DAMAGED: " + "; ".join(b["cmp_fail"])[:120] if dmg and not why else ""))
        for x in b["pico"]:
            out("  " + x)
        if b["tail"]:
            out("  cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(b["tail"].encode("utf-8", errors="replace")),
                "".join(c if c.isprintable() else "?" for c in b["tail"][:40])))
        if b["role"] == "H" and last[0] > 0:
            out("  finding (reported, not judged): fqw = %d > 0 on an H boot - R-QUEUE-WAIT-READING re-opens" % last[0])
    def common(a, c):
        k = min(len(a), len(c))
        return next((j for j in range(k) if a[j] != c[j]), None), k
    for b in boots:   # each boot's [BH] lines over ITS valid prefix (board_compare.sh's n): one boot's transport damage is damage, never a stream difference
        b["bh"] = b["bh"][:b["n"] or 0]
    d12, k12 = common(boots[0]["bh"], boots[1]["bh"])
    p1 = d12 is None
    out("pair 1-2 (H): the [BH] lines %s over the common prefix of %d" % ("identical" if p1 else "DIFFER at [BH] line %d" % d12, k12))
    if not p1:
        fails.append("pair 1-2")
    ref = boots[0]["bh"] if len(boots[0]["bh"]) >= len(boots[1]["bh"]) else boots[1]["bh"]
    d34 = [common(ref, boots[j]["bh"]) for j in (2, 3)]
    p2 = all(d is None for d, _ in d34)
    lw = [boots[j]["last"] or (0, 0, 0) for j in (2, 3)]
    valid = all(pair_valid(f, w, s, mode) for f, w, s in lw)
    out("pair 3-4 (W): the [BH] lines %s against boots 1-2's (common prefixes %d and %d); fqw %s, ww %s, wws %s; %s under A-Q3 (%s)" % (
        "identical" if p2 else "DIFFER", d34[0][1], d34[1][1], [x[0] for x in lw], [x[1] for x in lw], [x[2] for x in lw],
        "valid" if valid else "INVALID (a pair that never waited)", mode))
    if not p2:
        fails.append("pair 3-4")
    elif not valid:
        invalid.append("pair 3-4")
    v = "FAIL" if fails else "DAMAGED" if damaged else "INVALID" if invalid else "PASS"
    out("reminder: the firmware (start4.elf of 2026-06-18, no armstub*.bin) is Francesco's statement in the run sheet's form; this script does not check it")
    out("SITTING (b): %s" % v)
    return v


# ------------------------------------------------------------------ sitting (c), R0542 Part B (commit B3)
# The rule exactly as ratified (ADR-0080 D14, restated by ADR-0081 D14 and SPEC 6.7):
#   "Sitting (c): the tripwire image, Capricorn One to t = 205 s on two cold boots (plus State of the Art to 180 s on one); all eight windows
#    t = 185-200 valid (late == fields, throttled = 0 on every status line, at least 80 counted fields of each class, the PMCCNTR/CNTPCT
#    ratio of the P class within 1e-3 of the S class's) and each window's mean of class P's busy T at or below 96,450; any window above or
#    invalid returns the milestone to him with the capture."
# "Counted fields" are read as the counted intervals of ADR-0081 D10.3 (a reading, identical on Capricorn One: A-Q1 (lxxiii)): n of the
# window's [CK] P and [CK] S lines. A window is the status line labelled t (the 5 s window ending at t: "every status line of the window"
# is that line) and its three [CK] lines. T_P = cyc_P / lines_P (the sum ratio, D14.3); the cross-check is |rho_P / rho_S - 1| <= 1e-3 with
# rho = cyc / ticks of the class's [CK] line (a class with no ticks or no cycles fails it). Exact rational arithmetic throughout.
# What the rule does not say, read from the common rules (ADR-0079 D11, ADR-0081 D14) and stated here before any capture: a FATAL, a
# [FAIL] line or a WARNING in any of the three boots is a STOP with a finding (a FATAL cores-stall on a legal program also returns Q3,
# R-Q3-RETURN; FATAL cores-class and the refused start are instrument stops); a capture that fails the grammar checker, lacks a window's
# status line or one of its [CK] lines, is not a K image of the title its place names, or ends before its stop time (t = 205, t = 180) is
# DAMAGED - it is repeated, at most once and only by Francesco's call, never repaired, and its windows are not read (a capture that ends
# early because the board hung is a stop with a finding, which only his statement can tell from an early stop: the verdict says so).
# Francesco's cut-tail reading ("R0542 riga tagliata: a.") applies as in sitting (b): the capture's last line, if unterminated, is set aside.
# Recorded, not judged (printed): per class and window the median, p95 and worst interval T; T_S against R0537's S = 125,938 (a finding
# beyond 7,934); T_P' = T_P x 125,938 / T_S; T_P - T_S; core 0's l1d (event 6) per line; the lag; the waits' ticks; core 1's busy cycles
# and six events per replay (probe ok and snap ok); ee per window (a finding if > 0 in S); the probe (void: a finding); torn and span
# snapshots (findings); the pooled p95 of each Capricorn One boot's [CH] line as the bin [lo, lo + 1,024) holding rank ceil(0.95 n) -
# above (lo > 96,450), indeterminate at bin resolution (lo <= 96,450 < hi) or below (hi <= 96,450), the first two findings; the worst
# replay since boot against Delta / 100 = 54,000 ticks (above it a defect: Delta is raised to at least 100 x the worst, ADR-0080 D10.3 -
# not a stop); the State of the Art boot's windows with the same readings; the prediction written beforehand.
# Verdict: `SITTING (c): PASS | MILESTONE RETURNS TO FRANCESCO | DAMAGED | STOP`, exit 0, 1, 3, 5 (STOP outranks the return, which outranks
# DAMAGED: every stop is printed).
from fractions import Fraction
T_BAR = 96450
MIN_N = 80
XTOL = Fraction(1, 1000)
R0537_S, S_TOL = 125938, 7934
DELTA, WORST_TOP = 5400000, 54000
WINDOWS = (185, 190, 195, 200)
EXIT_C = {"PASS": 0, "MILESTONE RETURNS TO FRANCESCO": 1, "DAMAGED": 3, "STOP": 5}
CK_C = re.compile(r"^\[CK\] ([0-9]+) (P|S) n=([0-9]+) lines=([0-9]+) cyc=([0-9]+) ticks=([0-9]+) tmed=([0-9]+) tp95=([0-9]+) tmax=([0-9]+) "
                  r"ev=([0-9]+(?:/[0-9]+){5}) fq=([0-9]+)/([0-9]+) ww=([0-9]+)/([0-9]+) mw=([0-9]+)/([0-9]+) lag=([0-9]+)/([0-9]+) wk=([0-9]+) "
                  r"ee=([0-9]+) [0-9a-f]{16}$")
CK_1 = re.compile(r"^\[CK\] ([0-9]+) 1 rp=([0-9]+) bt=([0-9]+) bc=([0-9]+|-) ev=([0-9]+(?:/[0-9]+){5}|-/-/-/-/-/-) worst=([0-9]+)/([0-9]+) "
                  r"k1=(ok|void|pending) pm=0x([0-9A-F]{8}) snap=(ok|torn|span) [0-9a-f]{16}$")
CH_L = re.compile(r"^\[CH\] 200 P n=([0-9]+) bins=([0-9]+)((?: [0-9]+:[0-9]+)*) [0-9a-f]{16}$")
AW = re.compile(r" aw: fields=(\d+) fill_min=(?:\d+|none) rs_step=(?:\d+\.\.\d+|none) lead_min_us=(?:-?\d+|none) late=(\d+)")
THR = re.compile(r" throttled=(0x[0-9A-Fa-f]+)")
STT = re.compile(r"^\[R0449 KS\] t=([0-9]+)s ")
TITLES = (("Capricorn One", 205), ("Capricorn One", 205), ("State of the Art", 180))


def checked(l):
    return "%016x" % fnv(l[:l.rfind(" ")].encode()) == l[l.rfind(" ") + 1:]


def read_k(cap):
    body, tail, pnotes = split_tail3(cap)
    b = {"cap": cap, "tail": tail, "pico": pnotes, "name": "?", "cfg": "", "fatal": [], "warn": [], "st": {}, "ck": {}, "ch": None, "bad": [], "last_t": None}
    for l in body.split("\n"):
        m = BANNER.match(l)
        if m and b["name"] == "?":
            b["name"], b["cfg"] = m.group(1), m.group(2)
        if l.startswith("FATAL") or " FATAL" in l or "[FAIL]" in l:
            b["fatal"].append(l)
        if "WARNING" in l:
            b["warn"].append(l)
        m = STT.match(l)
        if m:
            tt = int(m.group(1))
            b["st"].setdefault(tt, l)
            b["last_t"] = tt if b["last_t"] is None else max(b["last_t"], tt)
        if l.startswith("[CK] ") or l.startswith("[CH] "):
            if not checked(l):
                b["bad"].append(l[:60]); continue
            m1, mc, mh = CK_1.match(l), CK_C.match(l), CH_L.match(l)
            if mc:
                b["ck"].setdefault((int(mc.group(1)), mc.group(2)), mc)
            elif m1:
                b["ck"].setdefault((int(m1.group(1)), "1"), m1)
            elif mh and b["ch"] is None:
                b["ch"] = mh
    r = subprocess.run(["bash", GRAMMAR, cap], capture_output=True, text=True)
    b["grammar"] = r.returncode == 0
    b["grammar_why"] = next((l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l), "")
    return b


def window(b, tt):
    """the window labelled tt of boot b: None if a line of it is missing, else its readings and its validity"""
    st, P, S, one = b["st"].get(tt), b["ck"].get((tt, "P")), b["ck"].get((tt, "S")), b["ck"].get((tt, "1"))
    if st is None or P is None or S is None or one is None:
        return None
    g = lambda m, i: int(m.group(i))
    w = {"t": tt, "P": P, "S": S, "1": one}
    aw, thr = AW.search(st), THR.search(st)
    w["fields"], w["late"] = (int(aw.group(1)), int(aw.group(2))) if aw else (None, None)
    w["thr"] = thr.group(1) if thr else None
    w["nP"], w["nS"] = g(P, 3), g(S, 3)
    cP, lP, kP, cS, lS, kS = g(P, 5), g(P, 4), g(P, 6), g(S, 5), g(S, 4), g(S, 6)
    w["TP"] = Fraction(cP, lP) if lP else None
    w["TS"] = Fraction(cS, lS) if lS else None
    w["x"] = abs(Fraction(cP * kS, kP * cS) - 1) if (kP and cS and kS and cP) else None
    why = []
    if w["late"] is None or w["late"] != w["fields"]:
        why.append("late %s != fields %s" % (w["late"], w["fields"]))
    if w["thr"] != "0x00000000":
        why.append("throttled=%s" % w["thr"])
    if w["nP"] < MIN_N or w["nS"] < MIN_N:
        why.append("counted intervals P %d, S %d (at least %d each)" % (w["nP"], w["nS"], MIN_N))
    if w["x"] is None or w["x"] > XTOL:
        why.append("cross-check |rho_P/rho_S - 1| = %s (at most 1e-3)" % ("undefined" if w["x"] is None else "%.6f" % float(w["x"])))
    if w["TP"] is None:
        why.append("no P lines")
    w["why"] = why
    w["valid"] = not why
    w["above"] = w["TP"] is not None and w["TP"] > T_BAR
    return w


def pooled_p95(ch, mean, out):
    n = int(ch.group(1))
    pairs = [tuple(int(x) for x in p.split(":")) for p in ch.group(3).split()]
    if n == 0 or not pairs:
        out("    pooled p95 ([CH] 200 P): n = 0, none"); return None
    r = (95 * n + 99) // 100
    cum = 0
    for lo, c in pairs:
        cum += c
        if cum >= r:
            break
    hi = lo + 1024
    below = sum(c for e, c in pairs if e + 1024 <= lo)
    above = sum(c for e, c in pairs if e >= hi)
    meanb = "with the mean below" if mean is not None and mean <= T_BAR else "with the mean ABOVE (the windows judge it)"
    if lo > T_BAR:
        o = "above"; out("    pooled p95 ([CH] 200 P, n=%d, rank %d): the bin [%d, %d) - ABOVE 96,450 %s: a finding (not a stop)" % (n, r, lo, hi, meanb))
    elif lo <= T_BAR < hi:
        o = "indeterminate"; out("    pooled p95 ([CH] 200 P, n=%d, rank %d): the bin [%d, %d) holds 96,450 - INDETERMINATE AT BIN RESOLUTION %s: a finding (not a stop); "
                                  "%d interval(s) in lower bins, %d in this bin, %d in higher bins" % (n, r, lo, hi, meanb, below, cum - sum(c for e, c in pairs if e < lo), above))
    else:
        o = "below"; out("    pooled p95 ([CH] 200 P, n=%d, rank %d): the bin [%d, %d) - below 96,450, no finding" % (n, r, lo, hi))
    return o


def per_class(w, cls, out):
    m = w[cls]
    g = lambda i: int(m.group(i))
    lines = g(4)
    ev = [int(x) for x in m.group(10).split("/")]
    out("    %s: n=%d T=%s tmed=%d tp95=%d tmax=%d l1d/line=%s lag=%d/%d fq=%d/%d ww=%d/%d mw=%d/%d (count/ticks) wk=%d ee=%d" % (
        cls, g(3), ("%.1f" % float(Fraction(g(5), lines))) if lines else "-", g(7), g(8), g(9), ("%.4f" % (ev[5] / lines)) if lines else "-",
        g(17), g(18), g(11), g(12), g(13), g(14), g(15), g(16), g(19), g(20)))
    if cls == "S" and g(20) > 0:
        out("    finding (recorded, not judged): ee = %d > 0 in an S window - core 1 ran the C function with nothing to replay (the b.ne signature)" % g(20))


def core1(w, out):
    m = w["1"]
    rp, k1, snap = int(m.group(2)), m.group(8), m.group(10)
    s = "    core 1: rp=%d bt=%s k1=%s pm=0x%s snap=%s worst=%s/%s ticks" % (rp, m.group(3), k1, m.group(9), snap, m.group(6), m.group(7))
    if snap == "ok" and k1 == "ok" and rp:
        ev = [int(x) for x in m.group(5).split("/")]
        s += "; per replay: %.0f busy cycles, %.1f ticks, events %s" % (int(m.group(4)) / rp, int(m.group(3)) / rp, "/".join("%.1f" % (e / rp) for e in ev))
    out(s)
    if k1 == "void":
        out("    finding (recorded, not judged): core 1's probe is void - its PMU readings are void (ADR-0081 D5.5; R-PMU-CORE1); not a window's validity")
    if snap in ("torn", "span"):
        out("    finding (recorded, not judged): snap=%s - core 1's per-window figures are void here (ADR-0081 D9.2)" % snap)


def verdict_c(caps, out=print):
    boots = [read_k(c) for c in caps]
    stops, returns, damaged = [], [], []
    for i, (b, (title, stop_t)) in enumerate(zip(boots, TITLES), 1):
        tag = "boot %d (%s, %s)" % (i, title, b["name"])
        why_d = []
        for x in b["pico"]:
            out("%s: %s" % (tag, x))
        t = b["cfg"].split()
        if "smp-cores=on" not in t or "cores-k=on" not in t:
            why_d.append("not a K image (the banner lacks smp-cores=on or cores-k=on)")
        if ("disk=" + title) not in b["cfg"]:
            why_d.append("the banner's diskette is not %s" % title)
        if b["fatal"] or b["warn"]:
            l = (b["fatal"] or b["warn"])[0]
            kind = ("a FATAL cores-stall: a stop, and Q3 returns to Francesco (R-Q3-RETURN, if the program is legal)" if l.startswith("FATAL cores-stall")
                    else "an instrument stop (not R-Q3-RETURN)" if (l.startswith("FATAL cores-class") or "[R0542 KS] [FAIL]" in l)
                    else "a stop with a finding")
            stops.append(i)
            out("%s: STOP - %s: %s" % (tag, kind, l[:140]))
            continue
        if not b["grammar"]:
            why_d.append("the grammar checker fails it: %s" % b["grammar_why"][:110])
        if b["last_t"] is None or b["last_t"] < stop_t:
            why_d.append("it ends at t=%s, before its stop time t=%d (if the board hung, that is a stop with a finding - Francesco's statement tells)" % (b["last_t"], stop_t))
        if b["bad"]:
            why_d.append("%d [CK]/[CH] line(s) fail their check: %s" % (len(b["bad"]), b["bad"][0]))
        ws = []
        if i <= 2:
            for tt in WINDOWS:
                w = window(b, tt)
                if w is None:
                    why_d.append("the window t=%d lacks its status line or one of its [CK] lines (a lost line)" % tt)
                ws.append(w)
        if why_d:
            damaged.append(i)
            out("%s: DAMAGED - %s; its windows are not read" % (tag, "; ".join(why_d)))
            continue
        out("%s: intact; last status t=%d%s" % (tag, b["last_t"], "; runs past t=205 (R-UART-RX-DAMAGE: no stop time above 205 s)" if b["last_t"] > 205 else ""))
        if b["tail"]:
            out("  cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(b["tail"].encode("utf-8", errors="replace")),
                "".join(c if c.isprintable() else "?" for c in b["tail"][:40])))
        sel = ws if i <= 2 else [w for w in (window(b, tt) for tt in sorted(b["st"])) if w is not None]
        for w in sel:
            TP, TS = w["TP"], w["TS"]
            judged = i <= 2
            out("  window t=%d%s: %s; T_P = %s%s; n P %d S %d; late %s fields %s; throttled %s; cross-check %s" % (
                w["t"], "" if judged else " (recorded, not judged)", ("VALID" if w["valid"] else "INVALID: " + "; ".join(w["why"])) if judged else ("valid" if w["valid"] else "would be invalid: " + "; ".join(w["why"])),
                "%.2f" % float(TP) if TP is not None else "-", (" ABOVE 96,450" if w["above"] else " <= 96,450") if (judged and TP is not None) else "",
                w["nP"], w["nS"], w["late"], w["fields"], w["thr"], "%.6f" % float(w["x"]) if w["x"] is not None else "undefined"))
            if TS is not None and TP is not None:
                out("    T_S = %.1f (R0537's S 125,938: %+.1f%s); T_P' = %.1f; T_P - T_S = %.1f" % (float(TS), float(TS) - R0537_S,
                    ", a finding: beyond 7,934" if abs(TS - R0537_S) > S_TOL else "", float(TP * R0537_S / TS), float(TP - TS)))
            per_class(w, "P", out)
            per_class(w, "S", out)
            core1(w, out)
            if judged and not w["valid"]:
                returns.append("boot %d t=%d invalid" % (i, w["t"]))
            elif judged and w["above"]:
                returns.append("boot %d t=%d above" % (i, w["t"]))
        good1 = [m for m in (b["ck"].get((tt, "1")) for tt in sorted(b["st"])) if m is not None and m.group(10) != "torn"]
        if good1:
            worst = int(good1[-1].group(7))
            out("  worst replay since boot: %d ticks = %.3f ms (Delta / 100 = 54,000 ticks = 1 ms; margin Delta / worst = %s)%s" % (
                worst, worst / 54000.0, ("%.1f" % (DELTA / worst)) if worst else "-",
                ("; ABOVE 1 ms - A DEFECT: Delta is raised to at least 100 x the worst = %d ticks (ADR-0080 D10.3, R-K-WORST-REPLAY; recorded in the "
                 "Release Document and annotated in ADR-0080; not a stop, no re-sitting)" % (100 * worst)) if worst > WORST_TOP else ""))
        if i <= 2:
            if b["ch"] is not None:
                sc = sum(int(w["P"].group(5)) for w in ws); sl = sum(int(w["P"].group(4)) for w in ws)
                pooled_p95(b["ch"], Fraction(sc, sl) if sl else None, out)
            else:
                out("    no [CH] line: no pooled p95 for this boot")
    out("recorded, not judged: the prediction written beforehand - T_P 76-81 k plus 1-3 k; above about 90 k is the first sign of a cost the model did not hold")
    out("reminder: the firmware (start4.elf of 2026-06-18, no armstub*.bin) is Francesco's statement in the run sheet's form; this script does not check it")
    if stops:
        v = "STOP"
    elif returns:
        v = "MILESTONE RETURNS TO FRANCESCO"
    elif damaged:
        v = "DAMAGED"
    else:
        v = "PASS"
    if returns:
        out("the windows that return the milestone: %s" % ", ".join(returns))
    out("SITTING (c): %s" % v)
    return v


# ------------------------------------------------------------------ the self-test
def fnv(b):
    h = 0xcbf29ce484222325
    for x in b:
        h ^= x
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


PCH = "\n".join(PC_HDR[:2] + ["port is        : /dev/ttyUSB0"] + PC_HDR[3:]) + "\n"
PCT = "\nTerminating...\nSkipping tty reset...\nThanks for using picocom\n"   # picocom's closing block, with the newline it prints before it


def pico_wrap(L, tail, pico):
    """the capture's text as picocom would write it: pico = None (cat | tee), 'wrap' (its header and closing block), 'inex_t' (a closing line that is not
    exactly its), 'inex_h' (a header line that is not exactly its), 'mid' (its text in the middle of the board's lines, nothing at the ends)"""
    if pico == "mid":
        L = L[:2] + (PCH + PCT.lstrip("\n")).rstrip("\n").split("\n") + L[2:]
    text = "\n".join(L) + "\n" + tail
    if pico == "wrap":
        return PCH + text + PCT
    if pico == "inex_t":
        return PCH + text + PCT.replace("picocom\n", "picocom2\n")
    if pico == "inex_t2":
        return PCH + text + PCT.replace("Skipping tty reset...\n", "Skipping tty reset..!\n")
    if pico == "inex_h":
        return PCH.replace("115200", "9600") + text + PCT
    return text


def pico_notes(pico):
    """the lines board_compare.sh prints for that capture"""
    return {"wrap": ["picocom header removed (not board output): 26 lines", "picocom trailer removed (not board output): 3 lines"],
            "inex_t": ["picocom header removed (not board output): 26 lines"],
            "inex_t2": ["picocom header removed (not board output): 26 lines"],
            "inex_h": ["picocom trailer removed (not board output): 3 lines"]}.get(pico, [])


def synth(d, name, role, fqw=40, wws=19, ww=20, bhmut=False, fatal=False, n=3099, bfline=True, exitc=0, roleflip=False, tail="", bhmut_k=3,
          midcut=False, note=True, t60_wws=None, pico=None, nbh=7, pnote=True, depth=True):
    cfg = " smp-cores=on%s board-hash=on id=x" % ((" cores-fw=on" + (" cores-depth=32" if depth else "")) if (role == "W") != roleflip else "")
    kind = "w" if (role == "W") != roleflip else "h"
    L = ["=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on%s] ===" % (name, cfg.replace(" board-hash=on id=x", " disk=x.adf board-hash=on id=x")),
         "[BOOT] 4 MMU", "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=1/2/3", "[BOOT] 5 C"]
    for k in range(nbh):
        t = "[BF] %d %016x %d" % (k, 0x1000 + k, 312)
        L.append(t + " %016x" % fnv(t.encode()))
        L.append("[BH] %d %d 0 312 0 cbf29ce484222325 0 0 %016x %016x" % (k, k, (0xabc0 + k + (1 if bhmut and k == bhmut_k else 0)), 0x77 + k))
        if k in (2, 5):
            q = (k // 3) + 1
            L.append("[R0449 KS] t=%ds frame=%d pc=$00FC0000 smp=3/3 wk=1/2/3 fifo_empty_drains=0 cores: kind=%s fqw=%d ww=%d wws=%d mw=1 fqt=1 wwt=1 mwt=1 pend=0 stkhw=272"
                     % (5 * q, 50 * q, kind, fqw * q // 2, ww * q // 2, wws * q // 2))
    if t60_wws is not None:   # part B: the t=60 status line, ks_on_status's D8 block, then its cores: block alone (the grammar's rule 1b)
        L.append("[R0449 KS] t=60s frame=3000 pc=$00FC0000 smp=3/3 wk=1/2/3 fifo_empty_drains=0")
        L += ["[R0454 KS] D8 [prime, run end]: path=dma", "        final_fill=2224", "[R0454 KS] audio delivery: DMA"]
        L.append(" cores: kind=%s fqw=%d ww=%d wws=%d mw=1 fqt=1 wwt=1 mwt=1 pend=0 stkhw=272" % (kind, fqw, ww, max(wws, t60_wws)))
    if fatal:
        L.append("FATAL cores-stall wait=wrap awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5400001 site=step")
    if midcut:
        i = next(j for j, l in enumerate(L) if l.startswith("[BF] 2 "))
        L[i] = L[i][:14]
    cap = os.path.join(d, name + ".log")
    open(cap, "w").write(pico_wrap(L, tail, pico))
    c = ["note: synthetic"]
    if pnote:
        c += pico_notes(pico)
    if tail and not tail.endswith("\n") and note:
        c.append("cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(tail), tail[:40]))
    if bfline:
        c.append("BF: %d lines equal, 1 not compared" % n)
    c += ["PASS over %d fields (script 0 events, host %d fields)" % (n, n + 2)] if exitc != 3 else ["DAMAGED at [BF] 17: its check x - [BF] 0..16 valid", "PASS over %d fields" % n]
    c.append("EXIT %d" % exitc)
    cmp_ = os.path.join(d, name + ".cmp")
    open(cmp_, "w").write("\n".join(c) + "\n")
    return cap, cmp_


def selftest():
    d = tempfile.mkdtemp(prefix="r0542_rule_b.")
    bad = 0
    try:
        def build(kw):
            sets = []
            for i, role in enumerate(("H", "H", "W", "W"), 1):
                a = dict(kw.get(i, {}))
                sets.append(synth(d, "boot%d" % i, role, **a))
            return [s[0] for s in sets], [s[1] for s in sets]
        H0 = {"fqw": 0, "wws": 5, "ww": 20}   # an H boot: no full-queue wait
        base = {1: H0, 2: H0}
        cases = [
            ("the identity: an all-pass set", base, {"a": "PASS", "b": "PASS", "c": "PASS"}),
            ("a [BH] digit changed in boot 2", {**base, 2: dict(H0, bhmut=True)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("fqw = 0 in a W boot", {**base, 3: {"fqw": 0}}, {"a": "INVALID", "b": "PASS", "c": "INVALID"}),
            ("wws = 0 with ww > 0 and fqw > 0 in a W boot", {**base, 4: {"wws": 0}}, {"a": "PASS", "b": "PASS", "c": "INVALID"}),
            ("fqw = 0 with wws > 0 in a W boot", {**base, 3: {"fqw": 0, "wws": 7}}, {"a": "INVALID", "b": "PASS", "c": "INVALID"}),
            ("fqw = 0 and wws = 0 in a W boot (a pair that never waited)", {**base, 4: {"fqw": 0, "wws": 0}}, {"a": "INVALID", "b": "INVALID", "c": "INVALID"}),
            ("a FATAL line in a boot", {**base, 2: dict(H0, fatal=True)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("n = 2,999", {**base, 1: dict(H0, n=2999)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("a missing BF: line", {**base, 3: {"bfline": False}}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("the roles swapped (boot 1 is a W image)", {**base, 1: dict(H0, roleflip=True)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            # R0542 A1 (ADR-0081 Amendment A1 D21.2): the retired W image (no cores-depth=32) is refused on a W boot
            ("A1: an old W image as boot 3 (its banner lacks cores-depth=32)", {**base, 3: {"depth": False}}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}, [["an old W image"], []]),
            ("A1: both W boots old W images, the counters otherwise valid", {**base, 3: {"depth": False}, 4: {"depth": False}}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}, [["an old W image"], []]),
            ("part B: the t=60 status line's cores: block alone after the D8 block is the last one read (wws 0 before it, 5 in it)", {**base, 3: {"wws": 0, "t60_wws": 5}, 4: {"wws": 0, "t60_wws": 5}}, {"a": "PASS", "b": "PASS", "c": "PASS"}),
            ("part B: the same with wws still 0 in the t=60 block", {**base, 3: {"wws": 0, "t60_wws": 0}}, {"a": "PASS", "b": "PASS", "c": "INVALID"}),
            ("a damaged comparison (board_compare.sh DAMAGED, exit 3)", {**base, 2: dict(H0, exitc=3)}, {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}),
            # Francesco's ruling 2026-10-12 ("R0542 riga tagliata: a."): the unterminated last line is the cut of the power-off
            ("RULING: an unterminated cut [BF] tail after 3,099 good fields (boot 1)", {**base, 1: dict(H0, tail="[BF] 7 00ab")}, {"a": "PASS", "b": "PASS", "c": "PASS"}),
            ("RULING: an unterminated cut [BH] tail that would differ (boot 2)", {**base, 2: dict(H0, tail="[BH] 7 7 0 31")}, {"a": "PASS", "b": "PASS", "c": "PASS"}),
            ("RULING: the same [BF] tail WITH its newline (a complete damaged line; board_compare.sh DAMAGED)", {**base, 1: dict(H0, tail="[BF] 7 00ab\n", exitc=3)}, {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}),
            ("RULING: a cut line in the middle (terminated; board_compare.sh DAMAGED)", {**base, 2: dict(H0, midcut=True, exitc=3)}, {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}),
            ("RULING: a cut line in the middle and an unterminated tail", {**base, 2: dict(H0, midcut=True, tail="[BF] 7 00ab", exitc=3)}, {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}),
            ("RULING: a cut tail after fewer than 3,000 good fields (n = 2,500)", {**base, 1: dict(H0, tail="[BF] 7 00ab", n=2500)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("RULING: a cut tail and board_compare.sh's output without the note", {**base, 2: dict(H0, tail="[BF] 7 00ab", note=False)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("RULING: a terminated last [BH] line that differs in boot 2 (only an unterminated line is set aside)", {**base, 2: dict(H0, bhmut=True, bhmut_k=6)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("RULING: a differing [BH] line before an unterminated tail (only the final line is set aside)", {**base, 2: dict(H0, bhmut=True, bhmut_k=6, tail="[BH] 7 7 0 31")}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            # Francesco's decision D1 (2026-10-12, "R0542 seduta b: D1 a"): picocom's own header and closing block are not board output
            ("D1: all four captures picocom-wrapped, boots 1-2 with a cut tail", {1: dict(H0, pico="wrap", tail="[BF] 7 00ab"), 2: dict(H0, pico="wrap", tail="[BH] 7 7 0 31"), 3: {"pico": "wrap"}, 4: {"pico": "wrap"}},
             {"a": "PASS", "b": "PASS", "c": "PASS"}, [["picocom header removed (not board output)", "picocom trailer removed (not board output)", "cut tail (power-off)"], []]),
            ("D1: a picocom-wrapped capture whose last board line is terminated (no cut tail)", {**base, 2: dict(H0, pico="wrap")},
             {"a": "PASS", "b": "PASS", "c": "PASS"}, [["picocom header removed (not board output)", "picocom trailer removed (not board output)"], ["cut tail"]]),
            ("D1: a board-made line after the cut, picocom-wrapped (not picocom's text: stays damaged)", {**base, 1: dict(H0, pico="wrap", tail="[BF] 7 00ab\nFOO\n", exitc=3)},
             {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}, [["picocom trailer removed (not board output)"], ["cut tail"]]),
            ("D1: a closing line that is not exactly picocom's is not removed (stays damaged)", {**base, 1: dict(H0, pico="inex_t", tail="[BF] 7 00ab", exitc=3)},
             {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}, [["picocom header removed (not board output)"], ["picocom trailer removed", "cut tail"]]),
            ("D1: a closing block whose middle line is not exactly picocom's is not removed (stays damaged)", {**base, 1: dict(H0, pico="inex_t2", tail="[BF] 7 00ab", exitc=3)},
             {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}, [["picocom header removed (not board output)"], ["picocom trailer removed", "cut tail"]]),
            ("D1: a header line that is not exactly picocom's is not removed", {**base, 1: dict(H0, pico="inex_h", tail="[BF] 7 00ab")},
             {"a": "PASS", "b": "PASS", "c": "PASS"}, [["picocom trailer removed (not board output)"], ["picocom header removed"]]),
            ("D1: picocom's text in the middle is board text (not removed)", {**base, 2: dict(H0, pico="mid")},
             {"a": "PASS", "b": "PASS", "c": "PASS"}, [[], ["picocom header removed", "picocom trailer removed"]]),
            ("D1: a comparison output that does not say it removed picocom's text", {**base, 1: dict(H0, pico="wrap", pnote=False)},
             {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
            ("D2: a W boot damaged after its valid prefix (its [BH] line 3,100) is damage, never a stream difference",
             {1: dict(H0, nbh=3101), 2: dict(H0, nbh=3101), 3: dict(nbh=3101, bhmut=True, bhmut_k=3100, exitc=3), 4: dict(nbh=3101)}, {"a": "DAMAGED", "b": "DAMAGED", "c": "DAMAGED"}),
            ("D2: the same difference inside a W boot's valid prefix (its [BH] line 3,000) is a FAIL",
             {1: dict(H0, nbh=3101), 2: dict(H0, nbh=3101), 3: dict(nbh=3101, bhmut=True, bhmut_k=3000), 4: dict(nbh=3101)}, {"a": "FAIL", "b": "FAIL", "c": "FAIL"}),
        ]
        for case in cases:
            name, spec, want = case[:3]
            must, mustnot = (case[3] + [[], []])[:2] if len(case) > 3 else ([], [])
            caps, cmps = build(spec)
            got = {m: verdict_b(caps, cmps, out=lambda s: None, mode=m) for m in ("a", "b", "c")}
            ok = got == want
            first = []
            verdict_b(caps, cmps, out=first.append, mode="c")
            ftext = "\n".join(first)
            r2 = subprocess.run(["bash", SECOND] + caps + cmps, capture_output=True, text=True)
            v2 = next((l.split(": ", 1)[1] for l in r2.stdout.splitlines() if l.startswith("SITTING (b): ")), "?")
            ok2 = v2 == want["c"] and r2.returncode == EXIT[want["c"]]
            for s in must:   # D1's cases: what the readers must say (the second reader too, but for the cut-tail line it does not print)
                ok = ok and s in ftext
                ok2 = ok2 and (s in r2.stdout or not s.startswith("picocom"))
            for s in mustnot:
                ok = ok and s not in ftext
                ok2 = ok2 and s not in r2.stdout
            print("  [%s] selftest: %s -> (a) %s, (b) %s, (c) %s [the verdict reads (c)]; the second reader %s (exit %d)%s" % (
                "PASS" if ok and ok2 else "FAIL", name, got["a"], got["b"], got["c"], v2, r2.returncode,
                "" if ok else " - want %s" % want))
            bad += 0 if ok and ok2 else 1
    finally:
        subprocess.run(["rm", "-rf", d])
    print("selftest: %s" % ("every case as declared, the second reader agreeing" if not bad else "%d case(s) not as declared" % bad))
    return bad


# ------------------------------------------------------------------ the self-test of sitting (c)
def synth_k(d, name, title="Capricorn One", stop=205, start=150, over=None, ch=None, tail="", fatal=None, banner_k=True, damage_t=None, worst=2087,
            snap=None, k1="ok", damage_ch=False, end_at_status=False, pico=None):
    """a synthetic K capture that passes the grammar checker: status lines t = start..stop, each with its three [CK] lines; over[t] overrides a
    window: {'late': , 'thr': , 'nP': , 'TP': , 'xP': (ticks factor of P), 'eeS': }; ch: [(lo, count), ...] for the [CH] line"""
    over = over or {}
    disk = {"Capricorn One": "Capricorn One (Cydonia).adf", "State of the Art": "State of the Art (Spaceballs).adf"}[title]
    L = ["=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on%s disk=%s] ===" % (name, " cores-k=on" if banner_k else "", disk),
         "[BOOT] 4 MMU and caches ENABLED", "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=1/2/3", "[BOOT] 5 C environment live"]
    def chk(x):
        return x + " %016x" % fnv(x.encode())
    for tt in range(start, stop + 1, 5):
        o = over.get(tt, {})
        fields = 250
        late = o.get("late", fields)
        L.append("[R0449 KS] t=%ds frame=%d pc=$00FC0000 ratio=80 max_step_cck=1 smp=3/3 wk=1/2/3 fifo_empty_drains=0 max_drain_gap_us=1 vs: off "
                 "aw: fields=%d fill_min=1 rs_step=1..2 lead_min_us=1 late=%d kbd_present=false throttled=%s temp_mC=50000 cores: kind=k fqw=0 ww=%d wws=%d "
                 "mw=1 fqt=0 wwt=1 mwt=1 pend=0 stkhw=352" % (tt, tt * 50, fields, late, o.get("thr", "0x00000000"), tt * 10, tt * 9))
        if end_at_status and tt == stop:                        # the power-off right after the stop time's status line
            break
        for cls in ("P", "S"):
            n = o.get("nP", 109) if cls == "P" else o.get("nS", 109)
            lines = n * 312
            T = Fraction(o.get("TP", 80000)) if cls == "P" else Fraction(o.get("TS", 125000))
            cyc = int(T * lines)
            ticks = cyc * 100 // 2791
            if cls == "P" and "xP" in o:
                ticks = int(ticks * o["xP"])
            L.append(chk("[CK] %d %s n=%d lines=%d cyc=%d ticks=%d tmed=79872 tp95=80896 tmax=84000 ev=1000/2/3000/4/5000/%d fq=0/0 ww=%d/9 mw=1/2 lag=40/3 wk=%d ee=%d"
                         % (tt, cls, n, lines, cyc, ticks, lines // 3, n, n if cls == "P" else 0, o.get("eeS", 0) if cls == "S" else 0)))
        s_idx = len(L) - 1
        sn = (snap or {}).get(tt, "ok")
        if sn == "torn":
            L.append(chk("[CK] %d 1 rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0 k1=%s pm=0x7FFF0F3F snap=torn" % (tt, k1)))
        else:
            bc, ev = ("170000000", "1/2/3/4/5/6") if k1 == "ok" else ("-", "-/-/-/-/-/-")
            L.append(chk("[CK] %d 1 rp=3500 bt=5000000 bc=%s ev=%s worst=2100/%d k1=%s pm=0x7FFF0F3F snap=%s" % (tt, bc, ev, worst, k1, sn)))
        if tt == 200 and ch is not False:
            pairs = ch or [(78848, 100), (79872, 300), (80896, 36)]
            L.append(chk("[CH] 200 P n=%d bins=%d%s" % (sum(c for _, c in pairs), len(pairs), "".join(" %d:%d" % pc for pc in pairs))))
        if damage_t == tt:                                       # a changed digit under the S line's check
            L[s_idx] = L[s_idx][:-1] + ("0" if not L[s_idx].endswith("0") else "1")
        if damage_ch and tt == 200:                              # a changed digit under the [CH] line's check
            L[-1] = L[-1][:-1] + ("0" if not L[-1].endswith("0") else "1")
        if fatal is not None and tt == fatal:
            L.append("FATAL cores-stall wait=drain-switch awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5400001 site=switch")
            break
    cap = os.path.join(d, name + ".log")
    open(cap, "w").write(pico_wrap(L, tail, pico))
    return cap


def selftest_c():
    d = tempfile.mkdtemp(prefix="r0542_rule_c.")
    bad = 0
    try:
        S2 = os.path.join(HERE, "cores_sitting_rule_c2.sh")
        cases = [   # (name, (boot1 kw, boot2 kw, boot3 kw), want, a string that must be printed or None)
            ("the identity: an all-pass set", ({}, {}, {}), "PASS", None),
            ("a window with late < fields (boot 1, t=190)", ({"over": {190: {"late": 249}}}, {}, {}), "MILESTONE RETURNS TO FRANCESCO", "late 249 != fields 250"),
            ("throttled non-zero on a window's status line (boot 2, t=200)", ({}, {"over": {200: {"thr": "0x00050005"}}}, {}), "MILESTONE RETURNS TO FRANCESCO", "throttled=0x00050005"),
            ("n_P = 79 (boot 1, t=185)", ({"over": {185: {"nP": 79}}}, {}, {}), "MILESTONE RETURNS TO FRANCESCO", "counted intervals P 79"),
            ("n_P = 80 (boot 1, t=185): valid", ({"over": {185: {"nP": 80}}}, {}, {}), "PASS", None),
            ("rho_P 0.2 % off (boot 2, t=195)", ({}, {"over": {195: {"xP": Fraction(1002, 1000)}}}, {}), "MILESTONE RETURNS TO FRANCESCO", "cross-check"),
            ("T_P = 96,451 (boot 1, t=200)", ({"over": {200: {"TP": 96451}}}, {}, {}), "MILESTONE RETURNS TO FRANCESCO", "ABOVE 96,450"),
            ("T_P = 96,450 (boot 2, t=185): passes", ({}, {"over": {185: {"TP": 96450}}}, {}), "PASS", None),
            ("T_P = 96,450 + 1/312 (boot 2, t=185: one cycle more over the window's lines)", ({}, {"over": {185: {"TP": Fraction(96450 * 312 * 109 + 1, 312 * 109)}}}, {}),
             "MILESTONE RETURNS TO FRANCESCO", "ABOVE 96,450"),
            ("a damaged [CK] check (boot 1, t=190)", ({"damage_t": 190}, {}, {}), "DAMAGED", "fail"),
            ("a FATAL cores-stall (boot 2)", ({}, {"fatal": 170}, {}), "STOP", "R-Q3-RETURN"),
            ("a FATAL in the State of the Art boot", ({}, {}, {"title": "State of the Art", "stop": 180, "fatal": 160}), "STOP", "R-Q3-RETURN"),
            ("a missing window (boot 1 ends at t=195: before its stop time)", ({"stop": 195}, {}, {}), "DAMAGED", "before its stop time"),
            ("a missing window (boot 2 starts after t=185)", ({}, {"start": 190}, {}), "DAMAGED", "the window t=185 lacks"),
            ("a damaged [CH] check (boot 1)", ({"damage_ch": True}, {}, {}), "DAMAGED", "fail their check"),
            ("a pooled p95 above 96,450 with the mean below (boot 1)", ({"ch": [(78848, 100), (97280, 336)]}, {}, {}), "PASS", "ABOVE 96,450 with the mean below"),
            ("a pooled p95 in [96,256, 97,280) (boot 2): indeterminate", ({}, {"ch": [(78848, 10), (96256, 426)]}, {}), "PASS", "INDETERMINATE AT BIN RESOLUTION"),
            ("a pooled p95 in [95,232, 96,256) (boot 1): below", ({"ch": [(78848, 10), (95232, 426)]}, {}, {}), "PASS", "the bin [95232, 96256) - below 96,450, no finding"),
            ("a snap=span window (boot 1, t=190)", ({"snap": {185: "torn", 190: "span"}}, {}, {}), "PASS", "snap=span"),
            ("a void core-1 probe (boot 2)", ({}, {"k1": "void"}, {}), "PASS", "probe is void"),
            ("ee > 0 in an S window (boot 1, t=195)", ({"over": {195: {"eeS": 3}}}, {}, {}), "PASS", "ee = 3 > 0 in an S window"),
            ("a worst replay of 54,001 ticks (boot 2): a defect, a Delta revision, not a stop", ({}, {"worst": 54001}, {}), "PASS", "A DEFECT: Delta is raised"),
            ("a worst replay of 54,000 ticks (boot 2): not above, no defect", ({}, {"worst": 54000}, {}), "PASS", "margin Delta / worst = 100.0)"),
            ("T_S beyond 7,934 of R0537's S (recorded)", ({"over": {185: {"TS": 134000}}}, {}, {}), "PASS", "a finding: beyond 7,934"),
            ("the State of the Art boot ends at t=175 (before 180)", ({}, {}, {"title": "State of the Art", "stop": 175}), "DAMAGED", "before its stop time t=180"),
            ("a boot that is not a K image", ({"banner_k": False}, {}, {}), "DAMAGED", "not a K image"),
            ("the wrong diskette in boot 2 (State of the Art where Capricorn One is due)", ({}, {"title": "State of the Art"}, {}), "DAMAGED", "diskette is not Capricorn One"),
            ("RULING: an unterminated cut [CK] line at t=205 (boot 1)", ({"tail": "[CK] 210 P n=10"}, {}, {}), "PASS", "cut tail (power-off), not compared"),
            ("RULING: the t=205 status line, then an unterminated cut [CK] line (boot 2: only the final line is set aside)",
             ({}, {"end_at_status": True, "tail": "[CK] 205 P n=1"}, {}), "PASS", "cut tail (power-off), not compared"),
            ("RULING: a FATAL as the capture's last line, terminated (only an unterminated line is set aside)", ({}, {"fatal": 205}, {}), "STOP", "R-Q3-RETURN"),
            ("a window invalid in boot 1 and boot 2 damaged: the milestone returns", ({"over": {185: {"late": 1}}}, {"damage_t": 190}, {}), "MILESTONE RETURNS TO FRANCESCO", None),
        ]
        cases += [   # Francesco's decision D1 (2026-10-12): picocom's own header and closing block are not board output
            ("D1: picocom-wrapped, boot 1 with a cut tail", ({"pico": "wrap", "tail": "[CK] 210 P n=10"}, {}, {}), "PASS", "picocom header removed (not board output)", ["picocom trailer removed (not board output)", "cut tail (power-off)"], []),
            ("D1: picocom-wrapped, boot 2 ending in a cut status line", ({}, {"pico": "wrap", "tail": "[R0449 KS] t=210s frame=10500 pc=$00FC0000 smp=3/3 wk=1"}, {}), "PASS", "picocom header removed (not board output)", ["picocom trailer removed (not board output)", "cut tail (power-off), not compared"], []),
            ("D1: picocom-wrapped, boot 2 whose last board line is terminated", ({}, {"pico": "wrap"}, {}), "PASS", None, ["picocom header removed (not board output)", "picocom trailer removed (not board output)"], ["cut tail"]),
            ("D1: a board-made line after the cut, picocom-wrapped (stays damaged)", ({"pico": "wrap", "tail": "[CK] 210 P n=10\nFOO\n"}, {}, {}), "DAMAGED", "grammar checker fails", ["picocom trailer removed (not board output)"], ["cut tail"]),
            ("D1: a closing line that is not exactly picocom's is not removed (stays damaged)", ({"pico": "inex_t", "tail": "[CK] 210 P n=10"}, {}, {}), "DAMAGED", "grammar checker fails", ["picocom header removed (not board output)"], ["picocom trailer removed"]),
            ("D1: a closing block whose middle line is not exactly picocom's is not removed (stays damaged)", ({"pico": "inex_t2", "tail": "[CK] 210 P n=10"}, {}, {}), "DAMAGED", "grammar checker fails", ["picocom header removed (not board output)"], ["picocom trailer removed"]),
            ("D1: a header line that is not exactly picocom's is not removed", ({"pico": "inex_h", "tail": "[CK] 210 P n=10"}, {}, {}), "PASS", None, ["picocom trailer removed (not board output)"], ["picocom header removed"]),
            ("D1: picocom's text in the middle is board text (not removed)", ({}, {"pico": "mid"}, {}), "PASS", None, [], ["picocom header removed", "picocom trailer removed"]),
        ]
        for case in cases:
            name, (k1_, k2_, k3_), want, must = case[:4]
            pmust, pnot = case[4:6] if len(case) > 4 else ([], [])
            caps = []
            for j, kw in enumerate((k1_, k2_, k3_), 1):
                kw = dict(kw)
                if j == 3:
                    kw.setdefault("title", "State of the Art"); kw.setdefault("stop", 180)
                caps.append(synth_k(d, "boot%d" % j, **kw))
            outl = []
            got = verdict_c(caps, out=outl.append)
            text = "\n".join(outl)
            ok = got == want and (must is None or must in text) and all(s in text for s in pmust) and not any(s in text for s in pnot)
            r2 = subprocess.run(["bash", S2] + caps, capture_output=True, text=True)
            v2 = next((l.split(": ", 1)[1] for l in r2.stdout.splitlines() if l.startswith("SITTING (c): ")), "?")
            ok2 = v2 == want and r2.returncode == EXIT_C[want] and all(s in r2.stdout for s in pmust if s.startswith("picocom")) and not any(s in r2.stdout for s in pnot if s.startswith("picocom"))
            print("  [%s] selftest (c): %s -> %s%s; the second reader %s (exit %d)" % ("PASS" if ok and ok2 else "FAIL", name, got,
                  "" if ok else " - want %s%s" % (want, (", printing '%s'" % must) if must else ""), v2, r2.returncode))
            bad += 0 if ok and ok2 else 1
    finally:
        subprocess.run(["rm", "-rf", d])
    print("selftest (c): %s" % ("every case as declared, the second reader agreeing" if not bad else "%d case(s) not as declared" % bad))
    return bad


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--selftest"]:
        print("=== R0542 cores_sitting_rule.py --selftest: sitting (b)'s rule, A-Q3 (c) (ADR-0081 D14; SPEC 4.5), and sitting (c)'s (SPEC 6.7) ===")
        nb = selftest()
        nc = selftest_c()
        sys.exit(1 if nb or nc else 0)
    if len(a) == 9 and a[0] == "b":
        print("=== R0542 cores_sitting_rule.py b: sitting (b), the hash-cores image and the forced-wait pair (ADR-0080 D14, ADR-0081 D14; A-Q3 (c)) ===")
        v = verdict_b(a[1:5], a[5:9])
        sys.exit(EXIT[v])
    if len(a) == 4 and a[0] == "c":
        print("=== R0542 cores_sitting_rule.py c: sitting (c), the tripwire image - Capricorn One twice to t=205, State of the Art to t=180 (ADR-0080 D14, ADR-0081 D14) ===")
        v = verdict_c(a[1:4])
        sys.exit(EXIT_C[v])
    print("usage: cores_sitting_rule.py b <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4> | c <capricorn1> <capricorn2> <sota> | --selftest"); sys.exit(2)
