#!/usr/bin/env bash
#
# R0536 (specs/barrier_instrument.md 5.2, 5.3) - THE MUTANTS: 59 structural (M1-M59) + M60 (Gate 3, R-BAR-X8COPY) and 19 unit/live (U1-U19).
# The structural check (tests/check_smp_barrier.sh) or the host tests (run_unit_tests.sh) must FAIL on each. R0535's pattern: a scratch copy
# of the tree, one change, run, require a non-zero exit and record which rules/tests failed, discard.
#
#   The unmutated copy must pass FIRST (structural and unit, live included). An edit whose anchor is not found is an ERROR of the runner
#   (exit 2), never a pass.
#   For speed the structural check runs with BAR_SKIP_RUN=B8run,B13fire (each skip printed by the check) except for the mutants that target the
#   refusals' configures (M39, M42), and with no SMP_BUILD_DIR: the object rules compile the scratch units themselves (B14 from an object
#   compiled with -fdata-sections). The unmutated runs of check_smp_barrier.sh outside this runner run everything.
#   Seam mutants (U1-U10, U15-U18) run the host tests with BAR_UNIT_SKIP_LIVE=1, except U15 (also the live warm-up); live mutants (U11-U14,
#   U19) need an aarch64 host and are reported SKIPPED, not killed, elsewhere. U19 is the harness's own lag (T11_LAG=2): a statistical kill,
#   tried up to five times.
#   Multi-site mutants, stated: M44 changes the definition AND smp_bar.h's extern (so that it compiles and B14 decides it); U5 drops the dead
#   mask in bar_shadow AND the dead test in bar_a_variant; U16 drops both MODE-switch to++; U6 keeps `want` referenced so -Werror does not decide it.
#
# Usage: bash mutate_smp_bar.sh [repo-root] [id ...]     (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export MB_ROOT="${ROOT}"
export MB_ONLY="$*"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile, platform

