#!/usr/bin/env bash
#
# R0539 (specs/smp_flip.md 5.5, 4.3, 6.5; ADR-0078 D7.5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE MUTANTS of R0539's own tests: the structural check
# F1-F10 (tests/check_smp_flip.sh), the host unit test F-U1..F-U6 (run_unit_tests.sh), the FP/SIMD scan's test (fpsimd_filter_test.sh) and the
# sitting rule's self-test (flip_sitting_rule.py --selftest). R0535-R0537's pattern: a scratch copy of the tree, one change, run, record WHICH rule or
# test failed, discard. Gate 2 C5: a mutant counts as KILLED only if a rule or test it TARGETS is among the failures (the NAMED column); a kill by
# another rule alone is reported NOT-TARGETED and fails the run.
#
#   The unmutated copy must pass FIRST (the check with every part, the unit test, the filter test with its mutants, the sitting rule's self-test).
#   An edit whose anchor is not found is an ERROR of the runner (exit 2), never a pass.
#   For speed the check runs with FLIP_SKIP_RUN=F1fire,F8,F6run,F9run (each skip printed) except for the mutants that target those parts.
#   Multi-site mutants, stated: F8's "a C-level change in an unrelated function" and "a flag change" must differ BETWEEN the two builds F8 compares (the
#   ON tree and the same tree without the boot.S hunk), and both are copies of one tree, so the change is made to depend on the presence of the hunk's
#   comment (CMake reads boot.S) - a contrived but real difference; "-mgeneral-regs-only removed" changes both builds' flags.
#   The FP/SIMD scan's own mutants (4.1: operand alternative, register class, <...> and address-column reading, the numeric-range lines, the check script's
#   controls and file test) are run by fpsimd_filter_test.sh --mutants and counted here as one group each (F6).
#
# Usage: bash mutate_flip.sh [repo-root] [id ...]     (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export MF_ROOT="${ROOT}"
export MF_ONLY="$*"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile, atexit

ROOT = os.environ["MF_ROOT"]
ONLY = set(os.environ.get("MF_ONLY", "").split())
W = tempfile.mkdtemp(prefix="r0539_mut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
T = os.path.join(W, "t")
HOSTDIR = "releases/R0539_SMP_Flip/tests/host"
R35 = "releases/R0535_Secondary_Release/tests/host"
CMK = "src/hal/rpi4/CMakeLists.txt"
BOOT = "src/hal/rpi4/boot.S"
C = "src/hal/rpi4/smp_rpi4.c"
ENTRY = "src/hal/rpi4/smp_entry.S"
CHK = "tools/check_rpi4_boot_image.sh"
FLT = "tools/rpi4_fpsimd_filter.sh"
RULE = HOSTDIR + "/flip_sitting_rule.py"
FAST = "F1fire,F8,F6run,F9run"
UNITSRC = os.path.join("src", "hal", "rpi4")


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools", "firmware", "reference"):
        if os.path.isdir(os.path.join(ROOT, d)):
            shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    for f in ("tests/check_smp_flip.sh", "tests/check_smp_release.sh", "CMakeLists.txt"):
        shutil.copy(os.path.join(ROOT, f), os.path.join(T, f))
    shutil.copytree(os.path.join(ROOT, HOSTDIR), os.path.join(T, HOSTDIR))
    # [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b) = S2 (b): the baseline copies. Since R0542 the
    # check reads the pre-R0542 view of the files it pins (tests/r0542_frozen_view.py, with R0542's declared patches) and since R0543 a third layer
    # (R0543's declared patch) - the module and the three declared directories are copied; without them the unmutated copy could not even import
    # the module (ModuleNotFoundError: r0542_frozen_view). Nothing else of fresh() changes.]
    shutil.copy(os.path.join(ROOT, "tests/r0542_frozen_view.py"), os.path.join(T, "tests/r0542_frozen_view.py"))
    # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.2: the fourth layer - R0546's declared
    # directory is copied too (tests/r0542_frozen_view.py takes R0546's patch off CMakeLists.txt first; without it the pre-R0542 view is None). Nothing else changes.]
    for _d in ("releases/R0542_Denise_Core1_Board/tests/host/declared", "releases/R0543_Cores_Default_Flip/tests/host/declared", "releases/R0546_Flip_Core/tests/host/declared", "releases/R0550_Presented_Area/tests/host/declared"):
        shutil.copytree(os.path.join(ROOT, _d), os.path.join(T, _d))
    shutil.copytree(os.path.join(ROOT, R35), os.path.join(T, R35))
    os.makedirs(os.path.join(T, "releases/R0534_Substrate_Probe/tests/host"))
    shutil.copy(os.path.join(ROOT, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp"), os.path.join(T, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp"))
    os.makedirs(os.path.join(T, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs"))
    shutil.copy(os.path.join(ROOT, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md"), os.path.join(T, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md"))


def edit(path, old, new, count=1):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, path, old))
        sys.exit(2)
    open(p, "w", encoding="utf-8").write(s.replace(old, new))


def resub(path, rx, repl, flags=re.S):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    s2, n = re.subn(rx, repl, s, count=1, flags=flags)
    if n != 1:
        print("ERROR (runner, not a pass): pattern not found in %s: %s" % (path, rx))
        sys.exit(2)
    open(p, "w", encoding="utf-8").write(s2)


def append(path, text):
    with open(os.path.join(T, path), "a", encoding="utf-8") as f:
        f.write(text)


def run(cmd, env=None, timeout=1800):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def structural(skiprun=FAST):
    env = {"FLIP_ROOT": T, "FLIP_GIT": ROOT, "FLIP_SKIP_RUN": skiprun, "FLIP_BUILD_DIR": ""}
    rc, out = run(["bash", os.path.join(T, "tests/check_smp_flip.sh")], env)
    fails = sorted(set(re.findall(r"\[FAIL\] (F\d+)", out)), key=lambda x: int(x[1:]))
    if rc and not fails:
        fails.append("check-error")
    return rc, fails, out


def unit():
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "run_unit_tests.sh"), T, os.path.join(T, UNITSRC)])
    tf = sorted(set(re.findall(r"\[FAIL\]\s+(F-U\d+)", out)))
    if "does not compile" in out:
        tf.append("compile")
    if "did not finish in 20 s" in out:
        tf.append("timeout")
    if re.search(r"\[FAIL\] grammar", out):
        tf.append("grammar")
    if rc and not tf:
        tf.append("unit-failed")
    return rc, tf, out


