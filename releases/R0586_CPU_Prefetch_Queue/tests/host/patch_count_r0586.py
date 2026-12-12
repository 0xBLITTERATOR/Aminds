#!/usr/bin/env python3
"""
R0586 Gate 3 - two SCRATCH instruments (R0585's patch_count_r0585.py shape), applied to a SCRATCH copy of the tree, never to the worktree; the exporters they
build are not committed. Usage: patch_count_r0586.py count|absent <scratch-tree-root>

count  (specs/goldens_plan.md section 4; spec section 10): src/machine/am_cpu.c, am_memory.c and am_bus.c of the copy count, for the corrected machine,
       - op_diff:  dispatches whose HELD opcode differs from the word in memory at that moment (the rule changing an executed opcode), with the first field;
       - ext_diff: extension-word-1 reads whose HELD word differs from the word the bus read returned (the rule changing an operand), with the first field;
       - dma_held: storage writes (the DMA path: disk DMA, Blitter; am_memory_storage_write16) that land on a word the queue holds at that moment, first field;
       - vec3, vec4, vec11: exception entries through vectors 3 (address error), 4 (illegal) and 11 (line F), with the first field each;
       and print "PQSTATS ..." to stderr at exit. The field is the bus's fields_closed.
absent (spec section 3 (3), section 9 step 1): THIS release with the rule disabled for the first-difference measurement: the queue is FILLED exactly as in the
       corrected machine (the same members, the same hashed values while the two machines execute the same instructions) but NEVER CONSUMED: the dispatch reads
       the opcode from memory, the extension-word-1 funnel and STOP's immediate return the bus value. (A build whose queue is never filled would differ from the
       corrected machine in the barrier fold from the first barrier, through the hashed members alone, not through the rule: Gate 3 record.)
"""
import os, sys

mode, root = sys.argv[1], sys.argv[2]
cpu = os.path.join(root, "src/machine/am_cpu.c")
mem = os.path.join(root, "src/machine/am_memory.c")
bus = os.path.join(root, "src/machine/am_bus.c")

def edit(path, pairs):
    s = open(path, encoding="utf-8").read()
    for old, new, n in pairs:
        if s.count(old) != n:
            raise SystemExit("%s: anchor found %d times, expected %d: %r" % (path, s.count(old), n, old[:70]))
        s = s.replace(old, new)
    open(path, "w", encoding="utf-8").write(s)

COND = "if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n"
HELDOP = "    if ((pq_hit & AM_CPU_PQ_W0) != 0u) {\n        opcode = pq_w0;\n"

if mode == "absent":
    edit(cpu, [(COND, "if (0 && status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n", 3),
               (HELDOP, "    if (0 && (pq_hit & AM_CPU_PQ_W0) != 0u) {\n        opcode = pq_w0;\n", 1)])
elif mode == "count":
    head = '''#include <stdlib.h>
unsigned long long r586_op_diff, r586_ext_diff, r586_dma_held, r586_vec[256];
long r586_first_op = -1, r586_first_ext = -1, r586_first_dma = -1, r586_first_vec[256];
unsigned long r586_field;
const am_cpu_t *r586_cpu;
static int r586_armed;
static void r586_report(void)
{
    fprintf(stderr, "PQSTATS op_diff %llu first %ld ext_diff %llu first %ld dma_held %llu first %ld vec3 %llu first %ld vec4 %llu first %ld vec11 %llu first %ld\\n",
            r586_op_diff, r586_first_op, r586_ext_diff, r586_first_ext, r586_dma_held, r586_first_dma,
            r586_vec[3], r586_vec[3] ? r586_first_vec[3] : -1L, r586_vec[4], r586_vec[4] ? r586_first_vec[4] : -1L, r586_vec[11], r586_vec[11] ? r586_first_vec[11] : -1L);
}
'''
    ext16 = ("    if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n        *out_value = cpu->pq_w[1];\n")
    ext16n = ("    if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n"
              "        if (*out_value != cpu->pq_w[1]) { if (r586_ext_diff++ == 0u) { r586_first_ext = (long)r586_field; } }\n        *out_value = cpu->pq_w[1];\n")
    ext32 = ("    if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n        *out_value = ((uint32_t)cpu->pq_w[1] << 16)")
    ext32n = ("    if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n"
              "        if ((uint16_t)(*out_value >> 16) != cpu->pq_w[1]) { if (r586_ext_diff++ == 0u) { r586_first_ext = (long)r586_field; } }\n"
              "        *out_value = ((uint32_t)cpu->pq_w[1] << 16)")
    edit(cpu, [('#include "aminds/am_cpu.h"\n', '#include "aminds/am_cpu.h"\n#include <stdio.h>\n' + head, 1),
               (ext16, ext16n, 2), (ext32, ext32n, 1),
               (HELDOP, "    r586_cpu = cpu;\n    if (!r586_armed) { r586_armed = 1; (void)atexit(r586_report); }\n"
                        "    if ((pq_hit & AM_CPU_PQ_W0) != 0u) {\n"
                        "        { uint16_t f = 0u; if (am_memory_prefetch_read16(memory, cpu->pc, &f) == AM_OK && f != pq_w0) { if (r586_op_diff++ == 0u) { r586_first_op = (long)r586_field; } } }\n"
                        "        opcode = pq_w0;\n", 1),
               ("    vector_address = (uint32_t)vector_number * 4u;\n",
                "    if (r586_vec[vector_number]++ == 0u) { r586_first_vec[vector_number] = (long)r586_field; }\n    vector_address = (uint32_t)vector_number * 4u;\n", 1),
               ("    status = am_memory_read32(memory, 3u * 4u, &handler_address); /* vector 3: Address Error, always fixed */\n",
                "    if (r586_vec[3]++ == 0u) { r586_first_vec[3] = (long)r586_field; }\n    status = am_memory_read32(memory, 3u * 4u, &handler_address); /* vector 3: Address Error, always fixed */\n", 1)])
    edit(mem, [("am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,\n                                       uint16_t value)\n{\n    resolved_t r;\n",
                "#include \"aminds/am_cpu.h\"\nextern const am_cpu_t *r586_cpu; extern unsigned long long r586_dma_held; extern long r586_first_dma; extern unsigned long r586_field;\n"
                "am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,\n                                       uint16_t value)\n{\n    resolved_t r;\n"
                "    if (r586_cpu != NULL && (r586_cpu->pq_valid & 3u) != 0u) {\n"
                "        uint32_t m = address & 0x00FFFFFEu, q = r586_cpu->pq_pc & 0x00FFFFFEu;\n"
                "        if (m < 0x200000u && q < 0x200000u) { m &= 0x7FFFFu; q &= 0x7FFFFu; }\n"
                "        if (((r586_cpu->pq_valid & 1u) && m == q) || ((r586_cpu->pq_valid & 2u) && m == ((q + 2u) & 0x00FFFFFEu))) { if (r586_dma_held++ == 0u) { r586_first_dma = (long)r586_field; } }\n"
                "    }\n", 1)])
    edit(bus, [("            bus->fields_closed++;\n", "            bus->fields_closed++;\n            { extern unsigned long r586_field; r586_field = (unsigned long)bus->fields_closed; }\n", 1)])
else:
    raise SystemExit("mode: count | absent")
print("patched (%s): %s" % (mode, root))