ROOT = os.environ["MB_ROOT"]
ONLY = set(os.environ.get("MB_ONLY", "").split())
W = tempfile.mkdtemp(prefix="r0536_mut.")
T = os.path.join(W, "t")
HOSTDIR = "releases/R0536_Barrier_Instrument/tests/host"
DECLDIR = "releases/R0539_SMP_Flip/tests/host/declared"
S = "src/hal/rpi4/smp_bar.c"
H = "src/hal/rpi4/smp_bar.h"
WK = "src/hal/rpi4/smp_bar_worker.S"
E = "src/hal/rpi4/smp_entry.S"
G = "src/hal/rpi4/guest.c"
MN = "src/hal/rpi4/main.c"
PC = "src/hal/rpi4/am_pmu_rpi4.c"
CM = "src/hal/rpi4/CMakeLists.txt"
FAST = "B8run,B13fire"
LIVE = platform.machine() == "aarch64"


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools", "firmware", "reference"):
        if os.path.isdir(os.path.join(ROOT, d)):
            shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    for f in ("tests/check_smp_barrier.sh", "tests/check_pmu_confinement.sh", "tests/check_smp_release.sh", "tests/check_component_observation.sh",
              "CMakeLists.txt"):
        shutil.copy(os.path.join(ROOT, f), os.path.join(T, f))
    shutil.copytree(os.path.join(ROOT, HOSTDIR), os.path.join(T, HOSTDIR))
    # R0539 (ADR-0078 D7.5 / Gate 2 C5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the scratch tree carries R0539's declared hunks,
    # or unflip() returns the file itself and B11/B12 compare the hunk-bearing files with the base (the unmutated copy would fail)
    shutil.copytree(os.path.join(ROOT, DECLDIR), os.path.join(T, DECLDIR))
    # [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b) = S2 (b): the baseline copies. Since R0542 the pins this runner's
    # check reads go through the pre-R0542 view (tests/r0542_frozen_view.py, R0542's declared patches) and since R0543 through a third layer (R0543's declared
    # patch); the module and the two declared directories are copied here (without them: ModuleNotFoundError: r0542_frozen_view). Nothing else of fresh() changes.
    shutil.copy(os.path.join(ROOT, "tests/r0542_frozen_view.py"), os.path.join(T, "tests/r0542_frozen_view.py"))
    # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.2: the fourth layer - R0546's declared
    # directory is copied too (tests/r0542_frozen_view.py takes R0546's patch off CMakeLists.txt first; without it the pre-R0542 view is None). Nothing else changes.]
    # [Amended by ADR-0058 Amendment A4 (R0554), RATIFIED by Francesco 2026-11-08 ("0554 A4: ratifico; R3 a."), A4.5 item 2: R0554's declared directory is copied too
    # (check_smp_barrier.sh B12 reverse-applies R0554's pinned config.txt hunk; without it the unmutated copy fails B12). Nothing else changes.]
    for _d in ("releases/R0542_Denise_Core1_Board/tests/host/declared", "releases/R0543_Cores_Default_Flip/tests/host/declared", "releases/R0546_Flip_Core/tests/host/declared", "releases/R0550_Presented_Area/tests/host/declared",
               "releases/R0554_Sharp_Presentation/tests/host/declared",
               # [2026-11-25, after R0568's freeze (releases/R0568_USB_Enumeration/docs/gate5_freeze.md, section 6): the frozen view
               #  (tests/r0542_frozen_view.py) has read R0555's, R0558's, R0562's and R0564's declared directories since those releases, but this
               #  runner never copied them, so its unmutated copy failed B11 on main since R0555 (found by R0568's integration trial, identical on
               #  main before the merge). The four are copied here as mutate_default_flip.sh already copies them. Nothing else changes.
               #  Fixed, not worked around.]
               "releases/R0555_Spooky_Real_Time/tests/host/declared",
               "releases/R0558_Spooky_Core0/tests/host/declared",
               # [Amended by ADR-0041 A1 (R0559), RATIFIED by Francesco 2026-11-15: R0559's declared directory is copied too (the eighth layer of the pre-R0542
               #  view takes A1's patch of main.c and mmu.h off first; without it the unmutated copy fails B11 and B12). Nothing else changes.]
               "releases/R0559_Lazy_Audio/tests/host/declared",
               # [Amended by ADR-0023 A2 (R0563), RATIFIED by Francesco 2026-11-18: R0563's declared directory is copied too (the ninth layer of the
               #  pre-R0542 view takes A2's patch of main.c and mmu.h off first; without it the unmutated copy fails B11 and B12). Nothing else changes.]
               "releases/R0562_Core0_HAL/tests/host/declared",
               "releases/R0563_Eon_Interrupt_Sampling/tests/host/declared",
               "releases/R0564_Disk_Menu/tests/host/declared",
               # [Amended by R0565 (ADR-0011 A1, ADR-0087, ADR-0040 A1), RATIFIED by Francesco 2026-11-22: R0565's declared directory is copied
               #  too (the eleventh layer of the pre-R0542 view takes R0565's patch of main.c and mmu.h off first). Nothing else changes.]
               "releases/R0565_Games_Corrections/tests/host/declared",
               # [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"): R0567's declared directory is copied
               #  too (the twelfth layer of the pre-R0542 view, and CD1, take R0567's patches of mmu.c, main.c and the board CMakeLists off first).
               #  Found by R0567 Gate 3's first full verify (the unmutated copy failed CD1). Nothing else changes.]
               "releases/R0567_USB_Board_Probe/tests/host/declared",
               # [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): R0570's declared directory is
               #  copied too (the thirteenth layer of the pre-R0542 view takes R0570's patch of the board CMakeLists off first; without it the
               #  unmutated copy fails B11). Found by R0570 Gate 3 reading every runner that copies R0567's directory. Nothing else changes.]
               "releases/R0570_External_Drives_Profile/tests/host/declared",
               # [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24: R0571's declared directory is copied too (the fourteenth layer of the
               #  pre-R0542 view and CD1's twelfth take R0571's board CMakeLists patch off first). Nothing else changes.]
               "releases/R0571_External_Drives_Board/tests/host/declared",
               # [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"): R0568's declared directory is copied
               #  too (the thirteenth layer of the pre-R0542 view, and CD1, take R0568's patches of mmu.c, main.c, the board CMakeLists and
               #  check_smp_release.sh off first). Nothing else changes.]
               "releases/R0568_USB_Enumeration/tests/host/declared",
               # [Amended by R0572 (ADR-0086 A3, ADR-0091 A1), RATIFIED by Francesco 2026-11-25: R0572's declared directory is copied too (the sixteenth layer of the pre-R0542 view). Nothing else changes.]
               "releases/R0572_External_Drives_Menu/tests/host/declared",
               # [Amended by R0573 (ADR-0093), RATIFIED by Francesco 2026-11-29 at R0573 Gate 3 ("a: ratifico tutte (Recommended)", the dated notes, spec section 21): the seventeenth layer's declared directory is copied too, as the runner of R0543's. Nothing else changes.]
               "releases/R0573_USB_Keyboard/tests/host/declared",
               # [Amended by R0574 (ADR-0090 A4, ADR-0093 A1), RATIFIED by Francesco 2026-11-26; a dated note of R0574 Gate 3, 2026-11-29: the eighteenth layer's declared directory is copied too (the frozen view and CD1 take R0574's board CMakeLists patch off first). Nothing else changes.]
               "releases/R0574_USB_Mouse_Joystick/tests/host/declared",
               # [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); a dated note of R0576 Gate 3, 2026-12-01: the nineteenth layer's declared directory is copied too (the frozen view and CD1 take R0576's board CMakeLists patch off first). Found by R0576 Gate 3's verify (attempt 1: the unmutated copy failed CD1). Nothing else changes.]
               "releases/R0576_USB_Other_Pads/tests/host/declared",
               # [Amended by R0577 (ADR-0090 A6, ADR-0091 A2, ADR-0086 A6), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); a dated note of R0577 Gate 3, 2026-12-02: the twentieth layer's declared directory is copied too (the frozen view and CD1 take R0577's board CMakeLists and main.c patches off first; R0576's verify attempt 1 found the same for its own). Nothing else changes.]
               "releases/R0577_USB_Default_Switch/tests/host/declared",
               # [Amended by R0578 (ADR-0090 A7, ADR-0093 A3, ADR-0034 A3), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); a dated note of R0578 Gate 3, 2026-12-03: the twenty-first layer's declared directory is copied too (the frozen view and CD1 take R0578's board CMakeLists patch off first). Found by R0578 Gate 3's sweep (the unmutated copy failed CD1). Nothing else changes.]
               "releases/R0578_USB_Two_Players/tests/host/declared",
               # [Amended by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0579 Gate 3, 2026-12-04: the twenty-second layer's declared directory is copied too
               #  (the frozen view takes R0579's main.c, am_fb_rpi4.c and am_fb_rpi4.h patches off first; without it the unmutated copy fails check_smp_barrier.sh B11). Found by R0579 Gate 3's verify
               #  (attempt 1, b74962b5: R0543's runner stopped on the unmutated copy). Nothing else changes.]
               "releases/R0579_Visible_Area/tests/host/declared",
               # [Amended by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"); AMENDED BY NAME at R0581 Gate 3, 2026-12-06: the
               #  twenty-third layer's declared directory is copied too (the frozen view takes R0581's am_fb_rpi4.c, am_fb_rpi4.h, main.c and config.txt patches off first; without it the unmutated
               #  copy fails check_smp_barrier.sh B11 and B12). Found by R0581 Gate 3's development verify pass (R0543's runner, [518], the same copy list). Nothing else changes.]
               "releases/R0581_Full_Height/tests/host/declared",
               # [Amended by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0582 Gate 3, 2026-12-07 (specs/clean_core2.md
               #  CC-15.12 row 10): the twenty-fourth layer's declared directory is copied too (the frozen view takes R0582's am_fb_rpi4.c, am_fb_rpi4.h and main.c patches off first). Nothing else changes.]
               "releases/R0582_Clean_Core2/tests/host/declared",
               # [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08 ("a: ratifico (Recommended)"; form B); AMENDED BY NAME at R0583 Gate 3, 2026-12-08: the twenty-fifth layer's
               #  declared directory is copied too (the frozen view and CD1 take R0583's board CMakeLists patch off first; without it the unmutated copy fails CD1). Found by R0583 Gate 3's
               #  development pass over the verify recipe (R0543's runner stopped on the unmutated copy). Nothing else changes.]
               "releases/R0583_NEON_Paths/tests/host/declared",
               # [Amended by ADR-0049 Amendment A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0587 Gate 3, 2026-12-13 (specs/spec.md AB-3.1, Gate 2 finding 1): the
               #  twenty-sixth layer's declared directory is copied too (the frozen view takes R0587's config.txt patch off first; without it the unmutated copy fails check_smp_barrier.sh B12 and the
               #  runner stops). Nothing else changes.]
               "releases/R0587_ARM_Boost/tests/host/declared",
               # [R0586's merge of main, 2026-12-13 (R0587 frozen and merged first, 65bf8d65): R0587's layer (config.txt) is the twenty-sixth; R0586's below becomes the
               #  TWENTY-SEVENTH. Both directories are copied; the two patch disjoint files, so their order changes no byte. Nothing else changes.]
               # [Amended by ADR-0035 Amendment A1 (R0586), RATIFIED by Francesco 2026-12-12 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0586 Gate 3, 2026-12-12 (CC-51): the
               #  twenty-sixth layer's declared directory is copied too (the frozen view takes R0586's main.c and mmu.h patches off first; without it the unmutated copy fails
               #  check_smp_barrier.sh B11 and B12). Found by R0586 Gate 3's full host ctest (R0543's runner stopped on the unmutated copy). Nothing else changes.]
               "releases/R0586_CPU_Prefetch_Queue/tests/host/declared",
               # [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0589 Gate 3, 2026-12-14: the twenty-eighth layer's declared
               #  directory is copied too (the frozen view and CD1 take R0589's board CMakeLists patch off first; without it the unmutated copy fails CD1). R0583's precedent. Nothing else changes.]
               # [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"): the twenty-ninth layer's declared directory is copied too (the frozen view takes R0592's patches off first; without it the unmutated copy fails). R0589's precedent. Nothing else changes.]
               "releases/R0589_Unpaced_Capacity/tests/host/declared",
               "releases/R0592_Kickstart_From_SD/tests/host/declared"):
        shutil.copytree(os.path.join(ROOT, _d), os.path.join(T, _d))