def filter_mutants():
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "fpsimd_filter_test.sh"), "--mutants"], {"FLIP_TOOLS_DIR": os.path.join(T, "tools")})
    m = re.search(r"(\d+) mutants killed, (\d+) survived, (\d+) equivalent", out)
    return rc, out, m


# ---- the mutants: (id, kind, named, fn, kw)    kind: S structural, U unit, G group (filter test), R sitting rule
M = []


def mk(i, kind, named, fn, **kw):
    M.append((i, kind, named, fn, kw))


# F1: options, refusals and their texts
OPTLINE = 'the hash and probe images need OFF)" ON)'
mk("F1a", "S", "F1", lambda: edit(CMK, OPTLINE, OPTLINE[:-3] + "OFF)"))                                                   # default OFF
mk("F1b", "S", "F1", lambda: edit(CMK, ". R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF", ""))      # text without the instruction (probe)
mk("F1c", "S", "F1", lambda: edit(CMK, ". R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF", ""))       # text without the instruction (hash)
# [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b): the anchor below was stale since R0542 lifted the hash refusal's condition
# (ADR-0081 D6.3) to `if(AMINDS_SMP AND NOT AMINDS_SMP_CORES)`; the pattern follows the file as it is today and the mutant is the same (the hash refusal deleted). Was:
#   mk("F1d", "S", "F1", lambda: resub(CMK, r'    if\(AMINDS_SMP\)\n        message\(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON[^\n]*\n    endif\(\)\n', ""))   # a refusal deleted]
mk("F1d", "S", "F1", lambda: resub(CMK, r'    if\(AMINDS_SMP AND NOT AMINDS_SMP_CORES\)\n        message\(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON[^\n]*\n    endif\(\)\n', ""))   # a refusal deleted
mk("F1e", "S", "F1", lambda: resub(CMK, r'if\(AMINDS_SMP_BARRIER AND NOT AMINDS_SMP\)\n[^\n]*\nendif\(\)\n', ""), skip="F8,F6run,F9run")         # SMP-OFF barrier accepted
mk("F1f", "S", "F1", lambda: edit(CMK, "the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2)",
                                  "the [SMP] lines would corrupt the capture a tool parses"))                                  # the old reason restored
