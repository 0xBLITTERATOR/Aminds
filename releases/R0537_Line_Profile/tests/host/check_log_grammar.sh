#!/usr/bin/env bash
# R0537 (specs/line_profile.md 3.1, 6.4, 7.3 A7) - THE CAPTURE-GRAMMAR CHECK of K-LP boots. It must pass on a capture BEFORE the capture is
# committed (R0534's A9 rule). It RE-IMPLEMENTS R0536's rules (as R0536's re-implemented R0535's; blind Gate 2, C1): R0535's G1-G5, ST, W1, W2
# and R0536's B1-B5, CPL, OFFF, ONF, TRI, BARF, BARV are copied from releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh, verbatim,
# and its per-boot logic is carried over with ONE change: for a K-LP boot (the banner's config holds line-profile=on) the status tail rule is
#     W1* W2* (BARF LPF | BARV LPV)          - the ` lp:` field after the bar field's `dead=0x.`, before ` fifo_empty_drains=`
# instead of R0536's `W1* W2* (BARF | BARV)`, which a K-LP status line cannot satisfy. Neither earlier script is edited. LT9's goldens are the
# proof that this re-implementation accepts what the C prints (the unit test builds a K-LP boot from the code's own output and runs this).
# The regular expressions L1, L2, L3, LPF, LPV, LE, LM below are the specification's (3.1), verbatim.
#
#   per boot (a boot starts at a banner line "=== Aminds IMAGE: <name> [<config>] ==="):
#   - every ON boot (smp=on), a K-BAR boot (smp-bar=on): R0536's rules, unchanged (see that script's header).
#   - a K-LP boot (line-profile=on, which needs smp-bar=on): the [LP] lines come DIRECTLY after the [BAR] run's last line (R0536's B5, or its
#     B4) and before the first status line: exactly one L3 iff the run is a B4 line, else one L1 then one L2 (a capture that ends inside
#     the run has the prefix). Every status line holds exactly one LPF (LPV iff the run is a B4) in the tail rule above. After every status
#     line (none in an L3 boot) come exactly six [LP] lines - e1, e2, e3, e4, mb, md in that order - each with the status line's t=; bin
#     indices ascend strictly, below 192 (e) or 64 (m), every count positive; the internal arithmetic of spec 3.1 (n = bins + u + o, the
#     sums' lower bounds, equal n over the four e lines, md.n = A.n + B.n of the status line's LPF, e.n <= mb.n <= md.n).
#   - an OFF boot, a K-SMP boot or a K-BAR boot (no line-profile=on): no [LP] line and no ` lp:` / ` lp=` field.
#   A capture that ends early (a hang), or inside a window's six [LP] lines, passes if every line it has is in the grammar and in order.
#
# TOKENS is the table of literal pieces the code prints (tests/check_smp_barrier.sh B16 requires every string literal smp_bar.c prints to be
# in it); this script checks that each token occurs in the regular expressions below, so the table, the regexes and the C cannot drift.
#
# Usage: bash check_log_grammar.sh <capture-file>      exit 0 pass, 1 grammar failure, 2 usage
set -u
F="${1:-}"
[ -f "${F}" ] || { echo "usage: $0 <capture-file>"; exit 2; }
exec python3 -I - "${F}" <<'PYEOF'
import re, sys

