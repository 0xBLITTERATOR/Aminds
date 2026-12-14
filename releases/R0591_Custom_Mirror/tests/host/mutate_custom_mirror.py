#!/usr/bin/env python3
"""
R0591 mutate_custom_mirror.py - the mutants of spec section 4, each applied to src/machine/am_memory.c AND reference/src/machine/am_memory.c of a scratch COPY of the worktree, built, and
run against test_custom_mirror and test_custom_mirror_ref. R0584's mutate_camp.py shape. A mutant is KILLED when at least one check fails in BOTH trees; the killing assertions ("*** T-M..."
lines that FAIL) are recorded. M0 (no mutation) must pass everything, the twin check included, and every mutant that is not killed by the tests is killed by the twin check or reported.
Usage: mutate_custom_mirror.py <worktree> <scratch-dir> [mutant-id ...]   (<scratch-dir> under /home/francesco/aminds-build/; created if absent; builds run under nice -n 19 with -j3). Gate 3 run; not in ctest.
"""
import os, re, subprocess, sys

WT, SC = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
ONLY = sys.argv[3:]
SRC = os.path.join(SC, "src"); BLD = os.path.join(SC, "build")
MEM = "src/machine/am_memory.c"
H = "releases/R0591_Custom_Mirror/tests/host"

def sh(cmd, **kw): return subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)

GATE = "    if ((masked & 0x00FF0000u) != 0x00DF0000u) {"
ROW = "    { 0xDF0000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },"
DEC = "(void)am_chipset_custom_decode((uint16_t)(masked & 0x000001FEu), &reg, &cls);"
LANE = "        return ((address & 1u) == 0u) ? (uint8_t)(word >> 8)"
# id, edits [(old, new)] applied to both trees, killers the spec names, extra check, note
MUTANTS = [
 ("M1", [(GATE, "    if ((masked & 0x00FFFE00u) != 0x00DFF000u) {")], "T-M1 T-M3", None, "the gate not widened (the row is)"),
 ("M2", [(ROW, "    { 0xDFF000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },")], "T-M6", None, "the row not widened (the gate is): the bank's class is the fall-through's"),
 ("M3", [(DEC, "(void)am_chipset_custom_decode((uint16_t)(masked & 0x00000FFEu), &reg, &cls);")], "T-M3", None, "the mask $FFE instead of $1FE: the bank aliases to the wrong register"),
 ("M4", [(ROW, "    { 0xDF0000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },")], "T-M6", None, "the class UNCONDITIONED for the whole bank"),
 ("M5", [(GATE, "    if ((masked & 0x00FE0000u) != 0x00DE0000u) {")], "T-M5", None, "the gate widened to $DE"),
 ("M6", [(DEC, DEC + "\n    if (is_write && (masked & 0x00FFFE00u) != 0x00DFF000u) {\n        return 0;\n    }")], "T-M2", None, "the bank accepted only for reads (the write direction dropped at the mirror)"),
 ("M7", [(DEC, DEC + "\n    if (!is_write && (masked & 0x00FFFE00u) != 0x00DFF000u) {\n        return 0;\n    }")], "T-M1", None, "the bank accepted only for writes (the read direction dropped at the mirror)"),
 ("M8", [(LANE, "        return (((address & 1u) == 0u) || (address & 0x00FFFE00u) != 0x00DFF000u) ? (uint8_t)(word >> 8)")], "T-M4", None, "the lane rule bypassed at the mirror (an odd byte returns the high byte)"),
 ("M9", [(DEC, "(void)am_chipset_custom_decode((uint16_t)(masked & 0x000000FEu), &reg, &cls);")], "T-M3", None, "A8 dropped from the register select"),
 ("M10", [(GATE, "    if ((masked & 0x00F80000u) != 0x00D80000u) {")], "T-M5", None, "the gate widened to $D80000-$DFFFFF"),
 ("M11", [(GATE, "    if ((masked & 0x00FF0000u) != 0x00DF0000u || ((masked & 0x00FFF000u) == 0x00DFF000u && (masked & 0x00000E00u) != 0u)) {")], "T-M3", None, "$DFF200-$DFFFFF left a placeholder (his Q2 b form: rejected by his Q2 a)"),
 ("M12", [(GATE, "    if ((masked & 0x00FF0000u) != 0x00DF0000u && (masked & 0x00FFFE00u) != 0x00DFF000u) {")], "(none: EQUIVALENT)", "twins", "a redundant widening of the same set: the behaviour is unchanged, the twin check pins the exact text"),
]
TARGETS = "test_custom_mirror test_custom_mirror_ref"
TESTS = ["test_custom_mirror", "test_custom_mirror_ref"]