def edit(path, old, new, count=1):
    p = os.path.join(T, path)
    s = open(p).read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, path, old))
        sys.exit(2)
    open(p, "w").write(s.replace(old, new))


def resub(path, rx, repl, flags=re.S):
    p = os.path.join(T, path)
    s = open(p).read()
    s2, n = re.subn(rx, repl, s, count=1, flags=flags)
    if n != 1:
        print("ERROR (runner, not a pass): pattern not found in %s: %s" % (path, rx))
        sys.exit(2)
    open(p, "w").write(s2)


def append(path, text):
    with open(os.path.join(T, path), "a") as f:
        f.write(text)


def run(cmd, env=None, timeout=900):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def structural(skiprun=FAST):
    env = {"BAR_ROOT": T, "BAR_GIT": ROOT, "BAR_SKIP_RUN": skiprun, "SMP_BUILD_DIR": "", "BAR_KSMP_BUILD_DIR": ""}
    rc, out = run(["bash", os.path.join(T, "tests/check_smp_barrier.sh")], env)
    fails = sorted(set(re.findall(r"\[FAIL\] (B\d+)", out)), key=lambda x: int(x[1:]))
    if rc and not fails:
        fails.append("check-error")
    return rc, fails, out


def unit(live, extra=None):
    env = {} if live else {"BAR_UNIT_SKIP_LIVE": "1"}
    env.update(extra or {})
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "run_unit_tests.sh"), T, os.path.join(T, "src/hal/rpi4")], env)
    tf = sorted(set(re.findall(r"\[FAIL\]\s+(T\d+)", out)), key=lambda x: int(x[1:]))
    if "does not compile" in out:
        tf.append("compile")
    if "did not finish in 20 s" in out:
        tf.append("timeout")
    if "does not build" in out:
        tf.append("live-build")
    if rc and not tf:
        tf.append("unit-error")
    return rc, tf, out