# ---- R0535's, verbatim ----------------------------------------------------------------------------------------------------------------
G = {
 "G1": r"^\[SMP\] core [123]: arrived arr_us=[0-9]+ seen_us=[0-9]+ el=[0-9]+ midr=0x[0-9A-F]{16} mpidr=0x[0-9A-F]{16} x0=0x[0-9A-F]{16} daif=0x[0-9A-F]{8} sctlr_el2=0x[0-9A-F]{16} hcr_el2=0x[0-9A-F]{16} actlr_el2=0x[0-9A-F]{16} cpuactlr=0x[0-9A-F]{16} cpuectlr=0x[0-9A-F]{16}/0x[0-9A-F]{16} smpen=(?:found|set|CLEAR) cptr_el2=0x[0-9A-F]{8}/0x[0-9A-F]{8} cpacr_el1=0x[0-9A-F]{8}/0x[0-9A-F]{8} cnthctl=0x[0-9A-F]{8} mdcr_el2=0x[0-9A-F]{8} cntfrq=[0-9]+ fpcr=0x[0-9A-F]{8} fp=(?:ok|BAD) join=(?:ok|BAD) sctlr_el1=0x[0-9A-F]{16} ttbr0=0x[0-9A-F]{16} stk=(?:ok|BAD) sp=0x[0-9A-F]{16} hyp=(?:A|-)(?:B|-)(?:C|-) fault=(?:none|(?:early|late):esr=0x[0-9A-F]{8},elr=0x[0-9A-F]{16},far=0x[0-9A-F]{16},el=[0-9]+,vec=[0-9]+)$",
 "G2": r"^\[SMP\] core [123]: no arrival timeout_ms=[0-9]+ waited_us=[0-9]+ spin=0x[0-9A-F]{16} estep=[0-9]+ lstep=[0-9]+ el=[0-9]+ midr=0x[0-9A-F]{16} fault=(?:none|(?:early|late):esr=0x[0-9A-F]{8},elr=0x[0-9A-F]{16},far=0x[0-9A-F]{16},el=[0-9]+,vec=[0-9]+)$",
 "G3": r"^\[SMP\] core [123]: not released spin=0x[0-9A-F]{16}$",
 "G4": r"^\[SMP\] refused: (?:mmu-off sctlr_el1=0x[0-9A-F]{16}|already-released)$",
 "G5": r"^\[SMP\] FATAL core 0 el=[0-9]+ vec=[0-9]+ esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} spsr=0x[0-9A-F]{16} ec=(?:[a-z0-9-]+|0x[0-9A-F]{2}) halted$",
}
ST = r" smp=[0-3]/3 wk=(?:[0-9]+|-)/(?:[0-9]+|-)/(?:[0-9]+|-)"
W1 = r" WARNING smp: core [123] fault esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} el=[0-9]+ vec=[0-9]+ benchmark=void"
W2 = r" WARNING smp: core [123] stack canary overwritten benchmark=void"

# ---- the specification's (3.1), verbatim -----------------------------------------------------------------------------------------------
N    = r"[0-9]+"
H16  = r"0x[0-9A-F]{16}"
VAR  = r"(?:rt|ping|star)-(?:mon|spin|dmb|sev)"
B1 = r"^\[BAR\] A id isar0=H16 ctr=H16 cntfrq=N cal_min=N cal_p50=N cal_max=N n=N$"
B2 = r"^\[BAR\] A VAR k=[123] w=[123]{1,3} n=N min=N p50=N p99=N max=N xd50=N xd99=N xdmax=N chk=(?:N|-) to=N$"
B3 = r"^\[BAR\] A VAR k=[123] w=[123]{1,3} void reason=(?:dead|timeout)$"   # dead: the worker was dead before the variant; timeout: its own wait or MODE switch
B4 = r"^\[BAR\] A void reason=(?:pmu|no-worker|ring)$"
B5 = r"^\[BAR\] B begin workers=0x[1-7] sched=AAABABA1BBB11A1A3113B33B133A31B3 tmo_us=N cal=N$"
CPL  = r"(?:N|-)"
OFFF = r"N/CPL/N"                          # nf / cycles per line / lines
ONF  = r"N/CPL/N(?:/N){9}"                 # + nbv / xsv / x50 / x99 / xmax / lag / to / ms / rd   (rd: revision 2)
TRI  = r"N/N/N"
BARF = r" bar: A=OFFF B=OFFF 1=ONF 3=ONF xd=TRI wt=TRI rl=N/N dead=0x[0-7]"
BARV = r" bar=void"

