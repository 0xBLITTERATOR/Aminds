#!/usr/bin/env bash
# R0586 (ADR-0035 Amendment A1, CC-51; specs/reference_correction_plan.md section 1: "the text is the machine's, statement for statement, with NO declared form
# difference"): THE TWIN TEXT (R0585's check_r0585_twins.sh shape). The queue's CPU text is the same in the new machine and the corrected Frozen Reference:
#   - src/machine/am_cpu.c equals reference/src/machine/am_cpu.c byte for byte (the CPU module is one text in both trees, ADR-0065 D1), and
#     include/aminds/am_cpu.h equals reference/include/aminds/am_cpu.h;
#   - in EACH tree the rule's signature lines are present the stated number of times, so a rule removed from both trees together is caught: the three
#     members, the step mark, the class table, the 778 funnelled extension reads (and no inline am_memory_read16/32 left at cpu->pc + 2/4/6, ext_pc or base),
#     STOP's funnelled immediate, the seven JSR commits and their seven peeks, the invalidations (the reset, the two primitives, the taken Bcc, the flow tail);
#   - the barrier hash of the three members is in the machine's line_barrier (src/machine/am_machine.c, group 2) and the Reference has no line_barrier
#     (spec section 3 (5): the hash is a machine-side instrument).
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
for a, b in (("src/machine/am_cpu.c", "reference/src/machine/am_cpu.c"), ("include/aminds/am_cpu.h", "reference/include/aminds/am_cpu.h")):
    if rd(a) == rd(b): ok("%s and %s are the SAME text" % (a, b))
    else: bad("%s and %s DIFFER" % (a, b))
SIG = (
    ("the members", "am_cpu.h", "    uint32_t pq_pc;\n    uint16_t pq_w[2];\n    uint8_t pq_valid;\n} am_cpu_t;", 1),
    ("the step mark", "am_cpu.c", "#define AM_CPU_PQ_STEP  0x80u", 1),
    ("the class table", "am_cpu.c", "static uint8_t g_pq_class[65536];", 1),
    ("the class build", "am_cpu.c", "g_pq_class[row] = (g_dispatch_index[row] != 0u) ? pq_classify((uint16_t)row) : (uint8_t)PQ_PLAIN;", 1),
    ("the funnelled 16-bit extension reads", "am_cpu.c", "ext_read16(cpu, memory, ", 515 + 66 + 18 + 5 + 4),
    ("the funnelled 32-bit extension reads", "am_cpu.c", "ext_read32(cpu, memory, ", 142 + 20 + 6 + 2),
    ("STOP's funnelled immediate", "am_cpu.c", "ext_prefetch_read16(cpu, memory, cpu->pc + 2u, &new_sr)", 1),
    ("no inline read16 at cpu->pc + n", "am_cpu.c", "am_memory_read16(memory, cpu->pc + ", 0),
    ("no inline read32 at cpu->pc + n", "am_cpu.c", "am_memory_read32(memory, cpu->pc + ", 0),
    ("no inline read at ext_pc", "am_cpu.c", "(memory, ext_pc,", 0),
    ("no inline read at base", "am_cpu.c", "am_memory_read16(memory, base,", 0),
    ("the JSR peeks before the push", "am_cpu.c", "    pq_held = pq_peek(memory, address, &pq_first);   /* R0586 (CC-51, the JSR row): before the push */\n    status = data_write32(cpu, memory, new_a7, return_address, &trapped);", 7),
    ("the JSR commits", "am_cpu.c", "    cpu->pc = address;\n    pq_jsr_commit(cpu, address, pq_held, pq_first);", 7),
    ("the invalidations (reset, the two primitives, the taken Bcc, the flow tail)", "am_cpu.c", "pq_valid = 0u;", 5),
    ("the held opcode at dispatch", "am_cpu.c", "    if ((pq_hit & AM_CPU_PQ_W0) != 0u) {\n        opcode = pq_w0;", 1),
    # [R0586's return to Gate 3 (docs/gate3_record.txt section 30): was "(pq_hit & AM_CPU_PQ_W1) != 0u) {" - the tail now reads the W1 bit
    #  and the held word from cpu, which no successful sequential step writes (the same value); amended where it lives.]
    ("the L == 2 propagation", "am_cpu.c", "if (pq_kind == PQ_PLAIN && np - pq_p == 2u && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u) {", 1),
    ("the propagated word", "am_cpu.c", "                nw0 = cpu->pq_w[1];                        /* no extension word consumed: IRC becomes IRD unchanged */", 1),
)
for tree, pre in (("machine", ""), ("reference", "reference/")):
    T = {"am_cpu.c": rd(pre + "src/machine/am_cpu.c"), "am_cpu.h": rd(pre + "include/aminds/am_cpu.h")}
    for label, f, needle, want in SIG:
        n = T[f].count(needle)
        if n == want: ok("%s: %s - %d, as stated" % (tree, label, n))
        else: bad("%s: %s - %d, expected %d" % (tree, label, n, want))
m = rd("src/machine/am_machine.c")
h = "    LH(c->pq_pc); LH(c->pq_w); LH(c->pq_valid);"
if m.count(h) == 1 and m.find(h) > m.find("/* group 2 - the 68000's remaining fields */") > 0 and m.find(h) < m.find("    g[2] = h;"):
    ok("machine: the three members are hashed once, in line_barrier's group 2")
else:
    bad("machine: the members' hash line is not found once inside group 2")
r = rd("reference/src/machine/am_machine.c")
if "line_barrier" not in r and "LH(c->pq_" not in r: ok("reference: no line_barrier and no hash of the members (a machine-side instrument)")
else: bad("reference: a barrier or a hash of the members was found")
print("R0586 TWINS: " + ("FAIL" if fail else "PASS"))
raise SystemExit(fail)
PY
