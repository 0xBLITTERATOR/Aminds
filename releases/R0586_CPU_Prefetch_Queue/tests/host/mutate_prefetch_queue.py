#!/usr/bin/env python3
"""
R0586 mutate_prefetch_queue.py - the mutants M1-M18 of specs/spec.md section 8 (R0585's mutate_skip_halt.py shape): each mutant edits a COPY of
src/machine/am_cpu.c (machine tree) or reference/src/machine/am_cpu.c (Reference tree; the same text, check_r0586_twins.sh), compiles that one unit to an
object in the scratch directory and links the tests (test_prefetch_queue.c, and test_pq_sweep.c where the spec names T-P10 or T-P15 as a killer) against it
AHEAD of the library (the library's own am_cpu member is then not pulled in: the mutated object defines every symbol). A mutant is KILLED when, in EVERY tree,
a test reports a failing "*** T-P" assertion; the killing assertions are printed. M0 (no mutation) must pass in both trees.
M1 is split: M1a the flow forms (the static FLOW class) keep the queue, M1b a TAKEN Bcc keeps it. M5 (the rejected overlay alternative, Q cleared when OVL
changes) is written as the CPU can see it: the dispatch discards the queue when the overlay differs from the one the previous dispatch saw.
Usage: mutate_prefetch_queue.py <worktree> <host-build-dir (libaminds_machine.a, libaminds_reference.a)> <scratch-dir> [mutant-id ...]
Nothing in the worktree is written. Gate 3 run; not in ctest.
"""
import os, re, subprocess, sys

WT, BLD, SC = (os.path.abspath(a) for a in sys.argv[1:4])
ONLY = sys.argv[4:]
H = os.path.join(WT, "releases/R0586_CPU_Prefetch_Queue/tests/host")
TESTS = {"q": os.path.join(H, "test_prefetch_queue.c"), "s": os.path.join(H, "test_pq_sweep.c")}
MSRC, RSRC = "src/machine/am_cpu.c", "reference/src/machine/am_cpu.c"

def sh(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True)

FLOW_TAIL = "    } else if (pq_kind == PQ_FLOW) {\n        cpu->pq_valid = 0u;\n"
BCC = ("         * sequential address; the target's words are read on demand at its dispatch. Not taken, the instruction is sequential. */\n"
       "        cpu->pq_valid = 0u;\n")
BEFORE = ("        case PQ_BEFORE:                                    /* [A] and [B] held */\n            nw0 = pq_a;\n            nw1 = pq_b;\n"
          "            nv = pq_snap;\n            break;\n")
AFTER_A = ("        case PQ_AFTER:                                     /* [A] held, [B] read now, after the writes */\n            nw0 = pq_a;\n"
           "            nv = (uint8_t)(pq_snap & AM_CPU_PQ_W0);\n")
HIT = "    pq_hit = (pq_pc0 == pq_p) ? (uint8_t)(pq_v0 & (AM_CPU_PQ_W0 | AM_CPU_PQ_W1)) : 0u;\n"
# [Gate 3's return after the sitting (docs/gate3_record.txt section 30): RESTORE was the four-member restore (pq_pc, pq_w[0], pq_w[1], pq_valid) and EXT16's
#  signature was plain `static inline`; a failed step now restores pq_valid alone (the one member it can have moved) and the funnel is always_inline. M3's
#  anchor reads the W1 bit from cpu. Amended where they live; the mutants mean what they meant.]
RESTORE = ("    if (status != AM_OK) {\n        cpu->pq_valid = pq_v0;\n    } else if")
EXT16 = ("static inline __attribute__((always_inline)) am_status_t ext_read16(const am_cpu_t *cpu, am_memory_t *memory, uint32_t address, uint16_t *out_value)\n{\n"
         "    am_status_t status = am_memory_read16(memory, address, out_value);\n\n"
         "    if (status == AM_OK && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u && address == cpu->pq_pc + 2u) {\n")
EXC = ("     * does not look sequential). */\n    cpu->pq_valid = 0u;\n    return AM_OK;\n")
AE = ("     * the frame's IR field and the faulting refill stay R-AE-IR / R-AE-PREFETCH (out of R0586). */\n    cpu->pq_valid = 0u;\n")
RESET_I = "    timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, &k_timing_reset); /* B15 */\n"
TAIL_STORE = "        cpu->pq_pc = np;\n        cpu->pq_w[0] = nw0;\n        cpu->pq_w[1] = nw1;\n        cpu->pq_valid = nv;\n"
JSRC = "    pq_jsr_commit(cpu, address, pq_held, pq_first);\n"