# ---- the specification's (3.1), R0537, verbatim ------------------------------------------------------------------------------------------
CS   = r"N/N/N/N/N/N/N/N/N"              # n / I / D' / P' / R' / H' / np / nr / nh  (raw sums, spec 2.5)
L1 = r"^\[LP\] cal n=N d_in=N/N/N d_tot=N s_in=N/N/N s_tot=N merge=N$"
L2 = r"^\[LP\] begin elo=-8192 esh=7 enb=192 msh=11 mnb=64 groups=4$"
L3 = r"^\[LP\] void reason=bar$"
LPF = r" lp: A=CS B=CS 1=CS 3=CS rec=N/N/N/N ro=N pr=N neg=N bad=N"
LPV = r" lp=void"
BINS = r"(?:-|N:N(?:,N:N)*)"              # the non-zero bins, ascending: index:count
LE = r"^\[LP\] t=(?:N)s e[1-4] n=N u=N/N o=N/N b=BINS$"
LM = r"^\[LP\] t=(?:N)s m[bd] n=N o=N b=BINS$"

TOKENS = [
    "[BAR] A id isar0=", " ctr=", " cntfrq=", " cal_min=", " cal_p50=", " cal_max=", " n=", "\n",
    "[BAR] A ", " k=", " w=", " void reason=", "timeout", "dead", " min=", " p50=", " p99=", " max=", " xd50=", " xd99=", " xdmax=",
    " chk=", " chk=-", " to=", "[BAR] A void reason=", "pmu", "no-worker", "ring",
    "rt-mon", "rt-spin", "rt-dmb", "rt-sev", "ping-mon", "ping-spin", "star-mon", "star-spin",
    "[BAR] B begin workers=", " sched=", " tmo_us=", " cal=",
    " bar=void", " bar: A=", " B=", " 1=", " 3=", "/", "-", " xd=", " wt=", " rl=", " dead=",
    # R0537: the literal pieces smp_lprof.c prints (tests/check_line_profile.sh LP12 requires every string literal it passes to uart0_puts,
    # lp_put_kv or lp_put_cs to be in this table); a leading or trailing newline is not part of a piece's spelling in the grammar
    "[LP] cal", " d_in=", " d_tot=", " s_in=", " s_tot=", " merge=", "[LP] void reason=bar\n", "\n[LP] begin elo=-", " esh=", " enb=", " msh=",
    " mnb=", " groups=", " lp=void", " lp: A=", " rec=", " ro=", " pr=", " neg=", " bad=", " b=", ",", ":", "[LP] t=", "s ", "s mb", "s md",
    " u=", " o=",
]


def expand(t):
    for name, val in (("OFFF", OFFF), ("ONF", ONF), ("TRI", TRI), ("CPL", CPL), ("H16", H16), ("VAR", VAR), ("CS", CS), ("BINS", BINS), ("N", N)):
        t = re.sub(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % name, lambda _m, v=val: v, t)
    return t


RX = {k: re.compile(expand(v)) for k, v in (("B1", B1), ("B2", B2), ("B3", B3), ("B4", B4), ("B5", B5))}
LX = {k: re.compile(expand(v)) for k, v in (("L1", L1), ("L2", L2), ("L3", L3), ("LE", LE), ("LM", LM))}
BARF_X, BARV_X = expand(BARF), BARV
LPF_X, LPV_X = expand(LPF), LPV
fail = []
# the token table's own check: each token occurs in one spelling of a template (its (?:a|b) alternations taken each way, CPL and VAR
# written out, backslashes removed), or is the line end


def spellings(t):
    m = re.search(r"\(\?:([^()]*\|[^()]*)\)", t)
    if not m:
        return [re.sub(r"\\(.)", r"\1", t)]
    out = []
    for alt in m.group(1).split("|"):
        out += spellings(t[:m.start()] + alt + t[m.end():])
    return out