WAKE_ANCHOR = "    isb\n    mrs     x18, cntpct_el0"
SUBS = "    subs    x4, x12, x21"
TP = "    ldr     x21, [x8, #BAR_P_TPUB]\n"
A0L = "    ldr     x25, [x8, #BAR_P_A0]\n"
HOOK_ANCHOR = "    if (!g_bar.b_on) {\n        return;\n    }\n    cls = k_sched"

# (id, kind, named killer, edit function)
M = []


def mk(i, kind, named, fn, **kw):
    M.append((i, kind, named, fn, kw))


# ---- structural
mk("M1", "S", "B1", lambda: edit(S, '#include "smp_bar.h"\n', '#include "smp_bar.h"\n#include "aminds/am_machine.h"\n'))
mk("M2", "S", "B1", lambda: edit(H, '#include "smp_layout.h"\n', '#include "smp_layout.h"\n#include "aminds/am_denise.h"\n'))
mk("M3", "S", "B2", lambda: edit(WK, WAKE_ANCHOR, "    bl      uart0_puts\n" + WAKE_ANCHOR))
mk("M4", "S", "B2", lambda: edit(WK, WAKE_ANCHOR, "    sev\n" + WAKE_ANCHOR))
mk("M5", "S", "B2", lambda: edit(WK, WAKE_ANCHOR, "    msr     daifclr, #2\n" + WAKE_ANCHOR))
mk("M6", "S", "B2", lambda: edit(WK, WAKE_ANCHOR, "    mrs     x0, pmccntr_el0\n" + WAKE_ANCHOR))
mk("M7", "S", "B2", lambda: edit(WK, WAKE_ANCHOR, "    stxr    w3, x0, [x10]\n" + WAKE_ANCHOR))
mk("M8", "S", "B3", lambda: edit(WK, WAKE_ANCHOR, "    str     x0, [x9]\n" + WAKE_ANCHOR))
mk("M9", "S", "B3", lambda: edit(WK, "    BW_STREAM\n    b       bw_ack\nbw_miss:", "    BW_STREAM\n    str     x0, [x14]\n    b       bw_ack\nbw_miss:"))
mk("M10", "S", "B3", lambda: edit(WK, "    add     x17, x4, x16\n", "    add     x17, x4, x16\n    str     x0, [x11]\n"))
mk("M50", "S", "B3", lambda: edit(WK, "    str     x17, [x10, #BAR_A_CHK]", "    mov     x10, x14\n    str     x17, [x10, #BAR_A_CHK]"))
mk("M11", "S", "B4", lambda: edit(WK, "    ldaxr   x1, [x9]", "    ldxr    x1, [x9]"))
mk("M12", "S", "B4", lambda: edit(WK, "bw_wait_spin:\n    ldar    x1, [x9]", "bw_wait_spin:\n    ldr     x1, [x9]"))
mk("M13", "S", "B4", lambda: edit(WK, "    b.eq    bw_wait_dmb\n    dmb     ish\n", "    b.eq    bw_wait_dmb\n"))
mk("M14", "S", "B4", lambda: edit(WK, "    b.ne    bw_got\n    wfe\n    BW_WAKE\n    b       bw_wait_mon", "    b.ne    bw_got\n    BW_WAKE\n    b       bw_wait_mon"))


def m15():
    edit(WK, "    str     x17, [x10, #BAR_A_CHK]           /* line 1 */\n", "")
    edit(WK, "    stlr    x0, [x10]                        /* line 0, once */\n",
         "    stlr    x0, [x10]                        /* line 0, once */\n    str     x17, [x10, #BAR_A_CHK]\n")


mk("M15", "S", "B5", m15)
mk("M16", "S", "B5", lambda: edit(WK, "    stlr    x0, [x10]", "    str     x0, [x10]"))


def m17():
    pay = "    bar_str(pb + BAR_P_CMD, cmd);\n    bar_str(pb + BAR_P_A0, a0);\n    bar_str(pb + BAR_P_TPUB, bar_cnt());\n"
    edit(S, pay + "    if (mode == BAR_MODE_DMB) {", "    if (mode == BAR_MODE_DMB) {")
    edit(S, "        bar_stlr(c + BAR_C_SEQ, seq);\n    }\n}\n", "        bar_stlr(c + BAR_C_SEQ, seq);\n    }\n" + pay + "}\n")


