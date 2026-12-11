#!/usr/bin/env python3
"""
R0585 mutate_skip_halt.py - the mutants M1-M10 of specs/spec.md section 4 (R0565's mutate_games.py and R0584's mutate_camp.py shape, lighter): each mutant edits
a COPY of src/machine/am_chipset.c (machine tree) or reference/src/machine/am_chipset.c (Reference tree), compiles that one unit to an object in the scratch
directory and links the test (test_copper_skip_halt.c) against it AHEAD of the library (the library's own am_chipset member is then not pulled in: the
mutated object defines every symbol). A mutant is KILLED when the test reports a failing "*** T-S" assertion for every tree it was applied to; the killing
assertions are recorded. M0 (no mutation) must pass. M10 (the Reference's hunk reverted) is killed by the Reference-tree test (T-S12's twin runs) and by
check_r0585_twins.sh run on a scratch copy; M11 (the rule removed from BOTH trees) is killed by the twin check's signature count alone and by both tests.
Usage: mutate_skip_halt.py <worktree> <host-build-dir (libaminds_machine.a, libaminds_reference.a)> <scratch-dir> [mutant-id ...]
Nothing in the worktree is written. Gate 3 run; not in ctest.
"""
import os, re, shutil, subprocess, sys

WT, BLD, SC = (os.path.abspath(a) for a in sys.argv[1:4])
ONLY = sys.argv[4:]
TEST = os.path.join(WT, "releases/R0585_Copper_Skip_Halt/tests/host/test_copper_skip_halt.c")
TWINS = os.path.join(WT, "releases/R0585_Copper_Skip_Halt/tests/host/check_r0585_twins.sh")
MSRC, RSRC = "src/machine/am_chipset.c", "reference/src/machine/am_chipset.c"

def sh(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True)

CALL = "cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))"
READ = "(void)am_memory_storage_read16(storage, chipset->cop_pc, &next);"
GUARD = "            if (storage == NULL || (next & 0x0001u) != 0u\n                    || " + CALL + ") {\n"
ADV = "                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n            }\n"
ORIG_BLOCK = ("            chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n")

# id, edits [(old, new)], trees ("machine" | "reference" | "both"), killers the spec names, note
MUTANTS = [
    ("M1", [(CALL, "!" + CALL)], "both", "T-S1 T-S3", "the refusal negated"),
    ("M2", [(GUARD, "            if (1) {\n")], "both", "T-S1", "the PC always advanced (the rule absent in effect)"),
    ("M3", [(GUARD, "            if (0) {\n")], "both", "T-S3", "the PC never advanced: an allowed MOVE would be executed"),
    ("M4", [(READ, "(void)am_memory_storage_read16(storage, chipset->cop_pc + 2u, &next);")], "both", "T-S1 T-S8", "the word peeked is IR2, not IR1"),
    ("M5", [(CALL, "cop_move_allowed(chipset, next)")], "both", "T-S1b", "the 0x1FE mask dropped (a MOVE word's bits 15-9 are not the register field)"),
    ("M6", [(CALL, "(!(((uint16_t)(next & 0x01FEu)) >= 0x01C0u))")], "both", "T-S1 T-S7", "cop_move_allowed replaced by the scratch's range $1C0-$1FC"),
    ("M7", [(ADV, "                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n            } else {\n"
                  "                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n"
                  "                chipset->cop_state = (uint8_t)AM_CHIPSET_COP_HALTED;\n                return;\n            }\n")], "both", "T-S2",
     "the halt set inside SKIP_CMP: no slots spent (the research's scratch form), 4 CCK early"),
    ("M8", [("            if (storage == NULL || (next & 0x0001u) != 0u\n                    || ", "            if (storage == NULL\n                    || ")], "both", "T-S8", "the bit-0 test dropped"),
    ("M9", [(ADV, "                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n            }\n        } else {\n"
                  "            chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;\n")], "both", "T-S5",
     "the PC advance outside the condition test: a SKIP NOT taken steps over the MOVE too"),
]

def block_revert(src):
    """M10 / M11: the rule's block turned back into the base's single statement."""
    a = src.index("            /* R0585 (ADR-0027 A2, CC-50)")
    b = src.index("        }\n        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;\n        return;\n    }\n", a)
    return src[:a] + ORIG_BLOCK + src[b:]

def apply(src, edits):
    for old, new in edits:
        if src.count(old) != 1:
            raise SystemExit("mutation anchor not found exactly once: " + old[:70])
        src = src.replace(old, new)
    return src