mk("F1g", "S", "F1", lambda: edit(CMK, "if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE)", "if(AMINDS_SUBSTRATE_PROBE)"), skip="F8,F6run,F9run")   # the probe refusal unconditional (the explicit-OFF probe configure fails)
# R0541 (ADR-0080 D1.1; ADR-0079 D6.3): AMINDS_LINE_PROFILE was deleted by R0541's commit 1, so F1h's anchor moves to the research option that remains, AMINDS_SMP_BARRIER (F1 pins it OFF)
mk("F1h", "S", "F1", lambda: resub(CMK, r'(option\(AMINDS_SMP_BARRIER "[^"]*"\s+)OFF\)', r"\1ON)"))                          # a research option flipped

# F2: boot.S
mk("F2a", "S", "F2", lambda: edit(BOOT, "#ifdef AMINDS_SMP\n    /* R0539", "    /* R0539"))                                  # hunk outside #ifdef (the #endif left: see F2a2)
mk("F2b", "S", "F2", lambda: edit(BOOT, "bic     x0, x0, #(1 << 10)", "bic     x0, x0, #(1 << 9) "))
mk("F2c", "S", "F2", lambda: edit(BOOT, "orr     x0, x0, #(3 << 20)", "orr     x0, x0, #(2 << 20)"))
mk("F2d", "S", "F2", lambda: edit(BOOT, "    msr     cpacr_el1, x0\n    isb\n#endif\n", "    msr     cpacr_el1, x0\n#endif\n"))
def f2_move(after):
    """move the whole #ifdef AMINDS_SMP ... #endif region of boot.S to just after the line `after` (a unique line)"""
    p = os.path.join(T, BOOT)
    t = open(p, encoding="utf-8").read()
    a = t.index("#ifdef AMINDS_SMP\n")
    b = t.index("#endif\n", a) + len("#endif\n")
    reg = t[a:b]
    t = t[:a] + t[b:]
    if t.count(after) != 1:
        print("ERROR (runner, not a pass): anchor %r found %d times" % (after, t.count(after))); sys.exit(2)
    i = t.index(after) + len(after)
    open(p, "w", encoding="utf-8").write(t[:i] + reg + t[i:])


def f2_above():
    p = os.path.join(T, BOOT)
    t = open(p, encoding="utf-8").read()
    a = t.index("#ifdef AMINDS_SMP\n")
    b = t.index("#endif\n", a) + len("#endif\n")
    reg = t[a:b]
    t = t[:a] + t[b:]
    k = t.index("    mrs     x0, mdcr_el2\n")
    open(p, "w", encoding="utf-8").write(t[:k] + reg + t[k:])


mk("F2e", "S", "F2", lambda: f2_move("    msr     sctlr_el1, x0\n"))                                                           # hunk after msr sctlr_el1
mk("F2f", "S", "F2", lambda: f2_move("at_el1:\n"))                                                                            # hunk after at_el1:
mk("F2g", "S", "F2", lambda: edit(BOOT, "    msr     cpacr_el1, x0\n    isb\n#endif\n", "    msr     cpacr_el1, x0\n    msr     cpacr_el1, x0\n    isb\n#endif\n"))   # a second msr cpacr_el1
mk("F2h", "S", "F2", lambda: edit(BOOT, "    mrs     x0, cptr_el2\n    bic     x0, x0, #(1 << 10)      /* TFP */\n    msr     cptr_el2, x0\n",
                                  "    mrs     x19, cptr_el2\n    bic     x19, x19, #(1 << 10)    /* TFP */\n    msr     cptr_el2, x19\n"))                  # x19 as scratch
mk("F2i", "S", "F2", f2_above)                                                                                                # hunk above the mdcr_el2 clear