mk("M17", "S", "B6", m17)
mk("M18", "S", "B6", lambda: edit(S, "        bar_dmb_ish();\n        bar_str(c + BAR_C_SEQ, seq);", "        bar_str(c + BAR_C_SEQ, seq);"))
mk("M19", "S", "B6", lambda: edit(S, "    bar_dsb_ish();                        /* DDI 0487 D1.7.1.5: a DSB before any SEV */\n", ""))
mk("M20", "S", "B6", lambda: edit(S, HOOK_ANCHOR, "    if (!g_bar.b_on) {\n        return;\n    }\n    __asm__ volatile(\"sev\" ::: \"memory\");\n    cls = k_sched"))
mk("M51", "S", "B6", lambda: edit(S, "static __attribute__((noinline, noclone)) void bar_sev_publish", "static __attribute__((noinline)) void bar_sev_publish"))
mk("M21", "S", "B7", lambda: edit(S, HOOK_ANCHOR, "    if (!g_bar.b_on) {\n        return;\n    }\n    __atomic_fetch_add(&g_bar.dead, 1u, __ATOMIC_SEQ_CST);\n    cls = k_sched"))
mk("M22", "S", "B7", lambda: edit(S, HOOK_ANCHOR, "    if (!g_bar.b_on) {\n        return;\n    }\n    (void)__atomic_exchange_n(&g_bar.dead, 0u, __ATOMIC_SEQ_CST);\n    cls = k_sched"))
mk("M23", "S", "B8", lambda: edit(S, HOOK_ANCHOR, "    if (!g_bar.b_on) {\n        return;\n    }\n    { uint64_t v_; __asm__ volatile(\"mrs %0, pmccntr_el0\" : \"=r\"(v_)); (void)v_; }\n    cls = k_sched"))
# [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b): the anchor was found twice since R0542 added the K image's own copy of
# am_pmu_rpi4_cycles_sync (under AM_CORES_SWITCH); the mutant targets the barrier image's copy, so the anchor now carries the comment that precedes that copy alone
# ("Compiled only under AMINDS_SMP_BARRIER; every PMU access stays here. */" and the function head). The mutant itself is unchanged. Previous line kept:
#   mk("M24", "S", "B8", lambda: edit(PC, '"isb\\n\\tmrs %0, pmccntr_el0\\n\\tisb"', '"mrs %0, pmccntr_el0\\n\\tisb"'))
_M24 = 'Compiled only under AMINDS_SMP_BARRIER; every PMU access stays here. */\nuint64_t am_pmu_rpi4_cycles_sync(void)\n{\n    uint64_t v;\n\n    __asm__ volatile('
mk("M24", "S", "B8", lambda: edit(PC, _M24 + '"isb\\n\\tmrs %0, pmccntr_el0\\n\\tisb"', _M24 + '"mrs %0, pmccntr_el0\\n\\tisb"'))


def m25():
    edit(PC, "#ifdef AMINDS_SMP_BARRIER\n/* R0536 (ADR-0075 D9)", "/* R0536 (ADR-0075 D9)")
    edit(PC, "#endif\nint am_pmu_rpi4_begin(void)", "int am_pmu_rpi4_begin(void)")


mk("M25", "S", "B8", m25)
HOOKCALL = "                smp_bar_boundary(watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u);\n"
mk("M26", "S", "B9", lambda: edit(G, HOOKCALL, HOOKCALL + HOOKCALL))
mk("M27", "S", "B9", lambda: edit(G, "smp_bar_boundary(watch.serial,", "smp_bar_boundary(m->timing.cck,"))
mk("M28", "S", "B9", lambda: resub(G, r"(                am_pmu_rpi4_poll\(\);\n)(#ifdef AMINDS_SMP_BARRIER\n.*?smp_bar_boundary\([^\n]*\n#endif\n)", r"\2\1"))
PARTA = "#ifdef AMINDS_SMP_BARRIER\n    smp_bar_part_a(pmu_ok);"
INIT = "    if (am_machine_init(m) != AM_OK) {\n        uart0_puts(\"[R0449 KS] [FAIL] am_machine_init\\n\");\n        return 4;\n    }\n"
# R0539 Gate 3: R0537 put its '#ifdef AMINDS_LINE_PROFILE' wrapper between part A and am_machine_init (guest.c), so the pattern follows it; the mutant is
# the same (part A moved after am_machine_init). The runner had been stale since R0537.
# R0541 (ADR-0080 D1.1; ADR-0079 D6.3): R0541's commit 1 deleted the '#ifdef AMINDS_LINE_PROFILE' wrapper again, so part A is once more directly before
# am_machine_init and the anchor drops the wrapper; the mutant is the same (part A moved after am_machine_init).
# [2026-11-25, after R0568's freeze: R0571 (ADR-0092 D3.2) put its '#ifdef AM_EXT_DRIVES ... #else' composition between part A and
#  am_machine_init (guest.c), so the pattern follows it to the block's '#endif', as R0539 did for R0537's wrapper; the mutant is the same (part A
#  moved after the machine's initialisation). The runner had been stale since R0571 (and its copy list since R0555, above). Fixed, not worked around.]
# [R0592 (ADR-0097, RATIFIED by Francesco 2026-12-15 "a: ratifico (Recommended)"; spec KS-6.3): the no-ROM defence block (`if (g_ks_rom == NULL) {...}`) sits between part A and the
#  composition, so the pattern follows it as it followed R0537's wrapper and R0571's block; the mutant is the same (part A moved after the machine's initialisation). Fixed where it lives.]
mk("M29", "S", "B9", lambda: resub(G, r"(#ifdef AMINDS_SMP_BARRIER\n    smp_bar_part_a\(pmu_ok\);[^\n]*\n#endif\n)(    /\* R0592 \(KS-6\.3\)[^\n]*\n    if \(g_ks_rom == NULL\) \{\n[^\n]*\n        return 4;\n    \}\n)(#ifdef AM_EXT_DRIVES\n[\s\S]*?#else\n" + re.escape(INIT) + "#endif\n)", r"\2\3\1"))


def m30():
    edit(MN, "#ifdef AMINDS_SMP_BARRIER\n    {   /* R0536 (ADR-0075 D12)", "#ifdef AMINDS_SMP\n#ifdef AMINDS_SMP_BARRIER\n    {   /* R0536 (ADR-0075 D12)")
    edit(MN, "        smp_bar_register_ring(&ring);\n    }\n#endif\n", "        smp_bar_register_ring(&ring);\n    }\n#endif\n#endif\n")