# id, edits [(old, new, count)], killers the spec names, which tests ("q", "s"), note
MUTANTS = [
    ("M1a", [(FLOW_TAIL, "    } else if (0) {\n        cpu->pq_valid = 0u;\n", 1)], "T-P5", "q", "a flow form (BRA, BSR, DBcc, JMP, RTS, RTR, RTE; the SR forms) takes the sequential tail"),
    ("M1b", [(BCC, "         * sequential address. */\n", 1)], "T-P5", "q", "a TAKEN Bcc keeps the queue (the resolver's invalidation removed)"),
    ("M2", [("            return PQ_FLOW;                                                          /* ORI/ANDI/EORI to CCR and to SR (D2) */\n",
             "            return PQ_PLAIN;\n", 1),
            ("            return PQ_FLOW;                                                          /* MOVE to CCR, MOVE to SR (D2) */\n",
             "            return PQ_PLAIN;\n", 1)], "T-P6", "q", "an SR/CCR change keeps the queue"),
    ("M3", [("if (pq_kind == PQ_PLAIN && np - pq_p == 2u && (cpu->pq_valid & AM_CPU_PQ_W1) != 0u) {", "if (0) {", 1)], "T-P4", "q",
     "the L == 2 propagation removed"),
    ("M4a", [(BEFORE, "        case PQ_BEFORE:\n", 1)], "T-P1 T-P2 T-P3", "q", "the np-before rows treated as np-after ([B] read after the write)"),
    ("M4b", [("        if (pq_kind != PQ_AFTER && pq_peek(memory, pq_p + len + 2u, &pq_b)) {", "        if (pq_peek(memory, pq_p + len + 2u, &pq_b)) {", 1),
             (AFTER_A, "        case PQ_AFTER:\n            nw0 = pq_a;\n            nw1 = pq_b;\n            nv = pq_snap;\n            break;\n            nv = (uint8_t)(pq_snap & AM_CPU_PQ_W0);\n", 1)],
     "T-P3", "q", "the np-after rows treated as np-before ([B] held)"),
    ("M5", [(HIT, HIT + "    { static int last_ovl = -1; if (last_ovl != -1 && memory->overlay != last_ovl) { pq_hit = 0u; } last_ovl = memory->overlay; }\n", 1)],
     "T-P8", "q", "the queue discarded when the overlay changed (the rejected alternative b)"),
    ("M6", [(HIT, "    pq_hit = (uint8_t)(pq_v0 & (AM_CPU_PQ_W0 | AM_CPU_PQ_W1));\n", 1)], "T-P7", "q", "the pq_pc check removed at dispatch"),
    ("M7", [(RESTORE, "    if (status != AM_OK) {\n    } else if", 1)], "T-P9a", "q", "the queue changed by a failed step"),
    ("M8", [(EXT16, EXT16.replace("if (status == AM_OK && (cpu->pq_valid", "if (0 && status == AM_OK && (cpu->pq_valid"), 1)], "T-P1 T-P10", "qs",
     "extension word 1 not taken from the queue (16-bit funnel)"),
    ("M9", [(": PQ_CL(PQ_DUAL, len);", ": PQ_CL(PQ_BEFORE, len);", 1)], "T-P3", "q", "the dual MOVE (W17) treated as np-before"),
    ("M10", [("PQ_CL((opmode == 6u) ? PQ_BETWEEN : PQ_BEFORE, 2u)", "PQ_CL(PQ_BEFORE, 2u)", 1)], "T-P3", "q", "the np-between ADDX/SUBX.L treated as np-before"),
    ("M11", [(BEFORE, "        case PQ_BEFORE:\n            nv = (uint8_t)(pq_peek(memory, np, &nw0) ? AM_CPU_PQ_W0 : 0u);\n"
                      "            nv = (uint8_t)(nv | (pq_peek(memory, np + 2u, &nw1) ? AM_CPU_PQ_W1 : 0u));\n            break;\n", 1)],
     "T-P1 T-P2 T-P3", "q", "the np-before snapshot taken after the write"),
    ("M12", [(EXC, "     * does not look sequential). */\n    return AM_OK;\n", 1)], "T-P6", "q", "an exception, interrupt or trace entry keeps the queue"),
    ("M13", [(RESET_I, "    cpu->pq_valid = 0u;\n" + RESET_I, 1)], "T-P7", "q", "the RESET instruction clears the queue"),
    ("M14", [(AFTER_A, AFTER_A.replace("            nw0 = pq_a;\n            nv = (uint8_t)(pq_snap & AM_CPU_PQ_W0);\n",
                                        "            nv = (uint8_t)(pq_peek(memory, np, &nw0) ? AM_CPU_PQ_W0 : 0u);\n"), 1)],
     "T-P3", "q", "[A] taken AFTER the write on the np-after rows (ratification Q3 (b))"),
    ("M15", [("            return PQ_CL(PQ_AFTER, 4u);                                              /* LINK: W22 */",
              "            return PQ_CL(PQ_AFTER, 6u);                                              /* LINK: W22 */", 1)], "T-P15 T-P3", "qs", "L off by two on one row (LINK)"),
    ("M16", [(AE, "     * the frame's IR field and the faulting refill stay R-AE-IR / R-AE-PREFETCH (out of R0586). */\n", 1)], "T-P9b", "q",
     "the queue kept across an Address Error entry"),
    ("M17", [(TAIL_STORE, "        { uint16_t f; if ((nv & AM_CPU_PQ_W0) != 0u && pq_peek(memory, np, &f) && f == nw0) { nv = (uint8_t)(nv & ~AM_CPU_PQ_W0); }\n"
                          "          if ((nv & AM_CPU_PQ_W1) != 0u && pq_peek(memory, np + 2u, &f) && f == nw1) { nv = (uint8_t)(nv & ~AM_CPU_PQ_W1); } }\n" + TAIL_STORE, 1)],
     "T-P7", "q", "the 'store only if it differs' form (Gate 2 change 1)"),
    ("M18", [(JSRC, "    pq_held = pq_peek(memory, address, &pq_first);\n" + JSRC, 7)], "T-P5j", "q", "JSR's first target word taken AFTER the push (vAmiga's order)"),
]