# F3: the declared hunks
mk("F3a", "S", "F3", lambda: edit(HOSTDIR + "/declared/src__hal__rpi4__boot.S.patch", "+    isb\n", "+    isb \n"))                            # an altered patch
mk("F3b", "S", "F3", lambda: append(HOSTDIR + "/declared/src__hal__rpi4__mmu.c.patch", "--- a\n+++ b\n"))                                 # a stray patch for mmu.c
# F4: the fpcr proof
CV_OLD = "    smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);\n"
FPCR_CALL = "    (void)smp_rd_fpcr();         /* a trap here is the FATAL line and a halt: every line after it, G6's core0-fp=ok included, is the proof */\n"


def f4_swap():
    edit(C, FPCR_CALL, "")
    edit(C, CV_OLD, "    (void)smp_rd_fpcr();\n" + CV_OLD)


mk("F4a", "S", "F4", f4_swap)                                                                                                  # the read before the write
mk("F4b", "S", "F4", lambda: edit(C, FPCR_CALL, FPCR_CALL + "    (void)smp_rd_fpcr();\n"))                                      # two reads
mk("F4c", "S", "F4", lambda: (edit(C, FPCR_CALL, ""), edit(C, "    int nominal = 1;\n", "    int nominal = 1;\n    (void)smp_rd_fpcr();\n")))                      # the read in release_all
mk("F4d", "S", "F4", lambda: edit("src/hal/rpi4/main.c", "    smp_rpi4_core0_vectors();   /* R0535", "    smp_rpi4_core0_vectors();\n    smp_rpi4_core0_vectors();   /* R0535"))          # a second call site

# F5: the print structure
mk("F5a", "S", "F5", lambda: edit(C, "        smp_release_core(n, freq, &o[n]);\n", '        smp_release_core(n, freq, &o[n]);\n        uart0_puts(".");\n'))     # printing in the loop
# R0541 (ADR-0080 D1.1): the macro's list is now two options (the line profile's is gone); the mutant drops AMINDS_SMP_BARRIER, so the list is short one option again
mk("F5b", "S", "F5", lambda: edit(C, "#if defined(AMINDS_SMP_FAULT_TEST) || defined(AMINDS_SMP_BARRIER)\n#define SMP_LONG_LINES 1",
                                  "#if defined(AMINDS_SMP_FAULT_TEST)\n#define SMP_LONG_LINES 1"))                                  # macro list short one option
mk("F5c", "S", "F5", lambda: edit(C, "core0-fp=ok arr_us=", "core0-fp=OK arr_us="))                                              # G6's text changed
for _i, (_nm, _old, _new) in enumerate([
        ("the release result", "    if (o->result != SMP_R_ARRIVED) {\n        return 0;\n    }\n", ""),
        ("fp_ok", "return j.fp_ok && j.join_ok", "return j.join_ok"),
        ("join_ok", "j.fp_ok && j.join_ok && j.stk_ok", "j.fp_ok && j.stk_ok"),
        ("stk_ok", "j.join_ok && j.stk_ok && j.hyp_b", "j.join_ok && j.hyp_b"),
        ("hyp_b", "j.stk_ok && j.hyp_b && j.hyp_c", "j.stk_ok && j.hyp_c"),
        ("hyp_c", "j.hyp_b && j.hyp_c\n", "j.hyp_b\n"),
        ("e_f_valid", "r->e_f_valid == 0u && r->l_f_valid == 0u", "r->l_f_valid == 0u"),
        ("l_f_valid", "r->e_f_valid == 0u && r->l_f_valid == 0u", "r->e_f_valid == 0u"),
        ("l_state", "r->l_f_valid == 0u && r->l_state != SMP_ST_FAULT", "r->l_f_valid == 0u")], 1):
    # a term missing: F5 (the nine-term check) and F-U3 (the deviation that only that term catches) both see it; the structural kill is F5's
    mk("F5d%d" % _i, "S", "F5", (lambda o=_old, n=_new: edit(C, o, n)))
mk("F5e", "S", "F5", lambda: edit(C, "    int nominal = 1;\n", "    int nominal = 0;\n"))                                                        # nominal initialised 0
mk("F5f", "S", "F5", lambda: edit(C, "#ifndef SMP_LONG_LINES\n    if (nominal) {", "#if 1\n    if (nominal) {"))                                                     # the compact path taken in long mode (source part)