mk("M30", "S", "B10", m30)
mk("M31", "S", "B10", lambda: edit(MN, "sizeof(am_den_record_t), 0u, 0u, 0u };", "sizeof(am_den_record_t), offsetof(am_den_record_t, pa_n), 0u, 0u };"))
mk("M32", "S", "B10", lambda: edit(MN, "    smp_bar_status_field();     /* R0536", "    smp_bar_status_field();\n    smp_bar_status_field();     /* R0536"))
mk("M33", "S", "B11", lambda: edit(MN, "        smp_bar_register_ring(&ring);\n    }\n#endif\n", "        smp_bar_register_ring(&ring);\n    }\n#endif\n    __asm__ volatile(\"nop\");\n"))
mk("M34", "S", "B11", lambda: append("src/hal/rpi4/boot.S", "#ifdef AMINDS_SMP_BARRIER\n#endif\n"))
mk("M35", "S", "B11", lambda: edit(E, "#else\n    wfe\n    ldr     x0, [x26, #SMP_L_WAKES]\n    add     x0, x0, #1\n    str     x0, [x26, #SMP_L_WAKES]\n    b       smp_idle\n#endif", "#else\n#endif"))
mk("M36", "S", "B12", lambda: append("src/hal/rpi4/smp_layout.h", "/* edited */\n"))
# R0539 Gate 3: am_bus.c became R0537's declared exception of B12 (the runner had been stale since R0537); the mutant now edits another machine file
# R0541 Gate 4: M37 is an EXPECTED SURVIVOR on R0541's tree, pending Francesco's decision on B12. B12 was narrowed in R0541 to exclude nine src/machine and
# include/aminds files (ADR-0080); the replacing instrument, CS7 (off_preprocessed_identity.sh), compares the OFF PREPROCESSED text, which does not see comments, so a
# comment appended to am_denise.c is no longer seen by any check. Not retargeted, not hidden.
# R0541 Gate 5 (2026-10-11): Francesco ACCEPTED the narrowing ("R0541 Gate 4: 1 accetto, 2 accetto, 3 registra"): M37 is an ACCEPTED SURVIVOR on R0541's tree and
# on every later tree where B12 keeps the narrowing. The runner is NOT changed: it still prints [SURVIVED] M37 and exits 1, because its exit code counts every
# survivor. READ THE VERDICT as: exit 1 with exactly one survivor, M37, and 84 of 85 killed, is the expected result; any other survivor, a [NOT-TARGETED] line or an
# exit 2 is a defect. (Precedent: R0532's mutate_window_code.sh declares M-4 and M-8 equivalent and counts them apart.)
mk("M37", "S", "B12", lambda: append("src/machine/am_denise.c", "/* edited */\n"))
mk("M38", "S", "B13", lambda: resub(CM, r'(option\(AMINDS_SMP_BARRIER "[^"]*"\s+)OFF\)', r"\1ON)"))
mk("M39", "S", "B13", lambda: resub(CM, r"if\(AMINDS_SMP_BARRIER AND AMINDS_SMP_FAULT_TEST\)\n[^\n]*\nendif\(\)\n", ""), fire=True)
mk("M40", "S", "B13", lambda: edit(CM, '    set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")\n', ""))
mk("M41", "S", "B13", lambda: edit(CM, '    set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")\nendif()\n',
                                   '    set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")\nendif()\ntarget_sources(aminds_rpi4_boot PRIVATE smp_bar.c)\n'))
mk("M42", "S", "B13", lambda: resub(CM, r"if\(AMINDS_SMP_BARRIER AND NOT AMINDS_KICKSTART_ROM\)\n[^\n]*\nendif\(\)\n", ""), fire=True)
mk("M43", "S", "B14", lambda: edit(S, "smp_bar_cell_t g_bar_ctl[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));", "smp_bar_cell_t g_bar_ctl[SMP_NSEC]  __attribute__((aligned(64)));"))


def m44():
    edit(S, "smp_bar_cell_t g_bar_ack[SMP_NSEC]  __attribute__", "smp_bar_cell_t g_bar_ack[SMP_NSEC + 1]  __attribute__")
    edit(H, "g_bar_ack[SMP_NSEC];", "g_bar_ack[SMP_NSEC + 1];")


mk("M44", "S", "B14", m44)
mk("M45", "S", "B15", lambda: edit(S, "k_sched[BAR_PERIOD] = { A_, A_, A_, B_,", "k_sched[BAR_PERIOD] = { B_, A_, A_, A_,"))
mk("M46", "S", "B15", lambda: resub(S, r"#define BAR_TAINT       32u", "#define BAR_TAINT       16u"))
mk("M47", "S", "B15", lambda: edit(WK, "    add     x8, x9, #BAR_C_PAY\n", "    add     x8, x9, #0x40\n"))
mk("M52", "S", "B15", lambda: resub(MN, r"        _Static_assert\(sizeof g_machine\.den_rec\[0\]\.serial == 8u[^\n]*\n", ""))
mk("M53", "S", "B15", lambda: resub(WK, r"    ldrh    w0, \[x14, x0\]", "    ldr     w0, [x14, x0]"))
mk("M48", "S", "B16", lambda: edit(S, '" bar: A="', '" bar:A="'))
mk("M49", "S", "B17", lambda: edit(S, HOOK_ANCHOR, "    if (!g_bar.b_on) {\n        return;\n    }\n    { unsigned den_serial = 0u; (void)den_serial; }\n    cls = k_sched"))
BWK = "    b       smp_bar_worker                   /* ADR-0075 D8"
mk("M54", "S", "B18", lambda: edit(E, BWK, "    bl      smp_core0_fatal\n" + BWK))
mk("M55", "S", "B18", lambda: edit(E, BWK, "    str     x0, [x9]\n" + BWK))


