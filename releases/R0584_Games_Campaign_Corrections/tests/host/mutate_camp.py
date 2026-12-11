#!/usr/bin/env python3
"""
R0584 mutate_camp.py - the mutants of spec sections A, B, C (specs/spec.md "Mutants"), each applied to the named tree(s) of a scratch COPY of the
worktree, built, and run against the section's tests. R0565's mutate_games.py shape. A mutant is KILLED when at least one test fails in every
mutated tree; the killing assertions ("*** T-..." lines that FAIL) are recorded. A mutant the spec records as EQUIVALENT is reported as such when
no test fails (and is still printed with its reason). M0 (no mutation) must pass everything.

Usage: mutate_camp.py <worktree> <scratch-dir> [mutant-id ...]
  <worktree>    the repository checkout (read only: it is copied)
  <scratch-dir> a directory under /home/francesco/aminds-build/ for the copy and its build; created if absent
Builds run under nice -n 19 with -j3. Gate 3 run; not in ctest.
"""
import os, re, shutil, subprocess, sys

WT, SC = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
ONLY = sys.argv[3:]
SRC = os.path.join(SC, "src")
BLD = os.path.join(SC, "build")
H = "releases/R0584_Games_Campaign_Corrections/tests/host"

def sh(cmd, **kw):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)

DRV = "src/machine/am_drive.c"; MEM = "src/machine/am_memory.c"; PTR = "src/machine/am_pointing_model.c"
LATCH_NEW = "(((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u))"
FUNC_ANCHOR = "am_status_t am_drive_pins_event(am_drive_t *drive, struct am_chipset *chipset,"
EARLY = "    if ((masked & 0x00E00000u) != 0x00A00000u) { return %s; }"

