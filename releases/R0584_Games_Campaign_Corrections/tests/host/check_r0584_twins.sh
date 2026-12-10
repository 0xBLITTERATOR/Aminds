#!/usr/bin/env bash
# R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4; Gate 2): THE TWIN TEXTS. The three corrections are the same text in both trees - the new machine
# (src/, include/) and the corrected Frozen Reference (reference/src, reference/include) - statement for statement (R0565's check_r0565_twins.sh shape):
#   A  the motor latch statement in am_drive_pins_event, and the C-DM11' comment paragraph above it (equal);
#   B  cia_fold, resolve_fold and resolve_cycle (equal; Gate 3 record 11b: resolve_cycle's table loop is the base's own text, the fold is out of line in resolve_fold), the early-out line of cia_for_cycle (present EXACTLY ONCE per tree, equal but for the one
#      declared substitution `return -1;` (machine, int result) / `return NULL;` (Reference, pointer result)), the fold call after it (once per tree);
#   C  the Reference's am_pointing_model.c carries R0578's AM_CORES_USB_PAD2 blocks - the same text, in the same order, as the machine's file minus its
#      one extra block (R0521's hash function, the last block, which is NOT carried) - and am_pointing_model.h's constants and members equal.
# Each rule also asserts its signature present (a rule both trees lack would otherwise compare equal).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
python3 -I - <<'PY'
import re, sys
fail = 0
def rd(p): return open(p, encoding="utf-8").read()
def ok(m): print("  [PASS] " + m)
def bad(m):
    global fail
    print("  [FAIL] " + m); fail = 1
def func(src, name):
    m = re.search(r"^[a-z][^\n;]*\b" + re.escape(name) + r"\([^;{]*\)\s*\{", src, re.M)
    if not m: return None
    i = m.start(); depth = 0; j = src.index("{", m.start())
    while j < len(src):
        c = src[j]
        if c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0: return src[i:j + 1]
        j += 1
    return None
def block(src, start, end):
    a = src.find(start)
    if a < 0: return None
    b = src.find(end, a)
    return None if b < 0 else src[a:b + len(end)]
N, R = "", "reference/"
def both(label, getter, sig):
    a = getter(N); b = getter(R)
    if a is None or b is None:
        bad(f"{label}: not found in {'the new machine' if a is None else 'the Reference'}"); return
    if sig not in a:
        bad(f"{label}: the signature {sig!r} is missing"); return
    if a == b: ok(f"{label}: equal in both trees ({len(a.splitlines())} lines), signature present")
    else: bad(f"{label}: the two trees DIFFER")
# A
LATCH = "drive->motor = (uint8_t)((((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u)) ? 1u : 0u);"
both("A the latch statement", lambda t: block(rd(t + "src/machine/am_drive.c"), "drive->motor = (uint8_t)((((pins", "? 1u : 0u);"), LATCH)
for t in (N, R):
    if rd(t + "src/machine/am_drive.c").count(LATCH) != 1: bad(f"A the OR statement is not present exactly once in {t or 'the new machine'}am_drive.c")
    else: ok(f"A the OR statement occurs exactly once in {t or 'the new machine'}am_drive.c")
both("A the C-DM11' paragraph", lambda t: block(rd(t + "src/machine/am_drive.c"), "[R0584 (ADR-0061 Amendment A4,", "second reading, of the stored level it had at the previous event (A4.3 (b)).]"), "C-DM11'")
# B
both("B cia_fold", lambda t: block(rd(t + "src/machine/am_memory.c"), "static uint32_t cia_fold(", "    return masked;\n}"), "if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }")
both("B resolve_fold", lambda t: func(rd(t + "src/machine/am_memory.c"), "resolve_fold"), "r.offset = folded - k_window_table[i].base;")
both("B resolve_cycle", lambda t: func(rd(t + "src/machine/am_memory.c"), "resolve_cycle"), "return resolve_fold(masked);")
both("B the CIA-window row's annotation", lambda t: block(rd(t + "src/machine/am_memory.c"), "{ 0xBFD000u, 0xBFDFFFu,", "R0584 (ADR-0016 A2): the two CIA windows REPEAT"), "[R0584")
EARLY = "if ((masked & 0x00E00000u) != 0x00A00000u) { return %s; }"
for t, ret, nm in ((N, "-1", "the new machine"), (R, "NULL", "the Reference")):
    s = rd(t + "src/machine/am_memory.c")
    line = EARLY % ret
    c = s.count(line)
    if c == 1: ok(f"B the early-out line occurs exactly once in {nm} ({ret})")
    else: bad(f"B the early-out line (return {ret}) occurs {c} times in {nm}, not once")
    if s.count("masked = cia_fold(masked);") == 1: ok(f"B the fold call in cia_for_cycle occurs exactly once in {nm}")
    else: bad(f"B 'masked = cia_fold(masked);' does not occur exactly once in {nm}")
    f = func(s, "cia_for_cycle")
    if f and f.find(line) >= 0 and f.find(line) < f.find("masked = cia_fold(masked);") < f.find("0x00BFE000u"): ok(f"B in {nm}: the early-out precedes the fold, the fold precedes the two window compares")
    else: bad(f"B in {nm}: the early-out / fold / window-compare order is wrong")
# C
def pad2(src):
    out = []; i = 0
    while True:
        a = src.find("#ifdef AM_CORES_USB_PAD2", i)
        if a < 0: return out
        b = src.find("#endif", a); out.append(src[a:b + 6]); i = b + 6
mc, rc = pad2(rd("src/machine/am_pointing_model.c")), pad2(rd("reference/src/machine/am_pointing_model.c"))
if len(rc) == 6 and len(mc) == 7 and rc == mc[:6]:
    ok("C the Reference's am_pointing_model.c carries the machine's first six AM_CORES_USB_PAD2 blocks, in order, equal (the machine's seventh, R0521's hash, is not carried)")
else: bad(f"C the PAD2 blocks differ ({len(rc)} in the Reference, {len(mc)} in the machine)")
if "R0521" in rd("reference/src/machine/am_pointing_model.c") or "am_pointing_hash" in rd("reference/src/machine/am_pointing_model.c"):
    bad("C the Reference's pointing model carries R0521's hash")
else: ok("C the Reference's pointing model does not carry R0521's hash")
mh, rh = pad2(rd("include/aminds/am_pointing_model.h")), pad2(rd("reference/include/aminds/am_pointing_model.h"))
if mh and rh and mh[0] == rh[0] and "AM_PTR_P2_OWNED" in rh[0] and len(rh) == len(mh) == 2: ok("C am_pointing_model.h: the constants block and the member block are equal in both trees")
else:
    # the member block of the machine header may sit at a different line; compare as sets of text
    if mh and set(rh) == set(mh) and "AM_PTR_P2_OWNED" in rh[0]: ok("C am_pointing_model.h: the PAD2 blocks are equal in both trees")
    else: bad("C am_pointing_model.h: the PAD2 blocks differ")
print("check_r0584_twins: " + ("PASS" if fail == 0 else "FAIL"))
sys.exit(fail)
PY
