#!/usr/bin/env bash
#
# R0535 (specs/secondary_release.md 5.6) - THE 53 MUTANTS: the structural check (tests/check_smp_release.sh) or the unit test
# (run_unit_tests.sh, which also runs check_log_grammar.sh on what the code printed) must FAIL on each.  R0532/R0534's pattern: a scratch
# copy of the tree, one change, run, require a non-zero exit, discard.
#
#   The unmutated copy must pass FIRST.  An edit whose anchor is not found is an ERROR of the runner (exit 2), never a pass.
#   For speed the structural check runs with SMP_SKIP_RUN=R18fire,R24run,R25run (each skip is printed by the check), except for the
#   mutants that target those parts (M30, M47: R18's scratch configures).  The unmutated run of check_smp_release.sh (outside this
#   runner) runs everything.
#   M9 is applied to BOTH `.balign 2048` lines of the vector section: see the comment at M9.
#
# Usage: bash mutate_smp.sh [repo-root]        (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
export MS_ROOT="${ROOT}"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["MS_ROOT"]
W = tempfile.mkdtemp(prefix="r0535_mut.")
T = os.path.join(W, "t")
HOSTDIR = "releases/R0535_Secondary_Release/tests/host"
DECLDIR = "releases/R0539_SMP_Flip/tests/host/declared"
C = "src/hal/rpi4/smp_rpi4.c"
S = "src/hal/rpi4/smp_entry.S"
LAY = "src/hal/rpi4/smp_layout.h"
MAIN = "src/hal/rpi4/main.c"
CM = "src/hal/rpi4/CMakeLists.txt"
GUARD = "tests/check_pmu_confinement.sh"
SYN = "tools/check_rpi4_driver_syntax.sh"
FAST = "R18fire,R24run,R25run"


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools", "firmware"):
        if os.path.isdir(os.path.join(ROOT, d)):
            shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    for f in ("tests/check_smp_release.sh", GUARD, "CMakeLists.txt"):
        shutil.copy(os.path.join(ROOT, f), os.path.join(T, f))
    shutil.copytree(os.path.join(ROOT, HOSTDIR), os.path.join(T, HOSTDIR))
    # R0539 (ADR-0078 D7.5 / Gate 2 C5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the scratch tree carries R0539's declared
    # hunks, or unflip() returns the file itself and R8 compares the hunk-bearing boot.S with the base (the unmutated copy would fail)
    shutil.copytree(os.path.join(ROOT, DECLDIR), os.path.join(T, DECLDIR))
    # [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b) = S2 (b): the baseline copies. Since R0542 the pins this runner's
    # check reads go through the pre-R0542 view (tests/r0542_frozen_view.py, R0542's declared patches) and since R0543 through a third layer (R0543's declared
    # patch); the module and the two declared directories are copied here (without them: ModuleNotFoundError: r0542_frozen_view). Nothing else of fresh() changes.
    shutil.copy(os.path.join(ROOT, "tests/r0542_frozen_view.py"), os.path.join(T, "tests/r0542_frozen_view.py"))
    # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.2: the fourth layer - R0546's declared
    # directory is copied too (tests/r0542_frozen_view.py takes R0546's patch off CMakeLists.txt first; without it the pre-R0542 view is None). Nothing else changes.]
    for _d in ("releases/R0542_Denise_Core1_Board/tests/host/declared", "releases/R0543_Cores_Default_Flip/tests/host/declared", "releases/R0546_Flip_Core/tests/host/declared", "releases/R0550_Presented_Area/tests/host/declared"):
        shutil.copytree(os.path.join(ROOT, _d), os.path.join(T, _d))


def edit(path, old, new, count=1):
    p = os.path.join(T, path)
    s = open(p).read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, path, old))
        sys.exit(2)
    open(p, "w").write(s.replace(old, new))