# F6: the scan (text-level mutants through the check; the filter's and the check script's own mutants run in group G6)
mk("F6a", "S", "F6", lambda: edit(CHK, '    CTL_OP=$(printf \'   80004:\\t6e311e10 \\teor\\tv16.16b, v16.16b, v17.16b\\n\' | bash "${FILTER}" 2>/dev/null)\n',
                                  '    CTL_OP="v16"\n'), skip="F1fire,F8,F9run")                                                             # the operand control faked
mk("F6b", "S", "F6", lambda: append(CHK, "\n# in an image whose CPACR_EL1 is never configured\n"), skip="F1fire,F8,F6run,F9run")           # the old prose restored
mk("F6c", "S", "F6", lambda: open(os.path.join(T, FLT), "w").write("#!/usr/bin/env bash\nexit 0\n"), skip="F1fire,F8,F9run")             # filter replaced by exit 0
mk("F6d", "S", "F6", lambda: os.remove(os.path.join(T, FLT)), skip="F1fire,F8,F9run")                                                   # filter removed
mk("F6e", "S", "F6", lambda: edit(FLT, "3[01])", "3[0])"), skip="F1fire,F8,F9run")                                                      # a numeric-range mutant of the filter through F6

# F7: the comments
mk("F7a", "S", "F7", lambda: edit(BOOT, "That is all the loop below\n * does.", "That is all the loop below\n * does. Cores 1-3 are independently re-checked and parked here via MPIDR_EL1."))       # old phrase restored
# R0541 Gate 4: count=1, not 2 - since 9ada3547 (2026-10-10) removed a duplicated annotation, boot_sequence.md holds the annotation once; the anchor was stale on main
mk("F7b", "S", "F7", lambda: edit("releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md", "[Annotated by ADR-0078 (R0539), RATIFIED by Francesco 2026-10-10", "[Annotated by ADR-0078 (R0539), RATIFIED by Francesco <date>", count=1))   # annotation (words) missing
mk("F7c", "S", "F7", lambda: edit(CMK, 'RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") flipped', "RATIFIED by Francesco <date>) flipped"))        # a placeholder left in the source
mk("F7d", "S", "F7", lambda: edit(BOOT, 'RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a;\n     * C8 ramo"', 'RATIFIED by Francesco 2026-10-10, "A-Q1: yes; C1 a;\n     * C8 ramo"'))   # his words changed
mk("F7e", "S", "F7", lambda: edit(ENTRY, "(R0535 Gate 4 F3, reworded by R0539)", "(R0535 Gate 4 F3)"))                                    # the smp_entry.S comment not reworded
mk("F7f", "S", "F7", lambda: edit("releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md",
                                  "with real spin-table wakeup logic", "was replaced"))   # the frozen text rewritten

# F8: FP-neutrality (the builds run)
F8SKIP = "F1fire,F6run,F9run"


def f8_c_change():
    # the CMake reads boot.S and defines F8_MUT only when the hunk's comment is present; uart0_putc gains an instruction under it
    append(CMK, '\nfile(READ "${CMAKE_CURRENT_SOURCE_DIR}/boot.S" _f8_boot)\nif(_f8_boot MATCHES "core 0\'s FP/SIMD enable")\n    target_compile_definitions(aminds_rpi4_boot PRIVATE F8_MUT=1)\nendif()\n')
    edit("src/hal/rpi4/uart0.c", "void uart0_putc(char c)\n{\n", 'void uart0_putc(char c)\n{\n#ifdef F8_MUT\n    __asm__ volatile("nop");\n#endif\n')


def f8_flag_hunk_dependent():
    append(CMK, '\nfile(READ "${CMAKE_CURRENT_SOURCE_DIR}/boot.S" _f8_boot)\nif(_f8_boot MATCHES "core 0\'s FP/SIMD enable")\n    target_compile_options(aminds_rpi4_boot PRIVATE -fno-builtin-memcpy)\nendif()\n')


