#!/usr/bin/env python3
"""
R0451 Gate 4 - mutation runs against the acceptance tests of ADR-0024 A1.

Each mutant is ONE deliberate defect in the shipped implementation. For
each, the machine library (src/machine/*.c, as CMakeLists' aminds_machine
lists them) and the three suites A1 touches are rebuilt from a scratch copy
and run; a mutant is KILLED when at least one check fails. The repository is
never modified: src/machine, include and the three test files are copied
into a temporary directory, one mutant at a time.

The brief's own requirement is M1 ("removing the acknowledge call makes the
new tests and the revised suite fail"); the others probe that each property
A1 specifies is pinned by at least one check.

Usage:  python3 mutate_iack_code.py <repo-root> [<scratch-dir>]
Exit 0 iff every mutant was killed and the unmutated control passed.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else ".")
SCRATCH = sys.argv[2] if len(sys.argv) > 2 else None

LIB = ["am_cpu.c", "am_memory.c", "am_timing.c", "am_chipset.c", "am_cia.c",
       "am_kbd_model.c", "am_bus.c", "am_machine.c"]
SUITES = ["test_iack_esync", "test_machine_boundary_poll", "test_cpu_timing_exposure"]
MEMFAULT = {"test_cpu_timing_exposure"}

IACK_CALL = "    status = am_memory_iack_cycle(memory, interrupt_level);\n"
IACK_BLOCK = (IACK_CALL +
              "    if (status != AM_OK) {\n"
              "        *out_taken = 0;\n"
              "        return status; /* NO mask update, NO publication: the entry did not even begin */\n"
              "    }\n")
RAISE_OK = ("    status = am_cpu_raise_exception(cpu, memory, vector_number);\n"
            "    if (status != AM_OK) {\n"
            "        *out_taken = 0;\n"
            "        return status; /* NO mask update: entry did not complete */\n"
            "    }\n")
PUBLISH = ("    timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT,\n"
           "                        &k_timing_interrupt_autovector_x_c7);\n")
IACK_BODY_CALL = ("    return bus_cycle(memory, 0x00FFFFF0u | ((uint32_t)level << 1), 0,\n"
                  "                     AM_BUS_WIDTH_WORD, AM_BUS_ACCESS_ESYNC);\n")
LEVEL_CHECK = "    if (level < 1u || level > 7u) {\n        return AM_ERROR_INVALID_ARGUMENT;\n    }\n"
INIT_CHECK = "    if (!memory->initialized) {\n        return AM_ERROR_NOT_INITIALIZED;\n    }\n"

MUTANTS = [
    ("M1 the acknowledge call removed (the brief's own mutation)",
     "am_cpu.c", IACK_BLOCK, ""),
    ("M2 the acknowledge's status ignored",
     "am_cpu.c", IACK_BLOCK, "    (void)am_memory_iack_cycle(memory, interrupt_level);\n"),
    ("M3 placement moved after the whole frame (not C-IA1's P0)",
     "am_cpu.c", IACK_BLOCK + "\n", None),          # special-cased below
    ("M4 the Interrupt cell published CONVENTION again",
     "am_cpu.c", PUBLISH, PUBLISH.replace("KIND_EXACT", "KIND_CONVENTION")),
    ("M5 the acknowledge issued UNCONDITIONED (the map's ROM class)",
     "am_memory.c", IACK_BODY_CALL, IACK_BODY_CALL.replace("ACCESS_ESYNC", "ACCESS_UNCONDITIONED")),
    ("M6 the acknowledge issued ARBITRATED (contends for a slot)",
     "am_memory.c", IACK_BODY_CALL, IACK_BODY_CALL.replace("ACCESS_ESYNC", "ACCESS_ARBITRATED")),
    ("M7 the level missing from A3-A1",
     "am_memory.c", IACK_BODY_CALL, IACK_BODY_CALL.replace(" | ((uint32_t)level << 1)", "")),
    ("M8 a level outside 1..7 masked instead of rejected",
     "am_memory.c", LEVEL_CHECK, "    level = (uint8_t)(level & 7u);\n"),
    ("M9 validation order: the level checked before initialization",
     "am_memory.c", INIT_CHECK + LEVEL_CHECK, LEVEL_CHECK + INIT_CHECK),
    ("M10 the acknowledge issued as a WRITE cycle",
     "am_memory.c", IACK_BODY_CALL, IACK_BODY_CALL.replace("level << 1), 0,", "level << 1), 1,")),
]


def run(cmd, cwd):
    return subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          universal_newlines=True)


def build_and_run(tree):
    objs = []
    for c in LIB:
        o = os.path.join(tree, c + ".o")
        r = run(["cc", "-std=c99", "-O1", "-Wall", "-Wextra", "-I", "include", "-c",
                 os.path.join("src", "machine", c), "-o", o], tree)
        if r.returncode != 0:
            return None, "library does not compile:\n" + r.stdout[-2000:]
        objs.append(o)
    results = {}
    for s in SUITES:
        exe = os.path.join(tree, s)
        extra = []
        if s in MEMFAULT:  # CMakeLists' MEMFAULT_SUITES: the --wrap harness
            extra = [os.path.join("tests", "machine", "memfault.c")] + \
                ["-Wl,--wrap=am_memory_%s" % a for a in
                 ("read8", "read16", "read32", "write8", "write16", "write32")]
        r = run(["cc", "-std=c99", "-O1", "-I", "include", "-I", os.path.join("tests", "machine"),
                 os.path.join("tests", "machine", s + ".c")] + extra
                + objs + ["-lm", "-o", exe], tree)
        if r.returncode != 0:
            return None, s + " does not compile:\n" + r.stdout[-2000:]
        r = run([exe], tree)
        fails = len(re.findall(r"^\s*\[FAIL\]", r.stdout, re.M))
        passes = len(re.findall(r"^\s*\[PASS\]", r.stdout, re.M))
        first = [l.strip()[:150] for l in r.stdout.splitlines() if "[FAIL]" in l][:3]
        results[s] = (r.returncode, passes, fails, first)
    return results, None


def fresh(work):
    tree = os.path.join(work, "t")
    shutil.rmtree(tree, ignore_errors=True)
    os.makedirs(os.path.join(tree, "src"))
    os.makedirs(os.path.join(tree, "tests", "machine"))
    shutil.copytree(os.path.join(ROOT, "src", "machine"), os.path.join(tree, "src", "machine"))
    shutil.copytree(os.path.join(ROOT, "include"), os.path.join(tree, "include"))
    for f in [s + ".c" for s in SUITES] + ["memfault.c", "memfault.h"]:
        shutil.copy(os.path.join(ROOT, "tests", "machine", f),
                    os.path.join(tree, "tests", "machine"))
    return tree


def mutate(tree, fname, old, new):
    p = os.path.join(tree, "src", "machine", fname)
    s = open(p).read()
    if s.count(old) != 1:
        return False
    if new is None:  # M3: remove the P0 block, re-insert it after the frame
        s = s.replace(old, "")
        if s.count(RAISE_OK) != 1:
            return False
        s = s.replace(RAISE_OK, RAISE_OK + IACK_BLOCK)
    else:
        s = s.replace(old, new)
    open(p, "w").write(s)
    return True


def report(label, results):
    for s in SUITES:
        rc, p, f, first = results[s]
        print("      %-28s exit %d  %3d pass  %3d FAIL" % (s, rc, p, f))
        for l in first:
            print("          " + l)


def main():
    work = tempfile.mkdtemp(prefix="r0451_mutcode.", dir=SCRATCH)
    ok = True
    try:
        print("=== R0451 Gate 4: code mutations against the A1 acceptance tests ===")
        tree = fresh(work)
        results, err = build_and_run(tree)
        if err:
            print("  [UNEXPECTED] control: " + err)
            return 1
        control_ok = all(results[s][0] == 0 and results[s][2] == 0 for s in SUITES)
        print("  [%s] control - the unmutated implementation" %
              ("AS EXPECTED" if control_ok else "UNEXPECTED"))
        report("control", results)
        ok = ok and control_ok
        for label, fname, old, new in MUTANTS:
            tree = fresh(work)
            if not mutate(tree, fname, old, new):
                print("  [UNEXPECTED] %s: the mutation site was not found once" % label)
                ok = False
                continue
            results, err = build_and_run(tree)
            if err:
                print("  [KILLED AT BUILD] %s: %s" % (label, err.splitlines()[0]))
                continue
            killed = any(results[s][2] > 0 or results[s][0] != 0 for s in SUITES)
            print("  [%s] %s" % ("KILLED" if killed else "SURVIVED", label))
            report(label, results)
            ok = ok and killed
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("=== %s ===" % ("every mutant killed" if ok else "AT LEAST ONE MUTANT SURVIVED"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
