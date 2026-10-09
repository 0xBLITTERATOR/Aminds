#!/usr/bin/env bash
# R0535 (specs/secondary_release.md 3.1, 6.4, 7 A8) - THE CAPTURE-GRAMMAR CHECK.  It must pass on a capture BEFORE the capture is committed
# (R0534's A9 rule).  The regular expressions G1-G5, ST, W1, W2 below are the specification's, verbatim.
#
#   per boot (a boot starts at a banner line "=== Aminds IMAGE: <name> [<config>] ==="):
#   - an ON boot (the banner's config holds smp=on): every line beginning "[SMP] " matches one of G1-G5; the three core lines (core 1, 2,
#     3, in that order, each once) or one G4 line follow marker 4 and precede marker 5; every "[R0449 KS] t=" status line contains exactly
#     one ST, followed (before " fifo_empty_drains=", or the end of the line) only by W1s and then W2s; after the first W1, every later
#     status line contains it.
#   - an OFF boot: no "[SMP] " line, no " smp=" field, no "WARNING smp:".
#   A capture that ends before marker 5 (a hang) passes if every line it has is in the grammar and in order; the verdict says so.
#
# Usage: bash check_log_grammar.sh <capture-file>      exit 0 pass, 1 grammar failure, 2 usage
set -u
F="${1:-}"
[ -f "${F}" ] || { echo "usage: $0 <capture-file>"; exit 2; }
exec python3 -I - "${F}" <<'PYEOF'
import re, sys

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
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")

raw = open(sys.argv[1], "rb").read().decode("utf-8", errors="replace")
lines = [l.rstrip("\r") for l in raw.split("\n")]
fail = []
boots = []                                           # [(name, on, [(lineno, text)])]
cur = None
for n, l in enumerate(lines, 1):
    m = BANNER.match(l)
    if m:
        cur = (m.group(1), "smp=on" in m.group(2).split(), [])
        boots.append(cur)
        continue
    if cur is None:
        if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
            fail.append("line %d: SMP output before any banner: %s" % (n, l[:80]))
        continue
    cur[2].append((n, l))
summary = []
for name, on, body in boots:
    if not on:
        for n, l in body:
            if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
                fail.append("line %d: SMP output in an OFF boot (%s): %s" % (n, name, l[:80]))
        summary.append("%s: OFF, no SMP output" % name)
        continue
    m4 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 4 ")), None)
    m5 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 5 ")), None)
    core = []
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
    kinds = [k for _, k, _ in core]
    if kinds == ["G4"]:
        pass
    else:
        order = [re.match(r"^\[SMP\] core ([123]):", l).group(1) if k != "G4" else "G4" for _, k, l in core]
        if m5 is not None and order != ["1", "2", "3"]:
            fail.append("%s: the core lines are %s, not core 1, 2, 3 once each in order (or one G4)" % (name, order))
        elif m5 is None and order != ["1", "2", "3"][:len(order)]:
            fail.append("%s: the core lines are %s (capture ends before marker 5)" % (name, order))
    seen_w1, nst = [], 0
    for n, l in body:
        if not l.startswith("[R0449 KS] t="):
            if re.search(ST, l) or "WARNING smp:" in l:
                fail.append("line %d: a status field or WARNING outside a status line: %s" % (n, l[:80]))
            continue
        nst += 1
        sts = list(re.finditer(ST, l))
        if len(sts) != 1:
            fail.append("line %d: %d ST fields in a status line" % (n, len(sts))); continue
        tail = l[sts[0].end():]
        k = tail.find(" fifo_empty_drains=")
        tail = tail if k < 0 else tail[:k]
        if not re.fullmatch(r"(?:%s)*(?:%s)*" % (W1, W2), tail):
            fail.append("line %d: after ST only W1s then W2s may follow: %r" % (n, tail[:80]))
        w1s = re.findall(W1, l)
        missing = [w for w in seen_w1 if w not in w1s]
        if missing:
            fail.append("line %d: a WARNING of an earlier line is missing: %s" % (n, missing[0][:60]))
        for w in w1s:
            if w not in seen_w1:
                seen_w1.append(w)
    summary.append("%s: ON, %d [SMP] line(s) (%s), %d status line(s), %d latched W1%s" %
                   (name, len(core), ",".join(kinds), nst, len(seen_w1), "" if m5 is not None else "; ends before marker 5"))
if not boots:
    fail.append("no banner line")
for f in fail[:20]:
    print("  [FAIL] " + f)
if not fail:
    print("  [PASS] grammar: " + "; ".join(summary))
sys.exit(1 if fail else 0)
PYEOF