# id, file, tree ("both" | "ref"), edits [(old, new)] or {"new": [...], "ref": [...]}, tests, killers the spec names, extra check (None | "twins" | "off"), note
MUTANTS = [
    ("A-M1", DRV, "both", [(LATCH_NEW, "(((pins & AM_DRIVE_PIN_MOTOR) == 0u))")], "a", "T-A1", None, ""),
    ("A-M2", DRV, "both", [(LATCH_NEW, "(((prev & AM_DRIVE_PIN_MOTOR) == 0u))")], "a", "T-A5", None, ""),
    ("A-M3", DRV, "both", [(LATCH_NEW, "(((pins & AM_DRIVE_PIN_MOTOR) == 0u) && ((prev & AM_DRIVE_PIN_MOTOR) == 0u))")], "a", "T-A1 T-A5", None, ""),
    ("A-M4", DRV, "both", [(FUNC_ANCHOR, "static uint8_t g_pp2 = 0x8Fu;\n" + FUNC_ANCHOR),
                           ("    motor_was_on = (drive->motor != 0u);\n", "    motor_was_on = (drive->motor != 0u);\n    uint8_t pp_use = g_pp2; g_pp2 = prev;\n"),
                           (LATCH_NEW, "(((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((pp_use & AM_DRIVE_PIN_MOTOR) == 0u))")], "a", "T-A7", None, "the previous level read from two events back (a shadow of prev)"),
    ("A-M5", DRV, "both", [(LATCH_NEW, "(((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u) || drive->motor != 0u)")], "a", "T-A8", None, ""),
    ("B-M1", MEM, "both", [("    if ((masked & 0x00E00000u) == 0x00A00000u) {\n        uint32_t sel", "    if (0) {\n        uint32_t sel")], "b", "T-B1 T-B2 T-B3 T-B7", None, ""),
    ("B-M2", MEM, "both", [("if (sel == 0x00002000u) { return 0x00BFE000u", "if (sel == 0x00002000u) { return 0x00BFD000u"),
                           ("if (sel == 0x00001000u) { return 0x00BFD000u", "if (sel == 0x00001000u) { return 0x00BFE000u")], "b", "T-B1 T-B2 T-B3 T-B7", None, ""),
    ("B-M3", MEM, "both", [("        if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }\n",
                            "        if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }\n        if (sel == 0u) { return 0x00BFE000u | (masked & 0x00000FFFu); }\n")], "b", "T-B4", None, ""),
    ("B-M4", MEM, "both", [("    folded = cia_fold(masked);", "    folded = masked;")], "b", "T-B8", None, "the fold in cia_for_cycle only"),
    ("B-M5", MEM, "both", [("    masked = cia_fold(masked);\n", "")], "b", "T-B1 T-B2 T-B7", None, "the fold in resolve_cycle only"),
    ("B-M6", MEM, "both", [("    if ((masked & 0x00E00000u) == 0x00A00000u) {\n        uint32_t sel", "    if ((masked & 0x00C00000u) == 0x00800000u) {\n        uint32_t sel")], "b", "T-B5", None, "the guard widened to A23-A22 = 10"),
    ("B-M6b", MEM, "both", {"new": [("    if ((masked & 0x00E00000u) == 0x00A00000u) {\n        uint32_t sel", "    if ((masked & 0x00C00000u) == 0x00800000u) {\n        uint32_t sel"),
                                   (EARLY % "-1", "    if ((masked & 0x00C00000u) != 0x00800000u) { return -1; }")],
                           "ref": [("    if ((masked & 0x00E00000u) == 0x00A00000u) {\n        uint32_t sel", "    if ((masked & 0x00C00000u) == 0x00800000u) {\n        uint32_t sel"),
                                   (EARLY % "NULL", "    if ((masked & 0x00C00000u) != 0x00800000u) { return NULL; }")]}, "b", "T-B5", None,
     "the guard widened to A23-A22 = 10 in the fold AND the early-out (B-M6 alone is equivalent: $800000-$9FFFFF is a table hit, the fold never runs there, and the early-out still refuses the CIA decode)"),
    ("B-M7", MEM, "both", [("if (sel == 0x00002000u) { return 0x00BFE000u | (masked & 0x00000FFFu); }", "if (sel == 0x00002000u) { return 0x00BFE000u | (masked & 0x00000F01u); }"),
                           ("if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }", "if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000F01u); }")], "b", "(none: EQUIVALENT)", None,
     "A7-A1 are don't-cares for the CIAs: no observable difference (spec B-M7)"),
    ("B-M8", MEM, "both", {"new": [(EARLY % "-1", "    (void)0;")], "ref": [(EARLY % "NULL", "    (void)0;")]}, "b", "(none on behaviour: EQUIVALENT)", "twins",
     "the early-out removed: behaviour unchanged, killed by check_r0584_twins.sh (spec B-M8)"),
    ("C-M1", PTR, "ref", [("        if (m->p2 == AM_PTR_P2_RELEASE) {\n            present_switch_on(m, m->ptr_port, 0u);\n        }\n", "")], "c", "T-C2", None, ""),
    ("C-M2", PTR, "ref", [("present_switch_on(m, m->ptr_port, m->sw2);", "present_switch_on(m, (uint8_t)(m->ptr_port ^ 1u), m->sw2);")], "c", "T-C1", None, ""),
    ("C-M3", PTR, "ref", [("            m->p2  = AM_PTR_P2_RELEASE;            /* the mouse's attach EDGE", "            m->p2  = m->p2;            /* the mouse's attach EDGE")], "c", "T-C2", None, ""),
    ("C-M4", PTR, "ref", [("#ifdef AM_CORES_USB_PAD2\n    if (m->p2 == AM_PTR_P2_OWNED && (m->sw2 & 0x10u) != 0u) {", "#ifdef AM_CORES_USB_PAD_2\n    if (m->p2 == AM_PTR_P2_OWNED && (m->sw2 & 0x10u) != 0u) {")], "c", "T-C1 T-C5", None,
     "the guard macro misspelt; T-C6 (macro off) must still pass"),
    ("C-M5", PTR, "ref", [("#else\n    expand_motion(m);\n#endif", "#else\n    expand_motion(m); expand_motion(m);\n#endif")], "c", "check_r0584_off_identity.sh", "off", "a block's #else text altered"),
]

TESTS = {   # section -> (new-tree exes, ref-tree exes, informational exes)
    "a": (["test_camp_a_motor"], ["test_camp_a_motor_ref"], ["test_camp_a_motor_xd"]),
    "b": (["test_camp_b_cia"], ["test_camp_b_cia_ref"], []),
    "c": (["test_camp_c_pad2"], ["test_camp_c_pad2_ref"], ["test_camp_c_off_ref"]),
}
TARGETS = " ".join(sorted({e for v in TESTS.values() for g in v for e in g}))

def prepare():
    os.makedirs(SC, exist_ok=True)
    if not os.path.isdir(SRC):
        r = sh(f"mkdir -p {SRC} && tar -C {WT} --exclude=./.git --exclude='./build*' -cf - . | tar -x -C {SRC}")
        if r.returncode != 0: raise SystemExit("copy failed: " + r.stderr)
    if not os.path.isdir(BLD):
        r = sh(f"cmake -S {SRC} -B {BLD} -DCMAKE_BUILD_TYPE=Release")
        if r.returncode != 0: raise SystemExit("configure failed: " + r.stderr[-2000:])

