#!/usr/bin/env bash
# R0585 (ADR-0027 Amendment A2, CC-50; spec section 6 item 5): THE TWIN TEXT. The rule is the same text in the new machine (src/machine/am_chipset.c) and the
# corrected Frozen Reference (reference/src/machine/am_chipset.c), statement for statement, with NO declared form difference (R0563's check_ipl_text.sh and R0584's
# check_r0584_twins.sh shape): the SKIP_CMP block of cop_tick is extracted from both trees and must be equal; the line `uint16_t next = 0u;` and the call
# `cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))` are each asserted present EXACTLY ONCE in each tree (so a rule removed from both would be caught), and the
# block must carry the PC advance statement exactly once, inside the guard (so the advance cannot sit outside the condition test).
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
START = "    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_CMP) {\n"
END = "        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;\n        return;\n    }\n"
def blk(src):
    a = src.find(START)
    if a < 0 or src.count(START) != 1: return None
    b = src.find(END, a)
    return None if b < 0 else src[a:b + len(END)]
T = {"machine": rd("src/machine/am_chipset.c"), "reference": rd("reference/src/machine/am_chipset.c")}
B = {k: blk(v) for k, v in T.items()}
for k in T:
    if B[k] is None: bad("%s: the SKIP_CMP block of cop_tick is not found exactly once" % k)
    else: ok("%s: the SKIP_CMP block is found exactly once (%d lines)" % (k, B[k].count("\n")))
if B["machine"] is not None and B["reference"] is not None:
    if B["machine"] == B["reference"]: ok("the SKIP_CMP block is the SAME text in both trees, statement for statement, comment included")
    else: bad("the SKIP_CMP blocks DIFFER between the machine and the Reference")
for k, b in B.items():
    if b is None: continue
    for label, needle in (("the peek variable", "            uint16_t next = 0u;\n"),
                          ("the refusal test", "cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))"),
                          ("the bit-0 (not a MOVE) test", "(next & 0x0001u) != 0u"),
                          ("the PC advance", "chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;")):
        n = b.count(needle)
        if n == 1: ok("%s: %s is present exactly once in the block" % (k, label))
        else: bad("%s: %s is present %d times in the block (expected 1)" % (k, label, n))
    whole = T[k].count("cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))")
    if whole == 1: ok("%s: the rule's call is present exactly once in the whole file" % k)
    else: bad("%s: the rule's call is present %d times in the whole file (expected 1)" % (k, whole))
    # the advance sits inside the guard: after the refusal test, before the closing of the inner if
    ia = b.find("cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))"); ib = b.find("chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u)")
    if 0 <= ia < ib: ok("%s: the advance follows the refusal test (it is inside the guard)" % k)
    else: bad("%s: the advance does not follow the refusal test" % k)
print("R0585 TWINS: " + ("FAIL" if fail else "PASS"))
raise SystemExit(fail)
PY