def run(cmd, env=None, timeout=900):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def structural(skiprun=FAST):
    env = {"SMP_ROOT": T, "SMP_GIT": ROOT, "SMP_SKIP_RUN": skiprun, "SMP_BUILD_DIR": ""}
    rc, out = run(["bash", os.path.join(T, "tests/check_smp_release.sh")], env)
    fails = sorted(set(re.findall(r"\[FAIL\] (R\d+\w?|cpp)", out)))
    if rc and not fails:
        fails.append("check-error")
    return rc, fails, out


def unit():
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "run_unit_tests.sh"), T, os.path.join(T, "src/hal/rpi4")])
    tf = sorted(set(re.findall(r"\[FAIL\]\s+(T\d+)", out)))
    if "does not compile" in out:
        tf.append("compile")
    if "did not finish in 20 s" in out:
        tf.append("timeout")
    if re.search(r"\[FAIL\] .*golden", out):
        tf.append("golden")
    if rc and not tf:
        tf.append("unit-failed")
    return rc, tf, out


def mutants():
    M = []

    def m(name, fn, expect, skiprun=FAST):
        M.append((name, fn, expect, skiprun))

    m("M1", lambda: edit(C, "    smp_dc_cvac(w);                                          /* c. to the PoC: the waiter reads Device */\n", ""), "R2, T1")
    m("M2", lambda: edit(C, "    smp_dsb_sy();\n    smp_sev();\n", "    smp_sev();\n"), "R2, T1")
    m("M3", lambda: edit(C, "    smp_dsb_sy();\n    smp_sev();\n", "    smp_sev();\n    smp_dsb_sy();\n"), "R2, T1")
    m("M4", lambda: edit(C, "    smp_sev();\n    for (;;) {", "    for (;;) {"), "R2, T1")
    m("M5", lambda: edit(C, '__asm__ volatile("dc civac, %1\\n\\tdsb sy\\n\\tldr %0, [%1]"', '__asm__ volatile("dsb sy\\n\\tldr %0, [%1]"'), "R3")
    m("M5b", lambda: edit(C, "static uint64_t smp_fetch(uintptr_t a) { smp_dc_civac(a); smp_dsb_sy(); return smp_rd64(a); }",
                          "static uint64_t smp_fetch(uintptr_t a) { smp_dsb_sy(); return smp_rd64(a); }"), "R3, T1")
    m("M6", lambda: edit(S, "    STEP_E  16\n", "    bl      mmu_enable\n    STEP_E  16\n"), "R4, R13")
    m("M7", lambda: edit(S, "    STEP_E  16\n", "    bl      uart0_puts\n    STEP_E  16\n"), "R4, R13")
    m("M8", lambda: edit(S, "smp_joined:", "    bl      smp_rpi4_release_all\nsmp_joined:"), "R4")
    # M9 (spec: "put the EL1 table at +0x80 (.balign 128 instead of 2048)"). Changing ONE of the two `.balign 2048` lines is an
    # EQUIVALENT mutant: the EL2 table is exactly 16 x 0x80 = 0x800 bytes, so the EL1 table lands on a 2 KiB boundary anyway, and the
    # section keeps 2 KiB alignment from the other line (the assembled object is byte-identical; Gate 3 notes, finding). Applied to BOTH,
    # the tables are only 128-aligned, which is the defect the mutant names.
    m("M9", lambda: edit(S, "    .balign 2048\n", "    .balign 128\n", 2), "R6")
    m("M9b", lambda: edit(S, "    .macro SMP_SLOT idx, handler\n    .balign 0x80\n", "    .macro SMP_SLOT idx, handler\n"), "R6")
    m("M10", lambda: edit(S, "    orr     x0, x0, #(3 << 20)\n", "    orr     x0, x0, #(1 << 20)\n"), "R10")
    m("M11", lambda: edit(S, "    bic     x0, x0, #(1 << 10)\n", ""), "R10")
    m("M12", lambda: edit(C, "        if (now - o->t0 >= tmo) {\n            o->result = SMP_R_TIMEOUT;\n            break;\n        }\n", ""), "R17, T3 (timeout)")

    def m13():
        # R0539 Gate 3: the anchor lost its trailing blank line - R0536 put '#ifdef AMINDS_SMP_BARRIER' right after this block (main.c), so the
        # runner had been stale since R0536; the mutant is the same (the release call moved before mmu_enable)
        blk = "#ifdef AMINDS_SMP\n    smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */\n#endif\n"
        edit(MAIN, blk, "")
        edit(MAIN, "#endif\n    mmu_enable();\n", "#endif\n" + blk + "    mmu_enable();\n")
    m("M13", m13, "R7")
    m("M13b", lambda: edit(C, '    if ((sctlr & 5u) != 5u) {                                /* M | C: mmu_enable must have run (I2) */\n'
                             '        uart0_puts("[SMP] refused: mmu-off sctlr_el1=");\n        smp_put_hex(sctlr, 16);\n        uart0_puts("\\n");\n'
                             '        return;\n    }\n', "    (void)sctlr;\n"), "T5")
    m("M14", lambda: edit(S, "    tbnz    x24, #6, 1f\n    orr     x24, x24, #0x40\n    msr     s3_1_c15_c2_1, x24\n    isb\n1:  mrs     x0, s3_1_c15_c2_1\n",
                          "    mov     x24, #0x40\n    msr     s3_1_c15_c2_1, x24\n    isb\n    mrs     x0, s3_1_c15_c2_1\n"), "R11")
    m("M15", lambda: edit(S, "    mov     x0, #0x80000000\n    msr     hcr_el2, x0\n", "    mrs     x0, hcr_el2\n    orr     x0, x0, #0x80000000\n    msr     hcr_el2, x0\n"), "R12")
    m("M16", lambda: edit(S, "    STEP_E  16\n", "    ldr     x1, =__bss_start\n    ldr     x2, =__bss_end\nsmp_m16_clear:\n    str     xzr, [x1], #8\n"
                                                 "    cmp     x1, x2\n    b.lo    smp_m16_clear\n    STEP_E  16\n"), "R13")
    m("M17", lambda: edit(S, "    add     x26, x20, #SMP_LATE_OFF\n", "    add     x26, x20, #SMP_LATE_OFF\n    str     x0, [x20, #SMP_E_STEP]\n"), "R9")
    m("M18", lambda: edit(S, "    str     x23, [x20, #SMP_E_ENTRY_X0]\n", "    str     x23, [x26, #SMP_E_ENTRY_X0]\n"), "R9")
    m("M19", lambda: edit(S, "    tlbi    vmalle1\n", "    dc      cisw, x0\n    tlbi    vmalle1\n"), "R5")
    # R0539 Gate 3: the anchors of M20/M21 follow R0536's '#ifdef AMINDS_SMP_BARRIER / #else' in smp_idle (the runner had been stale since R0536);
    # the mutants are the same (a sev / a wfi in the plain idle loop)
    m("M20", lambda: edit(S, "#else\n    wfe\n    ldr     x0, [x26, #SMP_L_WAKES]\n", "#else\n    sev\n    wfe\n    ldr     x0, [x26, #SMP_L_WAKES]\n"), "R14, R15")
    m("M21", lambda: edit(S, "#else\n    wfe\n    ldr     x0, [x26, #SMP_L_WAKES]\n", "#else\n    wfi\n    ldr     x0, [x26, #SMP_L_WAKES]\n"), "R14")
    m("M22", lambda: edit(S, "    bic     x0, x0, #4                       /* EVNTEN */\n    msr     cnthctl_el2, x0\n", "    msr     cnthctl_el2, x0\n"), "R12")
    m("M23", lambda: edit(S, "    add     x0, x0, #SMP_STACK_SIZE          /* this core's stack top, 16-byte aligned */\n", ""), "R19")
    m("M24", lambda: edit(C, "    for (n = 1u; n <= SMP_NSEC; n++) {\n        smp_wr64(SMP_STACK_BASE(n), SMP_CANARY);             /* canaries first */\n    }\n", ""), "T9")
    m("M25", lambda: edit(C, "        if (!f->valid) {\n            continue;\n        }\n",
                          "        if (!f->valid || (f->late & 2)) {\n            continue;\n        }\n        ((smp_fault_t *)f)->late |= 2;\n"), "T11")
    m("M26", lambda: edit(S, "smp_test_hvc:\n    hvc     #0\n    b       smp_halt\n#endif\n", "smp_test_hvc:\n    b       smp_halt\n#endif\n    hvc     #0\n"), "R15")
    m("M27", lambda: edit(S, "    mov     sp, x5\n", ""), "R6b")
    m("M28", lambda: edit(S, "    dsb     sy                               /* the fields above before the flag (B2.6.9) */\n", ""), "R22")

    def m29():
        edit(S, "    mrs     x5, spsr_el2\n    str     x15, [x1, #SMP_E_F_VEC]\n",
             "    mrs     x5, spsr_el2\n    mov     x6, #1\n    str     x6, [x1, #SMP_E_F_VALID]\n    str     x15, [x1, #SMP_E_F_VEC]\n")
        edit(S, "    dsb     sy\n    mov     x6, #1\n    str     x6, [x1, #SMP_E_F_VALID]\n", "    dsb     sy\n")
    m("M29", m29, "R21")
    m("M30", lambda: edit(CM, 'if(AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SMP)\n    message(FATAL_ERROR "R0535: AMINDS_SMP_FAULT_TEST=ON needs AMINDS_SMP=ON - the fault test lives in the secondary path (a stale option must not silently do nothing).")\nendif()\n', ""),
      "R18", "R24run,R25run")
    m("M31", lambda: edit("src/hal/rpi4/mmu.c", "    __asm__ volatile(\"msr sctlr_el1, %0\" :: \"r\"(sctlr) : \"memory\");\n    __asm__ volatile(\"isb\" ::: \"memory\");\n}\n",
                          "    __asm__ volatile(\"msr sctlr_el1, %0\" :: \"r\"(sctlr) : \"memory\");\n    __asm__ volatile(\"isb\" ::: \"memory\");\n}\n/* R0535 M31 */\n"), "R8")
    m("M32", lambda: edit(C, '#include "uart0.h"\n', '#include "uart0.h"\n#include "aminds/am_machine.h"\n'), "R1")
    m("M33", lambda: edit(GUARD, 'src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S src/hal/rpi4/smp_layout.h', 'src/hal/rpi4/boot.S src/hal/rpi4/smp_layout.h'), "R24")
    m("M50", lambda: edit(C, "static inline __attribute__((noreturn)) void smp_halt_forever(void)",
                          'static inline void smp_m50(void) { __asm__ volatile("msr mdcr_el2, xzr"); }\nstatic inline __attribute__((noreturn)) void smp_halt_forever(void)'), "R29")
    m("M33b", lambda: edit(GUARD, "every PMU register access is in am_pmu_rpi4.c, boot.S or smp_entry.S", "every PMU register access is in am_pmu_rpi4.c or boot.S"), "R24")
    m("M34", lambda: edit(CM, 'set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto")', 'set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "")'), "R18")
    m("M35", lambda: edit(C, "    o->spin = smp_fetch(w);                                  /* a. the pre-check */\n    if (o->spin != 0u) {\n"
                             "        o->result = SMP_R_SPIN_NONZERO;                      /*    no store, no sev */\n        return;\n    }\n", "    o->spin = 0u;\n"), "T2")
    m("M36", lambda: edit(C, "    g_smp.released = 1;\n", "    g_smp.released = 1;\n    smp_wr64((uintptr_t)&g_smp_rec[0], 0);\n"), "R16")
    m("M37", lambda: edit(LAY, "#define SMP_E_MIDR          0x18\n", "#define SMP_E_MIDR          0x20\n"), "R20")
    m("M38", lambda: edit("CMakeLists.txt", "add_test(NAME smp_release_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0535_Secondary_Release/tests/host/run_unit_tests.sh)\n", ""), "R23")
    m("M39", lambda: edit(SYN, 'echo "  freestanding syntax check: src/hal/rpi4/smp_rpi4.c (AMINDS_SMP)"\n$CC $FLAGS -DAMINDS_SMP=1 "$ROOT/src/hal/rpi4/smp_rpi4.c"\n', ""), "R25")
    m("M40", lambda: edit(LAY, "#define SMP_SCTLR_EL1_INIT  0x30D00800", "#define SMP_SCTLR_EL1_INIT  0x30D00801"), "R26")
    m("M41", lambda: edit(LAY, "#define SMP_SPSR_EL1H       0x3C5 ", "#define SMP_SPSR_EL1H       0x3C4 "), "R26")
    m("M42", lambda: edit(LAY, "#define SMP_SCTLR_MCI       0x1005 ", "#define SMP_SCTLR_MCI       0x1001 "), "R26")

    def m43():
        edit(LAY, "#define SMP_STACK_SHIFT     14\n", "#define SMP_STACK_SHIFT     15\n")
        edit(LAY, "#define SMP_STACK_SIZE      16384 ", "#define SMP_STACK_SIZE      32768 ")
    m("M43", m43, "R26")
    m("M44", lambda: edit(S, "    tbnz    x7, #2, smp_fault_el1_late       /* SCTLR_EL1.C: cacheable since the join */\n", ""), "R27")
    m("M45", lambda: edit(S, "    cbnz    x6, smp_halt\n", ""), "R28")
    m("M46", lambda: edit(S, "    STEP_E  15\n    mrs     x25, fpcr                        /* the on-silicon proof of D5 */\n\n    STEP_E  16\n",
                          "    STEP_E  15\n\n    STEP_E  16\n    mrs     x25, fpcr\n"), "R10")
    # R0539 (ADR-0078 D2, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the probe refusal's message now ends with the instruction to type; the anchor follows it
    m("M47", lambda: edit(CM, 'if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE)\n    message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - the probe clears .bss again at EL2 and is not a sitting configuration; the two instruments are not combined (No Magic: a combination nobody sits is not offered). R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF")\nendif()\n', ""),
      "R18", "R24run,R25run")
    m("M48", lambda: edit(C, '    __asm__ volatile("dc civac, %1\\n\\tdsb sy\\n\\tldr %0, [%1]" : "=r"(v) : "r"(a) : "memory");\n',
                          '    __asm__ volatile("dc civac, %0" :: "r"(a) : "memory");\n    __asm__ volatile("dsb sy" ::: "memory");\n'
                          '    __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(a) : "memory");\n'), "R3")
    m("M49", lambda: edit(C, "static __attribute__((noinline)) void smp_release_core(", "static void smp_release_core("), "R2")
    # ---- R0539 (ADR-0078 D7.2 / specs/smp_flip.md 5.4, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): one mutant per amended rule.
    # Each must be killed BY the rule it names (the runner checks that the named rule is among the failures; a kill by R8 alone does not count).
    BOOT = "src/hal/rpi4/boot.S"
    m("M51", lambda: edit(BOOT, "    mov     x0, #0x3C5\n", "    mov     x0, #0x3C4\n"), "R8")                   # boot.S edited outside the declared hunk
    m("M52", lambda: edit(BOOT, "    ldr     x0, =0x30D00800\n", "    msr     cpacr_el1, x0\n    ldr     x0, =0x30D00800\n"), "R10")       # a second msr cpacr_el1 in boot.S

    def m53():
        p = os.path.join(T, BOOT)
        t = open(p).read()
        a = t.index("#ifdef AMINDS_SMP\n")
        b = t.index("#endif\n", a) + len("#endif\n")
        open(p, "w").write(t[:a] + t[b:])
    m("M53", m53, "R10")                                                                                    # the boot.S hunk deleted
    m("M54", lambda: edit(MAIN, "    mmu_enable();\n", '    __asm__ volatile("msr cptr_el2, xzr");\n    mmu_enable();\n'), "R10")  # an msr cptr_el2 in main.c
    OPT = 'default ON since R0539 (ADR-0078 D1): release cores 1-3 into an idle loop with their own stacks, vectors and FP/SIMD, and enable core 0\'s FP/SIMD (OFF = the pre-R0539 images, byte for byte; the hash and probe images need OFF)" ON)'
    m("M55", lambda: edit(CM, OPT, OPT[:-3] + 'OFF)'), "R18", "R24run,R25run")                              # the option's default flipped back to OFF
    m("M56", lambda: edit(CM, ". R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF", ""), "R18", "R24run,R25run")   # the probe message loses its instruction
    # [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b): the anchor of M57 was stale since R0542 lifted the hash refusal's condition
    # (ADR-0081 D6.3) to `if(AMINDS_SMP AND NOT AMINDS_SMP_CORES)`; the text follows the file as it is today, the mutant is the same (the hash refusal deleted); the message also carries R0542's added sentence. Previous line kept:
    # m("M57", lambda: edit(CM, '    if(AMINDS_SMP)\n        message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2). R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF")\n    endif()\n', ""),
    m("M57", lambda: edit(CM, '    if(AMINDS_SMP AND NOT AMINDS_SMP_CORES)\n        message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2). R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF. R0542: or give -DAMINDS_SMP_CORES=ON (the cores hash image, ADR-0081 D6)")\n    endif()\n', ""),
      "R18", "R24run,R25run")                                                                               # the hash refusal deleted
    m("M58", lambda: edit(CM, "if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE)", "if(AMINDS_SUBSTRATE_PROBE)"), "R18", "R24run,R25run")   # the probe refusal unconditional: the explicit-OFF configure fails
    m("M59", lambda: edit(C, "    (void)smp_rd_fpcr();", "    (void)&smp_rd_fpcr;"), "T15")                              # core0_vectors without the fpcr read (T15 fails)

    def m60():
        edit(C, "    smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);\n    /* R0539 (ADR-0078 D3): the on-silicon proof", "    (void)smp_rd_fpcr();\n    smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);\n    /* R0539 (ADR-0078 D3): the on-silicon proof")
        edit(C, "    (void)smp_rd_fpcr();         /* a trap here", "    /* a trap here")
    m("M60", m60, "T15")                                                                                    # the fpcr read before the VBAR write
    return M