plain = []
for t in (B1, B2, B3, B4, B5, BARF, BARV, L1, L2, L3, LPF, LPV, LE, LM):
    for name, val in (("OFFF", OFFF), ("ONF", ONF), ("TRI", TRI), ("CPL", CPL), ("VAR", VAR), ("CS", CS)):
        t = re.sub(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % name, lambda _m, v=val: v, t)
    t = t.replace("e[1-4]", "e(?:1|2|3|4)").replace("m[bd]", "m(?:b|d)")
    plain += spellings(t)
for t in TOKENS:
    tt = t.strip("\n")
    if not (tt == "" or any(tt in p for p in plain)):
        fail.append("the token %r occurs in no regular expression" % t)

BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
raw = open(sys.argv[1], "rb").read().decode("utf-8", errors="replace")
lines = [l.rstrip("\r") for l in raw.split("\n")]
if lines and lines[-1] == "":
    lines.pop()                      # the empty piece after the last newline is not a line (a capture that ends inside a window ends after a newline)
boots, cur = [], None
for n, l in enumerate(lines, 1):
    m = BANNER.match(l)
    if m:
        cfg = m.group(2).split()
        cur = (m.group(1), "smp=on" in cfg, "smp-bar=on" in cfg, [], "line-profile=on" in cfg)
        boots.append(cur)
        continue
    if cur is None:
        if l.startswith("[SMP] ") or l.startswith("[BAR]") or l.startswith("[LP]") or " smp=" in l or "WARNING smp:" in l or " bar:" in l or " bar=" in l or " lp:" in l or " lp=" in l:
            fail.append("line %d: SMP or BAR output before any banner: %s" % (n, l[:80]))
        continue
    cur[3].append((n, l))


def expected_order(U):
    """spec 3.3: for each usable core n ascending rt-mon, rt-spin, rt-dmb, rt-sev (k=1 w=n); ping-mon, ping-spin (w = the lowest); the star
    k=2 w=12 if cores 1 and 2; the star k=3 w=123 if all three."""
    o = []
    for c in sorted(U):
        o += [("rt-" + d, "1", str(c)) for d in ("mon", "spin", "dmb", "sev")]
    if U:
        o += [("ping-mon", "1", str(min(U))), ("ping-spin", "1", str(min(U)))]
    if {1, 2} <= U:
        o += [("star-mon", "2", "12"), ("star-spin", "2", "12")]
    if U == {1, 2, 3}:
        o += [("star-mon", "3", "123"), ("star-spin", "3", "123")]
    return o


def parse_bins(txt, limit, what, n, fail):
    """-> (sum of counts, ok). Indices strictly ascending, below `limit`, every count positive."""
    if txt == "-":
        return 0, True
    tot, prev, ok = 0, -1, True
    for it in txt.split(","):
        a, b = it.split(":")
        a, b = int(a), int(b)
        if a <= prev:
            fail.append("line %d: %s: bin indices do not ascend strictly (%d after %d)" % (n, what, a, prev)); ok = False
        if a >= limit:
            fail.append("line %d: %s: bin index %d is not below %d" % (n, what, a, limit)); ok = False
        if b <= 0:
            fail.append("line %d: %s: a bin count of %d" % (n, what, b)); ok = False
        prev = a
        tot += b
    return tot, ok