mk("F8a", "S", "F8", f8_c_change, skip=F8SKIP, build=True)                                                                          # a C-level change in an unrelated function (differs between the two builds)
mk("F8b", "S", "F8", f8_flag_hunk_dependent, skip=F8SKIP, build=True)                                                               # a flag change that differs between the two builds
def _no_regs():
    # find the one file that spells it for the board project and drop it from both builds' flags
    hits = []
    for dp, dn, fn in os.walk(os.path.join(T, "src/hal/rpi4")):
        for f in fn:
            if f in ("CMakeLists.txt",):
                p = os.path.join(dp, f)
                if "-mgeneral-regs-only" in open(p, encoding="utf-8").read():
                    hits.append(p)
    tc = os.path.join(T, "tools/rpi4-baremetal.toolchain.cmake")
    if "-mgeneral-regs-only" in open(tc, encoding="utf-8").read():
        hits.append(tc)
    if not hits:
        print("ERROR (runner, not a pass): -mgeneral-regs-only is spelled nowhere I know"); sys.exit(2)
    for p in hits:
        s = open(p, encoding="utf-8").read()
        open(p, "w", encoding="utf-8").write(s.replace("-mgeneral-regs-only", "-fno-common"))


mk("F8c", "S", "F8", _no_regs, skip=F8SKIP, build=True)                                                                           # -mgeneral-regs-only gone from both builds

# F9: the sitting rule (each mutant edits a copy of flip_sitting_rule.py; the self-test must fail)
def rule_edit(old, new, count=1):
    return lambda: edit(RULE, old, new, count)


R9 = [
    ("F9a", "the block criterion removed (title tier = the tier of H alone)", rule_edit("def judge_title(S, F, minn=5, blocks_on=True,", "def judge_title(S, F, minn=5, blocks_on=False,")),
    ("F9b", "blocks of 7 windows", rule_edit("MINRUN, BLOCK = 3, 5", "MINRUN, BLOCK = 3, 7")),
    ("F9c", "blocks of 9 windows", rule_edit("MINRUN, BLOCK = 3, 5", "MINRUN, BLOCK = 3, 9")),
    ("F9d", "blocks cut at run boundaries only", rule_edit("            out.extend(r[i:i + block] for i in range(len(r) - block + 1))", "            out.append(r)")),
    ("F9e", "the minimum run raised to 5", rule_edit("MINRUN, BLOCK = 3, 5", "MINRUN, BLOCK = 5, 5")),
    ("F9f", "the worst block replaced by the best", rule_edit('worst_of="max"', 'worst_of="min"')),
    ("F9g", "the worst block replaced by the first", rule_edit('worst_of="max"', 'worst_of="first"')),
    ("F9h", "H defined with <= 100", rule_edit('S[t]["ratio"] < 100]', 'S[t]["ratio"] <= 100]')),
    ("F9i", "mean instead of median", rule_edit("    return xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2", "    return sum(xs) / n")),
    ("F9j", "the tau term dropped", rule_edit('tau = Fraction(5, 1000) * median([cpf(S[t], "cyc") for t in ts])', 'tau = Fraction(0)')),
    ("F9k", "the 10 and 20 swapped", rule_edit("band = (10 * dm - tau <= dcyc <= 20 * dm + tau) if dm >= 0 else (20 * dm - tau <= dcyc <= 10 * dm + tau)",
                                              "band = (20 * dm - tau <= dcyc <= 10 * dm + tau) if dm >= 0 else (10 * dm - tau <= dcyc <= 20 * dm + tau)")),
    ("F9l", "dI's bound 5 %", rule_edit('abs(s["dI"]) <= Fraction(1, 2)', 'abs(s["dI"]) <= 5')),
    ("F9m", "favourable treated as tier 3", rule_edit("return (3 if adverse and not covered else 2), adverse, covered", "return (3 if not covered else 2), adverse, covered")),
    ("F9n", "alignment by window index instead of t",
     rule_edit("    common = sorted(t for t in S if t in F)\n", "    _fs = sorted(F)\n    F = {t: F[u] for t, u in zip(sorted(S), _fs)}\n    common = sorted(t for t in S if t in F)\n")),
    ("F9o", "the 30 s warm-up skipped", rule_edit("WARM = 30", "WARM = 0")),
    ("F9p", "|dR| <= 1.0 made strict", rule_edit('tier1 = abs(s["dR"]) <= 1 and abs(s["dC"]) <= 2', 'tier1 = abs(s["dR"]) < 1 and abs(s["dC"]) <= 2')),
    ("F9q", "dC > 2.0 made non-strict", rule_edit('adverse = s["dR"] < -1 or s["dC"] > 2', 'adverse = s["dR"] < -1 or s["dC"] >= 2')),
    ("F9r", "floating-point arithmetic instead of exact fractions (+2.0 % lands on 2.0000000000000018)",
     rule_edit('rel = lambda k: median([100 * (cpf(F[t], k) / cpf(S[t], k) - 1) for t in ts])', 'rel = lambda k: median([100.0 * (float(cpf(F[t], k)) / float(cpf(S[t], k)) - 1.0) for t in ts])')),
    ("F9s", "n(H) >= 5 lowered to >= 4", rule_edit("def judge_title(S, F, minn=5,", "def judge_title(S, F, minn=4,")),
    ("F9t", "V4 not evaluated for the S captures", rule_edit('    for c in caps:\n        nz = []\n', '    for c in [c for c in caps if c.get("role") == "F"]:\n        nz = []\n')),
    ("F9v", "adverse with dR <= -1.0", rule_edit('adverse = s["dR"] < -1 or', 'adverse = s["dR"] <= -1 or')),
    ("F9u", "an F capture with a research token accepted by V2", rule_edit('        extra = [t for t in c["toks"] if t in RESEARCH]\n', '        extra = []\n')),
]
for _id, _desc, _fn in R9:
    mk(_id, "S", "F9", _fn, skip="F1fire,F8,F6run", desc=_desc)

