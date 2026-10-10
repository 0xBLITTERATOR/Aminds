#!/usr/bin/env bash
# R0539 (specs/smp_flip.md 3.3; ADR-0078 D4.7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE CAPTURE-GRAMMAR CHECK of the flip.
# R0535's checker (releases/R0535_Secondary_Release/tests/host/check_log_grammar.sh) is NOT edited: this one re-implements its rules (G1-G5,
# ST, W1, W2, per boot, the boot starting at the banner "=== Aminds IMAGE: <name> [<config>] ===") and adds G6 and the class of the boot, read
# from the banner's config:
#   default   the config holds smp=on and none of smp-fault-test=on, smp-bar=on, line-profile=on
#   research  smp=on and one of them
#   off       no smp=on
# Between marker 4 ("[BOOT] 4 ") and marker 5 ("[BOOT] 5 "):
#   default   either exactly one G6 and no G1/G2/G3, or exactly the core lines 1, 2, 3 in order (or one G4); a G6 together with a core line fails
#   research  R0535's rule (the three core lines in order, or one G4); a G6 fails
#   off       no "[SMP] " line, no " smp=" field, no "WARNING smp:"
# G6 (3.2): ^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$
# The grammar checks shape only; the relation between G6 and the status lines (smp=3/3 throughout) is the sitting's V2 (flip_sitting_rule.py).
# A capture that ends before marker 5 passes if every line it has is in the grammar and in order; the verdict says so.
#
# Usage: bash check_flip_grammar.sh <capture-file>      exit 0 pass, 1 grammar failure, 2 usage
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
 "G6": r"^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$",
}
ST = r" smp=[0-3]/3 wk=(?:[0-9]+|-)/(?:[0-9]+|-)/(?:[0-9]+|-)"
W1 = r" WARNING smp: core [123] fault esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} el=[0-9]+ vec=[0-9]+ benchmark=void"
W2 = r" WARNING smp: core [123] stack canary overwritten benchmark=void"
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
RESEARCH = ("smp-fault-test=on", "smp-bar=on", "line-profile=on")

raw = open(sys.argv[1], "rb").read().decode("utf-8", errors="replace")
lines = [l.rstrip("\r") for l in raw.split("\n")]
fail = []
boots = []                                           # [(name, class, [(lineno, text)])]
cur = None
for n, l in enumerate(lines, 1):
    m = BANNER.match(l)
    if m:
        toks = m.group(2).split()
        cls = "off" if "smp=on" not in toks else ("research" if any(t in toks for t in RESEARCH) else "default")
        cur = (m.group(1), cls, [])
        boots.append(cur)
        continue
    if cur is None:
        if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
            fail.append("line %d: SMP output before any banner: %s" % (n, l[:80]))
        continue
    cur[2].append((n, l))
summary = []
for name, cls, body in boots:
    if cls == "off":
        for n, l in body:
            if l.startswith("[SMP] ") or " smp=" in l or "WARNING smp:" in l:
                fail.append("line %d: SMP output in an OFF boot (%s): %s" % (n, name, l[:80]))
        summary.append("%s: OFF, no SMP output" % name)
        continue
    m4 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 4 ")), None)
    m5 = next((i for i, (n, l) in enumerate(body) if l.startswith("[BOOT] 5 ")), None)
    core, g6 = [], []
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
        (g6 if kind == "G6" else core).append((n, kind, l))
    kinds = [k for _, k, _ in core]
    order = [re.match(r"^\[SMP\] core ([123]):", l).group(1) if k != "G4" else "G4" for _, k, l in core]
    if cls == "research":
        if g6:
            fail.append("%s: a G6 line in a research boot (line %d)" % (name, g6[0][0]))
    else:
        if len(g6) > 1:
            fail.append("%s: %d G6 lines (exactly one, or none)" % (name, len(g6)))
        if g6 and core:
            fail.append("%s: a G6 line together with %d core line(s) (G6 or the core lines, never both)" % (name, len(core)))
    if not (cls == "default" and g6):
        if kinds == ["G4"]:
            pass
        elif m5 is not None and order != ["1", "2", "3"]:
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
    summary.append("%s: %s, %s, %d status line(s), %d latched W1%s" %
                   (name, cls.upper(), ("1 G6" if g6 else "%d [SMP] line(s) (%s)" % (len(core), ",".join(kinds))), nst, len(seen_w1),
                    "" if m5 is not None else "; ends before marker 5"))
if not boots:
    fail.append("no banner line")
for f in fail[:20]:
    print("  [FAIL] " + f)
if not fail:
    print("  [PASS] grammar: " + "; ".join(summary))
sys.exit(1 if fail else 0)
PYEOF