def check_window(name, body, i, status, fail):
    """The six [LP] lines after the status line body[i]: e1 e2 e3 e4 mb md, the status line's t=, and the arithmetic of spec 3.1."""
    tm = re.match(r"\[R0449 KS\] t=([0-9]+)s", status)
    t = tm.group(1) if tm else None
    mA = re.search(r" lp: A=([0-9]+)/", status)
    mB = re.search(r" B=([0-9]+)/[0-9/]* 1=", status.split(" lp: ", 1)[1] if " lp: " in status else "")
    want = ["e1", "e2", "e3", "e4", "mb", "md"]
    # Gate 4 amendment (docs/gate4_board_sitting.md, 3): at t=60s the guest's on_status callback prints the R0454 D8 [prime, run end] block
    # (a D8 line, indented continuation lines, the "audio delivery" line, a blank line) BETWEEN the status line and the [LP] lines
    # (guest.c: on_status, then "\n", then smp_lprof_after_status). R0536's captures carry the same block after their t=60s line. It is the
    # existing audio summary, not damage: exactly that block shape is skipped, once, directly after the status line; any other line there
    # still leaves the window short.
    j = i + 1
    if j < len(body) and re.match(r"^\[R0454 KS\] D8 \[prime, run end\]: ", body[j][1]):
        j += 1
        while j < len(body) and (re.match(r"^ {8}\S", body[j][1]) or body[j][1] == ""):
            j += 1
        if j < len(body) and re.match(r"^\[R0454 KS\] audio delivery: ", body[j][1]):
            j += 1
            while j < len(body) and body[j][1] == "":
                j += 1
        else:
            j = i + 1
    got = body[j:j + 6]
    ns = {}
    for k, (n, l) in enumerate(got):
        rx = LX["LE"] if k < 4 else LX["LM"]
        m = rx.match(l)
        if not m:
            if not l.startswith("[LP]") and k < len(got):
                fail.append("line %d: window of t=%ss: %d [LP] line(s) after the status line, want 6 (this line is %r)" % (n, t, k, l[:60])); return
            fail.append("line %d: window of t=%ss: [LP] line %d is not in the grammar (%s): %s" % (n, t, k + 1, want[k], l[:100])); return
        mm = re.match(r"^\[LP\] t=([0-9]+)s (e[1-4]|m[bd]) n=([0-9]+) ", l)
        if mm.group(1) != t:
            fail.append("line %d: window of t=%ss: the [LP] line has t=%ss" % (n, t, mm.group(1)))
        if mm.group(2) != want[k]:
            fail.append("line %d: window of t=%ss: [LP] line %d is %s, want %s" % (n, t, k + 1, mm.group(2), want[k]))
        cnt = int(mm.group(3))
        bt = l.split(" b=", 1)[1]
        if k < 4:
            me = re.match(r"^\[LP\] t=[0-9]+s e[1-4] n=([0-9]+) u=([0-9]+)/([0-9]+) o=([0-9]+)/([0-9]+) b=", l)
            nn_, un, us, on, os_ = (int(x) for x in me.groups())
            tot, ok = parse_bins(bt, 192, "e line", n, fail)
            if nn_ != tot + un + on:
                fail.append("line %d: %s n=%d is not the bins %d + u %d + o %d" % (n, want[k], nn_, tot, un, on))
            if us < 8193 * un or (un == 0) != (us == 0):
                fail.append("line %d: %s u=%d/%d violates sum >= 8193 x count (and a zero count has a zero sum)" % (n, want[k], un, us))
            if os_ < 16384 * on or (on == 0) != (os_ == 0):
                fail.append("line %d: %s o=%d/%d violates sum >= 16384 x count (and a zero count has a zero sum)" % (n, want[k], on, os_))
        else:
            me = re.match(r"^\[LP\] t=[0-9]+s m[bd] n=([0-9]+) o=([0-9]+) b=", l)
            nn_, o_ = (int(x) for x in me.groups())
            tot, ok = parse_bins(bt, 64, "m line", n, fail)
            if nn_ != tot + o_:
                fail.append("line %d: %s n=%d is not the bins %d + o %d" % (n, want[k], nn_, tot, o_))
        ns[want[k]] = nn_
    if len(got) == 6 and len(ns) == 6:
        if len({ns["e1"], ns["e2"], ns["e3"], ns["e4"]}) != 1:
            fail.append("line %d: window of t=%ss: the four e lines have different n: %s" % (got[0][0], t, [ns[k] for k in want[:4]]))
        if mA and mB and ns["md"] != int(mA.group(1)) + int(mB.group(1)):
            fail.append("line %d: window of t=%ss: md n=%d is not A n %s + B n %s of the lp: field" % (got[5][0], t, ns["md"], mA.group(1), mB.group(1)))
        if not (ns["e1"] <= ns["mb"] <= ns["md"]):
            fail.append("line %d: window of t=%ss: e n=%d <= mb n=%d <= md n=%d does not hold" % (got[0][0], t, ns["e1"], ns["mb"], ns["md"]))