# F10: registration
mk("F10a", "S", "F10", lambda: edit("CMakeLists.txt", "add_test(NAME flip_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_flip.sh)\n", ""))
mk("F10b", "S", "F10", lambda: edit("CMakeLists.txt", "    COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/run_unit_tests.sh\n", ""))
mk("F10c", "S", "F10", lambda: edit("CMakeLists.txt", "add_test(NAME flip_identity COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/offbuild_identity.sh check)\nset_tests_properties(flip_identity PROPERTIES DISABLED TRUE)\n", ""))
mk("F10d", "S", "F10", lambda: edit("CMakeLists.txt", "    COMMAND python3 -I -B ${CMAKE_SOURCE_DIR}/releases/R0539_SMP_Flip/tests/host/flip_sitting_rule.py --selftest\n", ""))

# unit mutants (4.3): F-U1 .. F-U6
mk("U1", "U", "F-U1", lambda: edit(C, "core0-fp=ok arr_us=", "core0-fp=OK arr_us="))                                              # G6's text altered
mk("U2", "U", "F-U1", lambda: edit(C, "    int nominal = 1;\n", "    int nominal = 0;\n"))                                          # nominal initialised 0
mk("U3", "U", "F-U4", lambda: (edit(C, "#ifndef SMP_LONG_LINES\n/* G6 (R0539", "#if 1\n/* G6 (R0539"),
                               edit(C, "#ifndef SMP_LONG_LINES\n    if (nominal) {", "#if 1\n    if (nominal) {")))                       # the compact path taken in long mode
mk("U4", "U", "F-U2", lambda: edit(C, "        smp_release_core(n, freq, &o[n]);\n", "        smp_release_core(n, freq, &o[n]);\n        smp_dsb_sy();\n"))   # a seam call added: the event order changes
mk("U5", "U", "F-U1", lambda: edit(C, "        smp_put_dec(smp_ticks_us(o[n].rec.l_arrival - o[n].t0, o[n].freq));\n    }\n    uart0_puts(\"\\n\");\n}\n#endif",
                                   "        smp_put_dec(smp_ticks_us(o[n].rec.l_arrival - o[n].t0, o[n].freq));\n    }\n}\n#endif"))                       # G6 without its newline
mk("U6", "U", "F-U1", lambda: edit(C, "core0-fp=ok arr_us=\");\n    for (n = 1u; n <= SMP_NSEC; n++) {\n        if (n != 1u) {\n            uart0_puts(\"/\");\n        }\n", "core0-fp=ok arr_us=\");\n    for (n = 1u; n <= SMP_NSEC; n++) {\n"))                                  # no '/' between the arrival times
mk("U7", "U", "F-U3", lambda: edit(C, "    if (nominal) {\n        smp_print_compact(o);\n        return;\n    }\n",
                                   "    if (nominal || o[1].result == SMP_R_ARRIVED) {\n        smp_print_compact(o);\n        return;\n    }\n"))   # the deviation test weakened