def build(extra=""):
    r = sh(f"nice -n 19 cmake --build {BLD} -j3 --target {TARGETS}")
    return r.returncode == 0, (r.stdout + r.stderr)[-3000:]

def run_exe(name):
    exe = os.path.join(BLD, name)
    args = [exe]
    if name.startswith("test_camp_c_pad2"): args.append(os.path.join(SC, name + ".trace"))
    r = subprocess.run(args, capture_output=True, text=True, timeout=1800)
    return r.returncode, [l.strip() for l in r.stdout.splitlines() if l.strip().startswith("[FAIL]")]

def run_sec(sec):
    new, ref, info = TESTS[sec]
    return {n: run_exe(n) for n in new + ref + info}

def apply(rel, which, edits, mid):
    touched = []
    trees = ([rel, "reference/" + rel] if which == "both" else ["reference/" + rel])
    for tr in trees:
        p = os.path.join(SRC, tr); text = open(p).read(); orig = text
        per = edits[("ref" if tr.startswith("reference/") else "new")] if isinstance(edits, dict) else edits
        for old, new in per:
            if text.count(old) != 1: raise SystemExit(f"{mid}: anchor found {text.count(old)} times in {tr}: {old[:80]!r}")
            text = text.replace(old, new)
        open(p, "w").write(text); touched.append((p, orig))
    return touched

def extra(kind):
    env = f"R0584_GIT_ROOT={WT} TMPDIR={os.environ.get('TMPDIR', '/home/francesco/aminds-build/tmp')}"
    if kind == "twins": r = sh(f"cd {SRC} && {env} bash {H}/check_r0584_twins.sh")
    else: r = sh(f"cd {SRC} && {env} bash {H}/check_r0584_off_identity.sh {SRC}")
    return r.returncode, [l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l]

def main():
    prepare()
    results = []
    if not ONLY or "M0" in ONLY:
        ok, log = build()
        res = {s: run_sec(s) for s in TESTS}
        clean = ok and all(rc == 0 for r in res.values() for rc, _ in r.values())
        t_rc, _ = extra("twins"); o_rc, _ = extra("off")
        clean = clean and t_rc == 0 and o_rc == 0
        print(f"M0 (no mutation): {'PASS - every test, the twin check and the off-identity check pass' if clean else 'FAIL'}", flush=True)
        if not clean:
            print(log)
            for s, r in res.items(): print(s, {k: (v[0], v[1][:2]) for k, v in r.items()})
            sys.exit(1)
    for mid, rel, which, edits, sec, named, ex, note in MUTANTS:
        if ONLY and mid not in ONLY: continue
        touched = apply(rel, which, edits, mid)
        ok, log = build()
        if not ok:
            print(f"{mid}: BUILD FAILED\n{log}", flush=True); results.append((mid, "BUILD FAILED"))
        else:
            res = run_sec(sec); new, ref, info = TESTS[sec]
            need = (new + ref) if which == "both" else ref
            killed_by_tests = all(res[n][0] != 0 for n in need)
            any_fail = any(res[n][0] != 0 for n in need)
            ids = sorted({re.sub(r"^\[FAIL\] \*\*\* (T-[A-Z0-9a-z-]+).*$", r"\1", f) for n in need for f in res[n][1] if f.startswith("[FAIL] ***")})
            xk = None
            if ex: xk = extra(ex)[0] != 0
            if killed_by_tests: verdict = "KILLED"
            elif ex and xk and not any_fail: verdict = "KILLED (by " + ("check_r0584_twins.sh" if ex == "twins" else "check_r0584_off_identity.sh") + ", not by the tests)"
            elif ex and xk: verdict = "KILLED (partly by tests, and by " + ex + ")"
            elif not any_fail: verdict = "EQUIVALENT on the tests"
            else: verdict = "SURVIVED in one tree"
            print(f"{mid}: {verdict}; tests failing: {' '.join(ids) or '(no *** line)'} (spec names: {named}){' - ' + note if note else ''}", flush=True)
            for n in need + info:
                rc, fs = res[n]; print(f"    {n}: rc {rc}, {len(fs)} failing checks; first: {fs[0][:140] if fs else '-'}", flush=True)
            results.append((mid, verdict))
        for p, orig in touched: open(p, "w").write(orig)
    bad = [m for m, v in results if not (v.startswith("KILLED") or v.startswith("EQUIVALENT"))]
    print("R0584 MUTANTS: " + ("PASS" if not bad else "FAIL") + f" ({sum(v.startswith('KILLED') for _, v in results)} killed, {sum(v.startswith('EQUIVALENT') for _, v in results)} equivalent, of {len(results)})")
    sys.exit(1 if bad else 0)

main()