def prepare():
    os.makedirs(SC, exist_ok=True)
    if not os.path.isdir(SRC):
        r = sh(f"mkdir -p {SRC} && tar -C {WT} --exclude=./.git --exclude='./build*' -cf - . | tar -x -C {SRC}")
        if r.returncode != 0: raise SystemExit("copy failed: " + r.stderr)
    if not os.path.isdir(BLD):
        r = sh(f"cmake -S {SRC} -B {BLD} -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-Wno-error=maybe-uninitialized")
        if r.returncode != 0: raise SystemExit("configure failed: " + r.stderr[-2000:])

def build():
    r = sh(f"nice -n 19 cmake --build {BLD} -j3 --target {TARGETS}")
    return r.returncode == 0, (r.stdout + r.stderr)[-3000:]

def run_exe(name):
    r = subprocess.run([os.path.join(BLD, name)], capture_output=True, text=True, timeout=1800)
    return r.returncode, [l.strip() for l in r.stdout.splitlines() if l.strip().startswith("[FAIL]")]

def apply(edits, mid):
    touched = []
    for tr in (MEM, "reference/" + MEM):
        p = os.path.join(SRC, tr); text = open(p, encoding="utf-8").read(); orig = text
        for old, new in edits:
            if text.count(old) != 1: raise SystemExit(f"{mid}: anchor found {text.count(old)} times in {tr}: {old[:80]!r}")
            text = text.replace(old, new)
        open(p, "w", encoding="utf-8").write(text); touched.append((p, orig))
    return touched

def twins():
    r = sh(f"cd {SRC} && bash {H}/check_r0591_twins.sh")
    return r.returncode, [l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l]

def main():
    prepare(); results = []
    if not ONLY or "M0" in ONLY:
        ok, log = build()
        res = {n: run_exe(n) for n in TESTS} if ok else {}
        t_rc, _ = twins()
        clean = ok and all(rc == 0 for rc, _ in res.values()) and t_rc == 0
        print(f"M0 (no mutation): {'PASS - both tests and the twin check pass' if clean else 'FAIL'}", flush=True)
        if not clean: print(log); sys.exit(1)
    for mid, edits, named, ex, note in MUTANTS:
        if ONLY and mid not in ONLY: continue
        touched = apply(edits, mid)
        ok, log = build()
        if not ok:
            print(f"{mid}: BUILD FAILED\n{log}", flush=True); results.append((mid, "BUILD FAILED"))
        else:
            res = {n: run_exe(n) for n in TESTS}
            both = all(res[n][0] != 0 for n in TESTS); anyf = any(res[n][0] != 0 for n in TESTS)
            ids = sorted({re.sub(r"^\[FAIL\] \*\*\* (T-M[0-9]+).*$", r"\1", f) for n in TESTS for f in res[n][1] if f.startswith("[FAIL] ***")})
            xk = twins()[0] != 0 if ex else None
            if both: verdict = "KILLED"
            elif ex and xk and not anyf: verdict = "KILLED (by check_r0591_twins.sh, not by the tests)"
            elif ex and xk: verdict = "KILLED (partly by tests, and by the twin check)"
            elif not anyf: verdict = "EQUIVALENT on the tests"
            else: verdict = "SURVIVED in one tree"
            print(f"{mid}: {verdict}; tests failing: {' '.join(ids) or '(no *** line)'} (spec names: {named}) - {note}", flush=True)
            for n in TESTS:
                rc, fs = res[n]; print(f"    {n}: rc {rc}, {len(fs)} failing checks; first: {fs[0][:140] if fs else '-'}", flush=True)
            results.append((mid, verdict))
        for p, orig in touched: open(p, "w", encoding="utf-8").write(orig)
    bad = [m for m, v in results if not (v.startswith("KILLED") or v.startswith("EQUIVALENT"))]
    print("R0591 MUTANTS: " + ("PASS" if not bad else "FAIL") + f" ({sum(v.startswith('KILLED') for _, v in results)} killed, {sum(v.startswith('EQUIVALENT') for _, v in results)} equivalent, of {len(results)})")
    sys.exit(1 if bad else 0)

main()