def main():
    print("=== R0535 mutants (scratch: %s) ===" % T)
    fresh()
    rc, fails, out = structural()
    rc2, tf, out2 = unit()
    print("unmutated: structural rc %d %s; unit rc %d %s" % (rc, fails, rc2, tf))
    if rc or rc2:
        print("ERROR: the unmutated tree must pass first\n" + out[-1500:] + out2[-800:])
        sys.exit(2)
    rows, unkilled = [], []
    for name, fn, expect, skiprun in mutants():
        fresh()
        fn()
        rc, fails, out = structural(skiprun)
        urc, tf, uout = unit()
        killers = list(fails) + ["unit:" + x for x in tf]
        # R0539 (ADR-0078 D7.5 / Gate 2 C5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): a mutant counts as killed only if a rule or test
        # it TARGETS (the tokens of `expect`) is among the failures; a kill by another rule alone (R8 on a boot.S constant, for instance) does not count.
        targets = set(re.findall(r"\b(R\d+[a-z]?|T\d+)\b", expect))
        hit = bool(targets & set(k.replace("unit:", "") for k in killers)) if targets else bool(killers)
        killed = bool(killers) and hit
        rows.append((name, killed, killers, expect))
        print("  %-5s %-8s killed by: %-46s (spec: %s)%s" % (name, "KILLED" if killed else ("NOT-TARGETED" if killers else "SURVIVED"), ", ".join(killers) or "-", expect,
                                                           "" if hit or not killers else "   <- NOT by the targeted rule"))
        if not killed:
            unkilled.append(name)
    print("%d mutants, %d killed, %d survived%s" % (len(rows), len(rows) - len(unkilled), len(unkilled), (": " + ", ".join(unkilled)) if unkilled else ""))
    sys.exit(1 if unkilled else 0)


try:
    main()
finally:
    shutil.rmtree(W, ignore_errors=True)
PYEOF