def build_and_run(tag, tree, text):
    d = os.path.join(SC, tag); os.makedirs(d, exist_ok=True)
    c = os.path.join(d, "am_chipset.c"); open(c, "w").write(text)
    ref = (tree == "reference")
    inc = os.path.join(WT, "reference/include" if ref else "include")
    lib = os.path.join(BLD, "libaminds_reference.a" if ref else "libaminds_machine.a")
    o = os.path.join(d, "am_chipset.o"); exe = os.path.join(d, "t")
    r = sh("nice -n 19 gcc -std=c17 -O2 -DAM_SIMD_NEON=1 -I %s -c %s -o %s" % (inc, c, o))
    if r.returncode != 0:
        return None, "compile failed: " + r.stderr[-300:]
    r = sh("nice -n 19 gcc -std=gnu17 -O1 %s -I %s %s %s %s -lm -o %s" % ("-DR0585_TREE_REFERENCE" if ref else "", inc, TEST, o, lib, exe))
    if r.returncode != 0:
        return None, "link failed: " + r.stderr[-300:]
    r = sh(exe)
    fails = re.findall(r"\[FAIL\] \*\*\* (T-S\w+)", r.stdout)
    return fails, r.stdout.strip().splitlines()[-1]

def main():
    os.makedirs(SC, exist_ok=True)
    msrc = open(os.path.join(WT, MSRC)).read(); rsrc = open(os.path.join(WT, RSRC)).read()
    rc = 0
    print("M0 (unmutated)")
    for tree, src in (("machine", msrc), ("reference", rsrc)):
        f, last = build_and_run("M0_" + tree, tree, src)
        ok = f == []
        print("  %-9s %s  (%s)" % (tree, "PASS" if ok else "FAIL " + str(f), last)); rc |= (not ok)
    for mid, edits, trees, named, note in MUTANTS:
        if ONLY and mid not in ONLY: continue
        res = []
        for tree, src in (("machine", msrc), ("reference", rsrc)):
            f, last = build_and_run(mid + "_" + tree, tree, apply(src, edits))
            res.append((tree, f, last))
        killed = all(f for _, f, _ in res if f is not None) and all(f is not None for _, f, _ in res)
        print("%s  %s  (%s; the spec names %s)" % (mid, "KILLED" if killed else "SURVIVED", note, named))
        for tree, f, last in res:
            print("    %-9s failing: %s | %s" % (tree, sorted(set(f)) if f is not None else "-", last))
        rc |= (not killed)
    # M10: the Reference's hunk reverted (machine keeps the rule)
    if not ONLY or "M10" in ONLY:
        f, last = build_and_run("M10_reference", "reference", block_revert(rsrc))
        d = os.path.join(SC, "M10_twins"); shutil.rmtree(d, ignore_errors=True)
        for rel, txt in ((MSRC, msrc), (RSRC, block_revert(rsrc))):
            os.makedirs(os.path.dirname(os.path.join(d, rel)), exist_ok=True); open(os.path.join(d, rel), "w").write(txt)
        th = os.path.join(d, "releases/R0585_Copper_Skip_Halt/tests/host"); os.makedirs(th); shutil.copy(TWINS, th)
        t = sh("bash %s/check_r0585_twins.sh" % th)
        k1 = bool(f); k2 = t.returncode != 0
        print("M10  %s  (the Reference's hunk reverted; the spec names T-S12 and the twin check)" % ("KILLED" if k1 and k2 else "SURVIVED"))
        print("    reference test failing: %s | %s\n    twin check: %s" % (sorted(set(f or [])), last, "FAILS (kills)" if k2 else "passes"))
        rc |= (not (k1 and k2))
    # M11: the rule removed from BOTH trees: the twin check's signature count alone
    if not ONLY or "M11" in ONLY:
        d = os.path.join(SC, "M11_twins"); shutil.rmtree(d, ignore_errors=True)
        for rel, txt in ((MSRC, block_revert(msrc)), (RSRC, block_revert(rsrc))):
            os.makedirs(os.path.dirname(os.path.join(d, rel)), exist_ok=True); open(os.path.join(d, rel), "w").write(txt)
        th = os.path.join(d, "releases/R0585_Copper_Skip_Halt/tests/host"); os.makedirs(th); shutil.copy(TWINS, th)
        t = sh("bash %s/check_r0585_twins.sh" % th)
        print("M11  %s  (the rule removed from both trees: the twin check's signature count)" % ("KILLED" if t.returncode != 0 else "SURVIVED"))
        rc |= (t.returncode == 0)
    print("MUTANTS: " + ("ALL KILLED" if rc == 0 else "A MUTANT SURVIVED OR M0 FAILED"))
    return rc

sys.exit(main())