def m56():
    edit(WK, TP, "")
    edit(WK, SUBS, "    and     x2, x27, #1\n    add     x8, x9, #BAR_C_PAY\n    add     x8, x8, x2, lsl #BAR_C_PAY_SH\n    ldr     x21, [x8, #BAR_P_TPUB]\n" + SUBS)


mk("M56", "S", "B19", m56)
mk("M57", "S", "B19", lambda: edit(WK, "    and     x2, x1, #1 ", "    mov     x2, #0     "))
mk("M58", "S", "B19", lambda: edit(WK, SUBS, "    ldr     x21, [x9, #(BAR_C_PAY + BAR_P_TPUB)]\n" + SUBS))
mk("M59", "S", "B19", lambda: edit(WK, SUBS, "    mov     x3, x9\n    ldr     x7, [x3, #(BAR_C_PAY + BAR_P_TPUB)]\n" + SUBS))


def m60():   # R-BAR-X8COPY (Gate 3): the probe ADR-0075 D8.2 discloses - a copy of x8 after the payload loads, used for a later load
    edit(WK, A0L, A0L + "    mov     x20, x8\n")
    edit(WK, SUBS, "    ldr     x7, [x20, #BAR_P_TPUB]\n" + SUBS)


mk("M60", "S", "B19", m60)

# ---- unit and live
mk("U1", "U", "T1", lambda: edit(S, "const uint64_t edge = (uint64_t)i << s->sh;", "const uint64_t edge = (uint64_t)(i + 1u) << s->sh;"))
mk("U2", "U", "T3", lambda: edit(S, "        if ((int32_t)((uint32_t)v - (uint32_t)want) >= 0) {\n            break;", "        if ((int64_t)(v - want) >= 0) {\n            break;"))
mk("U3", "U", "T7", lambda: edit(S, "#define BAR_TAINT       32u", "#define BAR_TAINT       31u"))
mk("U4", "U", "T7", lambda: edit(S, "const unsigned wm = (cls == BAR_CLS_K1) ? bar_lowest(g_bar.mask & ~g_bar.dead) : (g_bar.mask & ~g_bar.dead);",
                                 "const unsigned wm = (g_bar.mask & ~g_bar.dead);"))


def u5():
    edit(S, "const unsigned wm = (cls == BAR_CLS_K1) ? bar_lowest(g_bar.mask & ~g_bar.dead) : (g_bar.mask & ~g_bar.dead);",
         "const unsigned wm = (cls == BAR_CLS_K1) ? bar_lowest(g_bar.mask) : g_bar.mask;")
    edit(S, "    if ((wmask & g_bar.dead) != 0u) {", "    if (0) {")


mk("U5", "U", "T5,T7", u5)
mk("U6", "U", "T5", lambda: edit(S, "if (bar_ldr(bar_ack(n) + BAR_A_CHK) != want || (uint32_t)wv != (uint32_t)seq[n]) {",
                                 "if (((void)want, (uint32_t)wv != (uint32_t)seq[n])) {"))
mk("U7", "U", "T8,T9", lambda: edit(S, '    uart0_puts(" dead="); bar_put_hex(g_bar.dead, 1);\n', ""))
mk("U8", "U", "T7", lambda: edit(S, "if (g_bar.have_field && g_bar.taint == 0u && serial", "if (g_bar.have_field && serial"))
mk("U9", "U", "T1", lambda: edit(S, "s->h[(b < s->nb) ? (uint32_t)b : s->nb]++;", "s->h[(b < s->nb) ? (uint32_t)b : s->nb + 1u]++;"))
mk("U10", "U", "T7", lambda: edit(S, "x = (t1 - t0 > g_bar.cal) ? (t1 - t0 - g_bar.cal) : 0u;", "x = t1 - t0;"))
mk("U15", "U", "T4", lambda: edit(S, "((uintptr_t)(seq & 1u) << BAR_C_PAY_SH)", "((uintptr_t)((seq + 1u) & 1u) << BAR_C_PAY_SH)"), live=True)


def u16():
    resub(S, r"            to\+\+;( +)/\* the switch into this discipline timed out", r"            ;\1/* the switch into this discipline timed out")
    resub(S, r"            to\+\+;( +)/\* the switch back timed out", r"            ;\1/* the switch back timed out")


mk("U16", "U", "T5", u16)


def u17():
    # R0539 Gate 3: R0537's '#ifdef AMINDS_LINE_PROFILE' call sits between the closing brace and have_field (smp_bar.c); the anchor follows it, the mutant is the same
    # (ms and rd accumulated outside the if). The runner had been stale since R0537.
    # R0541 (ADR-0080 D1.1; ADR-0079 D6.3): the profile's call is gone with E-LPROF, so the anchor is the closing brace directly before have_field again.
    lp = ""
    edit(S, "            g_bar.ms[cls] += g_bar.f_ms;\n            g_bar.rd[cls] += g_bar.f_rd;\n        }\n" + lp + "        g_bar.have_field = 1;",
         "        }\n        g_bar.ms[cls] += g_bar.f_ms;\n        g_bar.rd[cls] += g_bar.f_rd;\n" + lp + "        g_bar.have_field = 1;")


mk("U17", "U", "T7", u17)
mk("U18", "U", "T12", lambda: edit(S, "const uint64_t want = p[n] - 1u;", "const uint64_t want = p[n] - 2u;"))


def u11():
    for r_ in ("x5", "x6", "x7", "x13", "x14", "x15"):
        edit(WK, "    add     x4, x4, %s\n" % r_, "    eor     x4, x4, %s\n" % r_)
    edit(WK, "    add     x17, x4, x16\n", "    eor     x17, x4, x16\n")


