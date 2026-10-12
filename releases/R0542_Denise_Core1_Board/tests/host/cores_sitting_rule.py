#!/usr/bin/env python3
# cores_sitting_rule.py - R0542 (ADR-0081 D14, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 4.5): THE VERDICT OF SITTING (b). Mode `c` (sitting (c), the tripwire) is R0542 Part B's.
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
# Usage: python3 -I -B cores_sitting_rule.py b <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4>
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


def split_tail(path):
    """(the capture's text before its cut tail, the cut tail): the tail is the final line iff the file does not end with a newline"""
    raw = open(path, "rb").read().decode("utf-8", errors="replace").replace("\r", "").replace("\0", "")
    if raw != "" and not raw.endswith("\n"):                      # CT-UNTERMINATED: only a file that does not end with a newline
        k = raw.rfind("\n") + 1                                    # CT-LASTONLY: only the final line
        return raw[:k], raw[k:]
    return raw, ""


def lines_of(path):
    return split_tail(path)[0].split("\n")


def read_boot(cap, cmp_):
    L = lines_of(cap)
    tail = split_tail(cap)[1]
    b = {"tail": tail, "cap": cap, "name": "?", "cfg": "", "role": None, "bh": [l for l in L if l.startswith("[BH] ")], "fatal": [], "warn": [], "last": None,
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
    out = "\n".join(split_tail(cmp_)[0].split("\n"))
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
        if b["tail"]:
            out("  cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(b["tail"].encode("utf-8", errors="replace")),
                "".join(c if c.isprintable() else "?" for c in b["tail"][:40])))
        if b["role"] == "H" and last[0] > 0:
            out("  finding (reported, not judged): fqw = %d > 0 on an H boot - R-QUEUE-WAIT-READING re-opens" % last[0])
    def common(a, c):
        k = min(len(a), len(c))
        return next((j for j in range(k) if a[j] != c[j]), None), k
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


# ------------------------------------------------------------------ the self-test
def fnv(b):
    h = 0xcbf29ce484222325
    for x in b:
        h ^= x
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


def synth(d, name, role, fqw=40, wws=19, ww=20, bhmut=False, fatal=False, n=3099, bfline=True, exitc=0, roleflip=False, tail="", bhmut_k=3,
          midcut=False, note=True, t60_wws=None):
    cfg = " smp-cores=on%s board-hash=on id=x" % (" cores-fw=on" if (role == "W") != roleflip else "")
    kind = "w" if (role == "W") != roleflip else "h"
    L = ["=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on%s] ===" % (name, cfg.replace(" board-hash=on id=x", " disk=x.adf board-hash=on id=x")),
         "[BOOT] 4 MMU", "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=1/2/3", "[BOOT] 5 C"]
    for k in range(7):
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
    open(cap, "w").write("\n".join(L) + "\n" + tail)
    c = ["note: synthetic"]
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
        ]
        for name, spec, want in cases:
            caps, cmps = build(spec)
            got = {m: verdict_b(caps, cmps, out=lambda s: None, mode=m) for m in ("a", "b", "c")}
            ok = got == want
            r2 = subprocess.run(["bash", SECOND] + caps + cmps, capture_output=True, text=True)
            v2 = next((l.split(": ", 1)[1] for l in r2.stdout.splitlines() if l.startswith("SITTING (b): ")), "?")
            ok2 = v2 == want["c"] and r2.returncode == EXIT[want["c"]]
            print("  [%s] selftest: %s -> (a) %s, (b) %s, (c) %s [the verdict reads (c)]; the second reader %s (exit %d)%s" % (
                "PASS" if ok and ok2 else "FAIL", name, got["a"], got["b"], got["c"], v2, r2.returncode,
                "" if ok else " - want %s" % want))
            bad += 0 if ok and ok2 else 1
    finally:
        subprocess.run(["rm", "-rf", d])
    print("selftest: %s" % ("every case as declared, the second reader agreeing" if not bad else "%d case(s) not as declared" % bad))
    return bad


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--selftest"]:
        print("=== R0542 cores_sitting_rule.py --selftest: sitting (b)'s rule, A-Q3 (c) (ADR-0081 D14; SPEC 4.5) ===")
        sys.exit(1 if selftest() else 0)
    if len(a) == 9 and a[0] == "b":
        print("=== R0542 cores_sitting_rule.py b: sitting (b), the hash-cores image and the forced-wait pair (ADR-0080 D14, ADR-0081 D14; A-Q3 (c)) ===")
        v = verdict_b(a[1:5], a[5:9])
        sys.exit(EXIT[v])
    if a and a[0] == "c":
        print("mode c (sitting (c), the tripwire) is R0542 Part B's (commit B3)"); sys.exit(2)
    print("usage: cores_sitting_rule.py b <cap1> <cap2> <cap3> <cap4> <cmp1> <cmp2> <cmp3> <cmp4> | --selftest"); sys.exit(2)
