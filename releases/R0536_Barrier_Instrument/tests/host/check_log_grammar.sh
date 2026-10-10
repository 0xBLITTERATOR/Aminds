#!/usr/bin/env bash
# R0536 (specs/barrier_instrument.md 3.1, 6.4, 7 A7) - THE CAPTURE-GRAMMAR CHECK of K-BAR boots. It must pass on a capture BEFORE the
# capture is committed (R0534's A9 rule). The regular expressions B1-B5, CPL, OFFF, ONF, TRI, BARF, BARV below are the specification's,
# verbatim; R0535's G1-G5, ST, W1, W2 are copied from releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh, verbatim (that
# script is not edited: its "after ST only W1s then W2s" tail rule cannot pass a K-BAR status line, so a K-BAR boot is checked here against
# R0535's rules with the ` bar:` field allowed after the W2s - ADR-0075 D10, ADR-0074 D10 as annotated).
#
#   per boot (a boot starts at a banner line "=== Aminds IMAGE: <name> [<config>] ==="):
#   - every ON boot (the banner's config holds smp=on): R0535's rules - every "[SMP] " line in G1-G5; the core lines (1, 2, 3 once each in
#     order, or one G4) between marker 4 and marker 5; every "[R0449 KS] t=" status line holds exactly one ST, then only W1s, then W2s, then
#     (K-BAR only) exactly one BARF or BARV, before " fifo_empty_drains=" or the end of the line; a W1 once printed is on every later line.
#   - a K-BAR boot (the config also holds smp-bar=on): ONE contiguous run of "[BAR]" lines after the last [SMP] core line and before the first
#     status line: either exactly one B4, or one B1, the variant lines (B2 or B3) in the fixed order of spec 3.3 for the cores that appear in
#     the rt- lines (each (name, w) once), then one B5 whose workers mask is a subset of those cores and of the cores that arrived; BARV only
#     in a boot whose run is a B4.
#   - an OFF boot or a K-SMP boot (no smp-bar=on): no "[BAR]" line and no " bar:" / " bar=" field.
#   A capture that ends early (a hang) passes if every line it has is in the grammar and in order; the verdict says so.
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

TOKENS = [
    "[BAR] A id isar0=", " ctr=", " cntfrq=", " cal_min=", " cal_p50=", " cal_max=", " n=", "\n",
    "[BAR] A ", " k=", " w=", " void reason=", "timeout", "dead", " min=", " p50=", " p99=", " max=", " xd50=", " xd99=", " xdmax=",
    " chk=", " chk=-", " to=", "[BAR] A void reason=", "pmu", "no-worker", "ring",
    "rt-mon", "rt-spin", "rt-dmb", "rt-sev", "ping-mon", "ping-spin", "star-mon", "star-spin",
    "[BAR] B begin workers=", " sched=", " tmo_us=", " cal=",
    " bar=void", " bar: A=", " B=", " 1=", " 3=", "/", "-", " xd=", " wt=", " rl=", " dead=",
]


def expand(t):
    for name, val in (("OFFF", OFFF), ("ONF", ONF), ("TRI", TRI), ("CPL", CPL), ("H16", H16), ("VAR", VAR), ("N", N)):
        t = re.sub(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % name, lambda _m, v=val: v, t)
    return t


RX = {k: re.compile(expand(v)) for k, v in (("B1", B1), ("B2", B2), ("B3", B3), ("B4", B4), ("B5", B5))}
BARF_X, BARV_X = expand(BARF), BARV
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
for t in (B1, B2, B3, B4, B5, BARF, BARV):
    for name, val in (("OFFF", OFFF), ("ONF", ONF), ("TRI", TRI), ("CPL", CPL), ("VAR", VAR)):
        t = re.sub(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % name, lambda _m, v=val: v, t)
    plain += spellings(t)
for t in TOKENS:
    if not (t == "\n" or any(t in p for p in plain)):
        fail.append("the token %r occurs in no regular expression" % t)

BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
raw = open(sys.argv[1], "rb").read().decode("utf-8", errors="replace")
lines = [l.rstrip("\r") for l in raw.split("\n")]
boots, cur = [], None
for n, l in enumerate(lines, 1):
    m = BANNER.match(l)
    if m:
        cfg = m.group(2).split()
        cur = (m.group(1), "smp=on" in cfg, "smp-bar=on" in cfg, [])
        boots.append(cur)
        continue
    if cur is None:
        if l.startswith("[SMP] ") or l.startswith("[BAR]") or " smp=" in l or "WARNING smp:" in l or " bar:" in l or " bar=" in l:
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


summary = []
for name, on, bar, body in boots:
    if not on:
        for n, l in body:
            if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
                fail.append("line %d: SMP output in an OFF boot (%s): %s" % (n, name, l[:80]))
    if not bar:
        for n, l in body:
            if l.startswith("[BAR]") or " bar:" in l or " bar=" in l:
                fail.append("line %d: BAR output in a boot without smp-bar=on (%s): %s" % (n, name, l[:80]))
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
    # ---- the status lines
    seen_w1, nst = [], 0
    for n, l in body:
        if not l.startswith("[R0449 KS] t="):
            if re.search(ST, l) or "WARNING smp:" in l or (bar and (" bar:" in l or " bar=" in l)):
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
            if not re.fullmatch(r"(?:%s)*(?:%s)*(?:%s|%s)" % (W1, W2, BARF_X, BARV_X), tail):
                fail.append("line %d: after ST only W1s, then W2s, then one bar field may follow: %r" % (n, tail[:100]))
            if " bar=void" in tail and runk != "B4":
                fail.append("line %d: bar=void in a boot whose [BAR] run is not a B4 line" % n)
        elif not re.fullmatch(r"(?:%s)*(?:%s)*" % (W1, W2), tail):
            fail.append("line %d: after ST only W1s then W2s may follow: %r" % (n, tail[:80]))
        w1s = re.findall(W1, l)
        missing = [w for w in seen_w1 if w not in w1s]
        if missing:
            fail.append("line %d: a WARNING of an earlier line is missing: %s" % (n, missing[0][:60]))
        for w in w1s:
            if w not in seen_w1:
                seen_w1.append(w)
    nbar = sum(1 for n, l in body if l.startswith("[BAR]"))
    summary.append("%s: %s, %d [SMP] line(s) (%s), %s%d status line(s), %d latched W1%s" %
                   (name, "K-BAR" if bar else "ON", len(core), ",".join(kinds), ("%d [BAR] line(s), " % nbar) if bar else "", nst, len(seen_w1),
                    "" if m5 is not None and (not bar or nst) else "; ends early"))
if not boots:
    fail.append("no banner line")
for f in fail[:20]:
    print("  [FAIL] " + f)
if not fail:
    print("  [PASS] grammar: " + "; ".join(summary))
sys.exit(1 if fail else 0)
PYEOF