summary = []
for name, on, bar, body, lp in boots:
    if not on:
        for n, l in body:
            if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
                fail.append("line %d: SMP output in an OFF boot (%s): %s" % (n, name, l[:80]))
    if not bar:
        for n, l in body:
            if l.startswith("[BAR]") or " bar:" in l or " bar=" in l:
                fail.append("line %d: BAR output in a boot without smp-bar=on (%s): %s" % (n, name, l[:80]))
    if not lp:
        for n, l in body:
            if l.startswith("[LP]") or " lp:" in l or " lp=" in l:
                fail.append("line %d: LP output in a boot without line-profile=on (%s): %s" % (n, name, l[:80]))
    if lp and not bar:
        fail.append("%s: line-profile=on without smp-bar=on" % name)
        if not on:
            summary.append("%s: OFF, no SMP or BAR output" % name)
    if bar and not on:
        fail.append("%s: smp-bar=on without smp=on" % name)
    if not on:
        continue
    # ---- R0535's rules for an ON boot
    m4 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 4 ")), None)
    m5 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 5 ")), None)
    core, arrived, last_core = [], set(), None
    for i, (n, l) in enumerate(body):
        if not l.startswith("[SMP] "):
            continue
        kind = next((k for k, r in G.items() if re.match(r, l)), None)
        if kind is None:
            fail.append("line %d: an [SMP] line not in the grammar: %s" % (n, l[:100])); continue
        if kind == "G5":
            continue
        if m4 is None or i < m4 or (m5 is not None and i > m5):
            fail.append("line %d: %s line outside marker 4 .. marker 5" % (n, kind))
        core.append((n, kind, l))
        last_core = i
        if kind == "G1":
            arrived.add(int(re.match(r"^\[SMP\] core ([123]):", l).group(1)))
    kinds = [k for _, k, _ in core]
    if kinds != ["G4"]:
        order = [re.match(r"^\[SMP\] core ([123]):", l).group(1) if k != "G4" else "G4" for _, k, l in core]
        if m5 is not None and order != ["1", "2", "3"]:
            fail.append("%s: the core lines are %s, not core 1, 2, 3 once each in order (or one G4)" % (name, order))
        elif m5 is None and order != ["1", "2", "3"][:len(order)]:
            fail.append("%s: the core lines are %s (capture ends before marker 5)" % (name, order))
    first_st = next((i for i, (n, l) in enumerate(body) if l.startswith("[R0449 KS] t=")), None)
    # ---- the [BAR] run
    runk = None
    if bar:
        bi = [i for i, (n, l) in enumerate(body) if l.startswith("[BAR]")]
        if bi:
            if bi != list(range(bi[0], bi[-1] + 1)):
                fail.append("%s: the [BAR] lines are not one contiguous run" % name)
            if last_core is not None and bi[0] < last_core:
                fail.append("%s: a [BAR] line before the last [SMP] core line" % name)
            if first_st is not None and bi[-1] > first_st:
                fail.append("%s: a [BAR] line after the first status line" % name)
            run_ = [body[i] for i in bi]
            k0 = [k for k, r in RX.items() if r.match(run_[0][1])]
            if k0 == ["B4"]:
                runk = "B4"
                if len(run_) != 1:
                    fail.append("%s: lines after a B4 line in the [BAR] run" % name)
            elif k0 == ["B1"]:
                runk = "B1"
                var, b5 = [], None
                for n, l in run_[1:]:
                    kk = [k for k, r in RX.items() if r.match(l)]
                    if b5 is not None:
                        fail.append("line %d: a [BAR] line after the B5 line: %s" % (n, l[:80])); continue
                    if kk in (["B2"], ["B3"]):
                        mm = re.match(r"^\[BAR\] A (\S+) k=([123]) w=([123]+) ", l)
                        var.append((mm.group(1), mm.group(2), mm.group(3)))
                    elif kk == ["B5"]:
                        b5 = (n, l)
                    else:
                        fail.append("line %d: a [BAR] line not in the grammar (or out of place): %s" % (n, l[:100]))
                U = set(int(w) for nm_, k, w in var if nm_.startswith("rt-"))
                exp = expected_order(U)
                if b5 is not None and var != exp:
                    fail.append("%s: the variant lines are %s, not spec 3.3's order %s" % (name, var, exp))
                elif b5 is None and var != exp[:len(var)]:
                    fail.append("%s: the variant lines are out of spec 3.3's order (capture ends inside the run)" % name)
                if len(set((a, c) for a, b, c in var)) != len(var):
                    fail.append("%s: a (name, w) twice" % name)
                if b5 is not None:
                    mask = int(re.search(r"workers=0x([1-7])", b5[1]).group(1), 16)
                    wk = set(c for c in (1, 2, 3) if (mask >> (c - 1)) & 1)
                    if not wk <= U or not wk <= arrived:
                        fail.append("line %d: B5's workers %s are not a subset of the rt- cores %s and the arrived cores %s" % (b5[0], sorted(wk), sorted(U), sorted(arrived)))
                elif first_st is not None:
                    fail.append("%s: the [BAR] run has no B5 line before the first status line" % name)
            else:
                fail.append("line %d: the [BAR] run does not begin with a B1 or a B4 line: %s" % (run_[0][0], run_[0][1][:100]))
        elif first_st is not None:
            fail.append("%s: a K-BAR boot with status lines but no [BAR] line" % name)
    # ---- R0537: the [LP] run, directly after the [BAR] run and before the first status line
    lpvoid = None
    if lp and bar:
        li = [i for i, (n, l) in enumerate(body) if l.startswith("[LP]") and (first_st is None or i < first_st)]
        bi_ = [i for i, (n, l) in enumerate(body) if l.startswith("[BAR]")]
        lpvoid = runk == "B4"
        if li:
            if li != list(range(li[0], li[-1] + 1)):
                fail.append("%s: the [LP] lines before the first status line are not one contiguous run" % name)
            if not bi_ or li[0] != bi_[-1] + 1:
                fail.append("line %d: the [LP] run does not directly follow the [BAR] run" % body[li[0]][0])
            kinds_ = []
            for i in li:
                n, l = body[i]
                kk = [k for k in ("L1", "L2", "L3") if LX[k].match(l)]
                if not kk:
                    fail.append("line %d: an [LP] line not in the grammar (or not a boot line): %s" % (n, l[:100]))
                else:
                    kinds_.append(kk[0])
            want_ = ["L3"] if lpvoid else ["L1", "L2"]
            if kinds_ != want_[:len(kinds_)]:
                fail.append("%s: the [LP] run is %s, want %s (the [BAR] run is a %s)" % (name, kinds_, want_, runk))
            elif len(kinds_) < len(want_) and first_st is not None:
                fail.append("%s: the [LP] run is %s, want %s before the first status line" % (name, kinds_, want_))
        elif first_st is not None and runk is not None and (runk == "B4" or any(re.match(RX["B5"], l) for n, l in body)):
            fail.append("%s: a K-LP boot with status lines but no [LP] run" % name)
    # ---- the status lines
    seen_w1, nst, nwin = [], 0, 0
    lp_idx = set()
    for n, l in body:
        if not l.startswith("[R0449 KS] t="):
            if re.search(ST, l) or "WARNING smp:" in l or (bar and (" bar:" in l or " bar=" in l)) or (lp and (" lp:" in l or " lp=" in l)):
                fail.append("line %d: a status field or WARNING outside a status line: %s" % (n, l[:80]))
            continue
        nst += 1
        sts = list(re.finditer(ST, l))
        if len(sts) != 1:
            fail.append("line %d: %d ST fields in a status line" % (n, len(sts))); continue
        tail = l[sts[0].end():]
        k = tail.find(" fifo_empty_drains=")
        tail = tail if k < 0 else tail[:k]
        if bar:
            if l.count(" bar:") + l.count(" bar=") != 1:
                fail.append("line %d: %d bar fields in a K-BAR status line (want 1)" % (n, l.count(" bar:") + l.count(" bar=")))
            if lp:
                # R0537: the status tail rule is W1* W2* (BARF LPF | BARV LPV); LPV iff the run is a B4 line
                if l.count(" lp:") + l.count(" lp=") != 1:
                    fail.append("line %d: %d lp fields in a K-LP status line (want 1)" % (n, l.count(" lp:") + l.count(" lp=")))
                if not re.fullmatch(r"(?:%s)*(?:%s)*(?:%s%s|%s%s)" % (W1, W2, BARF_X, LPF_X, BARV_X, LPV_X), tail):
                    fail.append("line %d: after ST only W1s, then W2s, then one bar field with its lp field may follow: %r" % (n, tail[:100]))
                if " lp=void" in tail and not lpvoid:
                    fail.append("line %d: lp=void in a boot whose [BAR] run is not a B4 line" % n)
                if " lp: " in tail and lpvoid:
                    fail.append("line %d: an lp: field in a boot whose [BAR] run is a B4 line" % n)
            elif not re.fullmatch(r"(?:%s)*(?:%s)*(?:%s|%s)" % (W1, W2, BARF_X, BARV_X), tail):
                fail.append("line %d: after ST only W1s, then W2s, then one bar field may follow: %r" % (n, tail[:100]))
            if " bar=void" in tail and runk != "B4":
                fail.append("line %d: bar=void in a boot whose [BAR] run is not a B4 line" % n)
        elif not re.fullmatch(r"(?:%s)*(?:%s)*" % (W1, W2), tail):
            fail.append("line %d: after ST only W1s then W2s may follow: %r" % (n, tail[:80]))
        if lp and bar and not lpvoid and lpvoid is not None:
            i_ = next(i for i, (nn, ll) in enumerate(body) if nn == n)
            check_window(name, body, i_, l, fail)
            nwin += 1
        elif lp and bar:
            for nn, ll in body[next(i for i, (nn, ll) in enumerate(body) if nn == n) + 1:][:1]:
                if ll.startswith("[LP]"):
                    fail.append("line %d: an [LP] line after a status line of an L3 (lp=void) boot" % nn)
        w1s = re.findall(W1, l)
        missing = [w for w in seen_w1 if w not in w1s]
        if missing:
            fail.append("line %d: a WARNING of an earlier line is missing: %s" % (n, missing[0][:60]))
        for w in w1s:
            if w not in seen_w1:
                seen_w1.append(w)
    nbar = sum(1 for n, l in body if l.startswith("[BAR]"))
    summary.append("%s: %s, %d [SMP] line(s) (%s), %s%d status line(s), %d latched W1%s" %
                   (name, "K-LP" if lp else ("K-BAR" if bar else "ON"), len(core), ",".join(kinds),
                    (("%d [BAR] line(s), " % nbar) if bar else "") + (("%d [LP] line(s), %d window(s), " % (sum(1 for n, l in body if l.startswith("[LP]")), nwin)) if lp else ""),
                    nst, len(seen_w1), "" if m5 is not None and (not bar or nst) else "; ends early"))
if not boots:
    fail.append("no banner line")
for f in fail[:20]:
    print("  [FAIL] " + f)
if not fail:
    print("  [PASS] grammar: " + "; ".join(summary))
sys.exit(1 if fail else 0)
PYEOF