def apply(src, edits):
    for old, new, n in edits:
        if src.count(old) != n:
            raise SystemExit("mutation anchor found %d times, expected %d: %r" % (src.count(old), n, old[:80]))
        src = src.replace(old, new)
    return src

def build_and_run(tag, tree, text, which):
    d = os.path.join(SC, tag); os.makedirs(d, exist_ok=True)
    c = os.path.join(d, "am_cpu.c"); open(c, "w").write(text)
    ref = (tree == "reference")
    inc = os.path.join(WT, "reference/include" if ref else "include")
    lib = os.path.join(BLD, "libaminds_reference.a" if ref else "libaminds_machine.a")
    o = os.path.join(d, "am_cpu.o")
    r = sh("nice -n 19 gcc -std=c17 -O2 -DNDEBUG -DAM_SIMD_NEON=1 -I %s -c %s -o %s" % (inc, c, o))
    if r.returncode != 0:
        return None, "compile failed: " + r.stderr[-400:]
    fails, last = [], []
    for k in which:
        exe = os.path.join(d, "t" + k)
        r = sh("nice -n 19 gcc -std=gnu17 -O1 %s -I %s %s %s %s -lm -o %s" % ("-DR0586_TREE_REFERENCE" if ref else "", inc, TESTS[k], o, lib, exe))
        if r.returncode != 0:
            return None, "link failed: " + r.stderr[-400:]
        r = sh("timeout 600 " + exe)
        fails += re.findall(r"\[FAIL\] \*\*\* (T-P\w+)", r.stdout)
        tail = r.stdout.strip().splitlines()
        last.append(tail[-1] if tail else "(no output, rc %d)" % r.returncode)
        if r.returncode not in (0, 1):
            fails.append("rc%d" % r.returncode)
    return fails, " | ".join(last)

def main():
    os.makedirs(SC, exist_ok=True)
    src = {"machine": open(os.path.join(WT, MSRC)).read(), "reference": open(os.path.join(WT, RSRC)).read()}
    rc = 0
    if not ONLY or "M0" in ONLY:
        print("M0 (unmutated)")
        for tree in ("machine", "reference"):
            f, last = build_and_run("M0_" + tree, tree, src[tree], "qs")
            good = f == []
            print("  %-9s %s  (%s)" % (tree, "PASS" if good else "FAIL " + str(f), last)); rc |= (not good)
    for mid, edits, named, which, note in MUTANTS:
        if ONLY and mid not in ONLY:
            continue
        res = []
        for tree in ("machine", "reference"):
            f, last = build_and_run(mid + "_" + tree, tree, apply(src[tree], edits), which)
            res.append((tree, f, last))
        killed = all(f is not None and len(f) > 0 for _, f, _ in res)
        print("%-4s %s  (%s; the spec names %s)" % (mid, "KILLED" if killed else "SURVIVED", note, named))
        for tree, f, last in res:
            print("    %-9s failing: %s | %s" % (tree, sorted(set(f)) if f is not None else "-", last))
        rc |= (not killed)
    print("MUTANTS: " + ("ALL KILLED" if rc == 0 else "A MUTANT SURVIVED OR M0 FAILED"))
    return rc

sys.exit(main())