for _i, (_nm, _old, _new) in enumerate([
        ("the release result", "    if (o->result != SMP_R_ARRIVED) {\n        return 0;\n    }\n", ""),
        ("fp_ok", "return j.fp_ok && j.join_ok", "return j.join_ok"),
        ("join_ok", "j.fp_ok && j.join_ok && j.stk_ok", "j.fp_ok && j.stk_ok"),
        ("stk_ok", "j.join_ok && j.stk_ok && j.hyp_b", "j.join_ok && j.hyp_b"),
        ("hyp_b", "j.stk_ok && j.hyp_b && j.hyp_c", "j.stk_ok && j.hyp_c"),
        ("hyp_c", "j.hyp_b && j.hyp_c\n", "j.hyp_b\n"),
        ("e_f_valid", "r->e_f_valid == 0u && r->l_f_valid == 0u", "r->l_f_valid == 0u"),
        ("l_f_valid", "r->e_f_valid == 0u && r->l_f_valid == 0u", "r->e_f_valid == 0u"),
        ("l_state", "r->l_f_valid == 0u && r->l_state != SMP_ST_FAULT", "r->l_f_valid == 0u")], 1):
    mk("UT%d" % _i, "U", "F-U3", (lambda o=_old, n=_new: edit(C, o, n)), desc="smp_nominal drops the term: " + _nm)


def pick(m):
    return (not ONLY) or m[0] in ONLY


def main():
    print("=== R0539 mutation runner: %d mutants (scratch %s) ===" % (len(M), W))
    fresh()
    rc, f, out = structural("")
    if rc != 0:
        print("ERROR: the unmutated copy fails the check (every part run): %s" % f); print(out[-3500:]); sys.exit(2)
    rc, f, out = unit()
    if rc != 0:
        print("ERROR: the unmutated copy fails the unit test: %s" % f); print(out[-3000:]); sys.exit(2)
    rc, out, m = filter_mutants()
    if rc != 0:
        print("ERROR: the unmutated copy fails the filter test or one of its mutants survives:\n" + out[-2500:]); sys.exit(2)
    rc, out = run([sys.executable, "-I", "-B", os.path.join(T, RULE), "--selftest"])
    if rc != 0:
        print("ERROR: the unmutated copy fails the sitting rule's self-test\n" + out[-2000:]); sys.exit(2)
    print("  unmutated copy: check F1-F10 rc 0 (every part run), unit test rc 0, filter test and its mutants (%s) rc 0, self-test rc 0" % (m.group(0) if m else "?"))
    killed = survived = 0
    for mid, kind, named, fn, kw in M:
        if ONLY and mid not in ONLY:
            continue
        fresh()
        fn()
        if kind == "S":
            rc, fails, out = structural(kw.get("skip", FAST))
            ok, detail = rc != 0, ",".join(fails)
            hit = any(n in fails for n in named.split(","))
        else:
            rc, fails, out = unit()
            ok, detail = rc != 0, ",".join(fails)
            hit = any(n in fails for n in named.split(","))
        nt = False
        if ok and not hit:
            ok, nt = False, True
            print("  [NOT-TARGETED] %-6s named %-5s failed: %s   <- NOT by the named rule: not a kill" % (mid, named, detail))
        if ok:
            killed += 1
            print("  [KILLED]   %-6s named %-5s failed: %s%s" % (mid, named, detail, ("   (%s)" % kw["desc"]) if kw.get("desc") else ""))
        else:
            survived += 1
            if not nt:
                print("  [SURVIVED] %-6s named %-5s  <- the check must be fixed" % (mid, named))
        sys.stdout.flush()
    # the filter's and the check script's own mutants (F6), as one group
    if not ONLY or "G6" in ONLY:
        fresh()
        rc, out, m = filter_mutants()
        if rc == 0 and m and int(m.group(2)) == 0:
            killed += 1
            print("  [KILLED]   G6     named F6    all of fpsimd_filter_test.sh --mutants (%s killed, %s survived, %s equivalent, stated)" % m.groups())
        else:
            survived += 1
            print("  [SURVIVED] G6     named F6    fpsimd_filter_test.sh --mutants:\n" + out[-1500:])
    shutil.rmtree(W, ignore_errors=True)
    print("%d mutant(s): %d killed, %d survived" % (killed + survived, killed, survived))
    sys.exit(1 if survived else 0)


main()
PYEOF