mk("U11", "L", "T10", u11)


def u12():
    edit(WK, "    stlr    x0, [x10]                        /* line 0, once */\n", "")
    edit(WK, "    dmb     ish\n    str     x0, [x10]\n", "    dmb     ish\n")


mk("U12", "L", "T10", u12)


def u13():
    edit(S, "const uintptr_t pb = c + BAR_C_PAY + ((uintptr_t)(seq & 1u) << BAR_C_PAY_SH);", "const uintptr_t pb = c + BAR_C_PAY;")
    edit(WK, "    and     x2, x1, #1 ", "    mov     x2, #0     ")


mk("U13", "L", "T11", u13)


def u14():
    u13()
    edit(WK, TP, "")
    edit(WK, SUBS, "    ldr     x21, [x9, #(BAR_C_PAY + BAR_P_TPUB)]\n" + SUBS)


mk("U14", "L", "T11", u14)
mk("U19", "L", "T11", lambda: None, env={"T11_LAG": "2"})

# ---- R0539 (ADR-0078 D7.2 / specs/smp_flip.md 5.4 rows 4-6, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): one mutant per amended rule, each killed
# by the rule it names (the runner checks the named rule is among the failures)
mk("M61", "S", "B11", lambda: append("src/hal/rpi4/smp_rpi4.c", "/* edited */\n"))           # smp_rpi4.c edited outside R0539's declared hunk
mk("M62", "S", "B11", lambda: append("src/hal/rpi4/smp_entry.S", "/* edited */\n"))           # smp_entry.S edited outside it
mk("M63", "S", "B11", lambda: append(CM, "\nset(R0539_MUT 1)\n"))                             # a CMake line outside the barrier blocks and outside the hunk
mk("M64", "S", "B12", lambda: append("tests/check_smp_release.sh", "\n# edited\n"))           # check_smp_release.sh edited outside R8/R10/R18's declared amendments
mk("M65", "S", "B12", lambda: append("tests/check_pmu_confinement.sh", "\n# edited\n"))       # check_pmu_confinement.sh edited
mk("M66", "S", "B13", lambda: resub(CM, r"if\(AMINDS_SMP_BARRIER AND NOT AMINDS_SMP\)\n[^\n]*\nendif\(\)\n", ""), fire=True)    # the 'needs AMINDS_SMP' refusal deleted

print("=== R0536 mutation runner: %d mutants (%d structural, %d unit/live); scratch %s; live tests %s ===" % (
    len(M), sum(1 for m in M if m[1] == "S"), sum(1 for m in M if m[1] != "S"), W, "on (aarch64)" if LIVE else "OFF (not aarch64)"))
fresh()
rc, f, out = structural()
if rc != 0:
    print("ERROR: the unmutated copy fails the structural check: %s" % f); print(out[-3000:]); sys.exit(2)
rc, f, out = unit(LIVE)
if rc != 0:
    print("ERROR: the unmutated copy fails the host tests: %s" % f); print(out[-3000:]); sys.exit(2)
print("  unmutated copy: structural rc 0, host tests rc 0 (live %s)" % ("included" if LIVE else "skipped"))
killed = survived = skipped = 0
rows = []
for mid, kind, named, fn, kw in M:
    if ONLY and mid not in ONLY:
        continue
    fresh()
    fn()
    if kind == "S":
        rc, fails, out = structural("B8run" if kw.get("fire") else FAST)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    elif kind == "U":
        rc, fails, out = unit(kw.get("live", False) and LIVE)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    else:
        if not LIVE:
            print("  [SKIPPED] %-4s %s: needs an aarch64 host" % (mid, named)); skipped += 1; continue
        tries = 0
        while True:
            tries += 1
            rc, fails, out = unit(True, kw.get("env"))
            ok = rc != 0
            if ok or mid != "U19" or tries >= 5:
                break
        detail = ",".join(fails) + ("" if mid != "U19" else " (try %d of at most 5)" % tries)
        hit = any(n in fails for n in named.split(","))
        if mid in ("U13", "U14", "U19"):
            m_ = re.findall(r"T11 \((ii|iii)\)\s+(\d+) inconsistent", out)
            x_ = re.search(r"T11 \(i\)\s+pipelined x_d == 0 in (\d+) of (\d+)", out)
            detail += " [T11: (ii) %s, (iii) %s inconsistent%s]" % (dict(m_).get("ii", "?"), dict(m_).get("iii", "?"),
                                                                 ("; x_d==0 %s of %s" % x_.groups()) if x_ else "")
    nt = False
    if ok and not hit:
        # R0539 (ADR-0078 D7.5 / Gate 2 C5): a kill by another rule alone does not count
        ok, nt = False, True
        print("  [NOT-TARGETED] %-4s named %-6s failed: %s   <- NOT by the named check: not a kill" % (mid, named, detail))
    if ok:
        killed += 1
        print("  [KILLED]   %-4s named %-6s failed: %s" % (mid, named, detail))
    else:
        survived += 1
        if not nt:
            print("  [SURVIVED] %-4s named %-6s  <- the check must be fixed (or the spec declares it equivalent)" % (mid, named))
    rows.append((mid, named, detail, ok, hit))
shutil.rmtree(W, ignore_errors=True)
print("%d mutant(s): %d killed, %d survived, %d skipped" % (killed + survived + skipped, killed, survived, skipped))
sys.exit(1 if survived else 0)
PYEOF
