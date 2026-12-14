#!/usr/bin/env bash
# R0591 (ADR-0016 Amendment A3, CC-52; spec section 6 item 5): THE TWIN TEXT. The rule is the same two code lines in the machine (src/machine/am_memory.c) and the corrected Frozen
# Reference (reference/src/machine/am_memory.c), statement for statement (R0563's check_ipl_text.sh, R0584's and R0585's twin checks' shape): the table row of the register bank and
# the decode gate of custom_reg_for_cycle are extracted from both trees and must be equal CODE (the machine's long annotations around the lines are comments and the declared form
# difference; the row's own bracketed comment and the gate's trailing comment are the same text in both and are held equal too). Each line is asserted present EXACTLY ONCE in each
# tree (so a rule removed from both would be caught), the old forms ($DFF000 row start, the $FFFE00 gate) are asserted ABSENT from both, and the gate's second line (the decode of
# masked AND $1FE) is unchanged and present once.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
python3 -I - <<'PY'
fail = 0
def rd(p): return open(p, encoding="utf-8").read()
def ok(m): print("  [PASS] " + m)
def bad(m):
    global fail
    print("  [FAIL] " + m); fail = 1
T = {"machine": rd("src/machine/am_memory.c"), "reference": rd("reference/src/machine/am_memory.c")}
ROW = "    { 0xDF0000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },"
GATE = "    if ((masked & 0x00FF0000u) != 0x00DF0000u) {"
DEC = "    (void)am_chipset_custom_decode((uint16_t)(masked & 0x000001FEu), &reg, &cls);"
OLD = (("the old table row", "    { 0xDFF000u, 0xDFFFFFu,"), ("the old gate", "(masked & 0x00FFFE00u) != 0x00DFF000u"))
lines = {}
for k, s in T.items():
    for label, needle in (("the table row $DF0000-$DFFFFF ARBITRATED", ROW), ("the decode gate A23-A16 == $DF", GATE), ("the register decode of masked AND $1FE", DEC)):
        n = s.count(needle)
        if n == 1: ok("%s: %s is present exactly once" % (k, label))
        else: bad("%s: %s is present %d times (expected 1)" % (k, label, n))
    for label, needle in OLD:
        n = s.count(needle)
        if n == 0: ok("%s: %s is gone" % (k, label))
        else: bad("%s: %s is still present %d times" % (k, label, n))
    r = [l for l in s.split("\n") if l.startswith(ROW)]
    g = [l for l in s.split("\n") if l.startswith(GATE)]
    lines[k] = (r[0] if len(r) == 1 else None, g[0] if len(g) == 1 else None)
if lines["machine"][0] is not None and lines["machine"][0] == lines["reference"][0]: ok("the table row is the SAME line in both trees, its bracketed comment included")
else: bad("the table row differs between the trees (or is missing)")
if lines["machine"][1] is not None and lines["machine"][1] == lines["reference"][1]: ok("the decode gate is the SAME line in both trees, its comment included")
else: bad("the decode gate differs between the trees (or is missing)")
# the gate sits directly after the chipset == NULL early-out and before the decode, in both trees
for k, s in T.items():
    a = s.find("    if (memory->chipset == NULL) {\n        return 0;\n    }\n" + GATE)
    b = s.find(DEC)
    if a >= 0 and b > a: ok("%s: the gate follows the no-chipset early-out and precedes the register decode" % k)
    else: bad("%s: the gate is not between the no-chipset early-out and the register decode" % k)
print("R0591 TWINS: " + ("FAIL" if fail else "PASS"))
raise SystemExit(fail)
PY
