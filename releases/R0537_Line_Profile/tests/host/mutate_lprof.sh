#!/usr/bin/env bash
#
# [Annotated by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), A-Q2 (b) = S2 (b): RETIRED. This runner's subject, E-LPROF (the line profile:
# tests/check_line_profile.sh, AMINDS_LINE_PROFILE, the K-LP build), was DELETED at R0541 (ADR-0080 D1.1; commit 1); the runner has failed its own unmutated baseline since
# then (a shutil.copy error on the deleted subject - the finding of R0543 Gate 1, docs/prototype/p1_stale_runners.out) and nothing in it can be repaired by an anchor update.
# It is not run, not registered and not revived; its 61 mutants (MS1-MS48, LU1-LU13) target a check that no longer exists. Nothing else of this file is edited; R-MUT-RUNNERS-STALE
# closes at R0543's freeze with this annotation.]
#
# R0537 (specs/line_profile.md 5.2, 5.3) - THE MUTANTS: 48 structural (MS1-MS48) and 13 unit/live (LU1-LU13), 61 in all.
# The structural check (tests/check_line_profile.sh) or the host tests (run_unit_tests.sh) must FAIL on each, and on the rule or test the
# specification names. R0535's and R0536's pattern: a scratch copy of the tree, one change, run, require a non-zero exit and record which
# rules/tests failed, discard.
#
#   The unmutated copy must pass FIRST (structural with a real K-LP build of the scratch tree, and the unit and live tests). An edit whose
#   anchor is not found is an ERROR of the runner (exit 2), never a pass.
#   For speed the structural check runs with LP_SKIP_RUN=LP4fire (each skip printed by the check) except for the mutants that target the refusal
#   (MS17), and with no LP_BUILD_DIR: LP8 compiles the scratch unit itself and LP13 is skipped. MS47 and MS48 target LP13 and BUILD the mutated tree
#   (a K-LP image, in a scratch directory outside every work tree) and run the check on that build.
#   Unit mutants run the host tests with LPU_SKIP_LIVE=1, except LU13 (the live test).
#   Multi-site mutants, stated: MS48 changes the model header's AM_LPROF_SPAN_PAULA AND smp_lprof.h's LP_SPAN_PAULA and LP_NSPAN (so that the tying
#   _Static_assert holds and the image builds, and the out-of-range kind reaches LP13); MS3, MS27, MS30 and MS36 do not compile or link and are
#   decided by their source or symbol rule before that matters.
#
# Usage: bash mutate_lprof.sh [repo-root] [id ...]     (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export ML_ROOT="${ROOT}"
export ML_ONLY="$*"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["ML_ROOT"]
ONLY = set(os.environ.get("ML_ONLY", "").split())
W = tempfile.mkdtemp(prefix="r0537_mut.")
import atexit
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
T = os.path.join(W, "t")
HOSTDIR = "releases/R0537_Line_Profile/tests/host"
DECLDIR = "releases/R0539_SMP_Flip/tests/host/declared"
R36DIR = "releases/R0536_Barrier_Instrument/tests/host"
H = "include/aminds/am_line_profile.h"
B = "src/machine/am_bus.c"
LC = "src/hal/rpi4/smp_lprof.c"
LH = "src/hal/rpi4/smp_lprof.h"
G = "src/hal/rpi4/guest.c"
SB = "src/hal/rpi4/smp_bar.c"
CM = "src/hal/rpi4/CMakeLists.txt"
LD = HOSTDIR + "/live_det.c"
ROM = os.environ.get("AMINDS_KICKSTART_ROM", "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom")
TCB = os.environ.get("RPI4_TOOLCHAIN_BIN", os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"))
FAST = "LP4fire"


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools", "firmware", "reference"):
        if os.path.isdir(os.path.join(ROOT, d)):
            shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    for f in ("tests/check_line_profile.sh", "tests/check_pmu_confinement.sh", "CMakeLists.txt"):
        shutil.copy(os.path.join(ROOT, f), os.path.join(T, f))
    shutil.copytree(os.path.join(ROOT, HOSTDIR), os.path.join(T, HOSTDIR))
    # R0539 (ADR-0078 D7.5 / Gate 2 C5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the scratch tree carries R0539's declared hunks,
    # or unflip() returns the file itself and LP5 compares the hunk-bearing CMakeLists.txt with the base (the unmutated copy would fail)
    shutil.copytree(os.path.join(ROOT, DECLDIR), os.path.join(T, DECLDIR))
    os.makedirs(os.path.join(T, R36DIR))
    for f in ("golden_t6.txt", "golden_t8.txt", "check_log_grammar.sh"):
        shutil.copy(os.path.join(ROOT, R36DIR, f), os.path.join(T, R36DIR, f))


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
    os.makedirs(os.path.dirname(os.path.join(T, path)), exist_ok=True)
    with open(os.path.join(T, path), "a") as f:
        f.write(text)


def run(cmd, env=None, timeout=1800):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def structural(skiprun=FAST, bdir=""):
    env = {"LP_ROOT": T, "LP_GIT": ROOT, "LP_SKIP_RUN": skiprun, "LP_BUILD_DIR": bdir}
    rc, out = run(["bash", os.path.join(T, "tests/check_line_profile.sh")], env)
    fails = sorted(set(re.findall(r"\[FAIL\] (LP\d+)", out)), key=lambda x: int(x[2:]))
    if rc and not fails:
        fails.append("check-error")
    return rc, fails, out


def unit(live):
    env = {} if live else {"LPU_SKIP_LIVE": "1"}
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "run_unit_tests.sh"), T, os.path.join(T, "src/hal/rpi4")], env)
    tf = sorted(set(re.findall(r"\[FAIL\][^\n]*?\b(LT\d+)\b", out)), key=lambda x: int(x[2:]))
    if "does not compile" in out:
        tf.append("compile")
    if "did not finish in 20 s" in out:
        tf.append("timeout")
    if "differs from gen_golden" in out:
        tf.append("golden")
    if rc and not tf:
        tf.append("unit-error")
    return rc, tf, out


def build_klp(tag):
    """Build the scratch tree's K-LP image in a directory outside every work tree; -> (dir or None, error text)."""
    d = os.path.join(W, "b_" + tag)
    tc = os.path.join(T, "tools/rpi4-baremetal.toolchain.cmake")
    env = {"PATH": TCB + os.pathsep + os.environ["PATH"]}
    rc, out = run(["cmake", "-B", d, "-S", os.path.join(T, "src/hal/rpi4"), "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_KICKSTART_ROM=" + ROM,
                   "-DAMINDS_IMAGE_NAME=mut", "-DAMINDS_VSYNC_PROBE=OFF", "-DAMINDS_VSYNC_ALIGN=OFF", "-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON",
                   "-DAMINDS_LINE_PROFILE=ON"], env)
    if rc:
        return None, out[-800:]
    rc, out = run(["cmake", "--build", d, "-j4"], env)
    if rc:
        return None, out[-800:]
    return d, ""


# (id, kind, named killer, edit function)
M = []


def mk(i, kind, named, fn, **kw):
    M.append((i, kind, named, fn, kw))


# ---------------------------------------------------------------- structural
mk("MS1", "S", "LP1", lambda: edit(H, "#define AM_LPROF_PAULA_END()\n", "#define AM_LPROF_PAULA_END()     (void)0;\n"))
mk("MS2", "S", "LP1", lambda: edit(H, "void am_lprof_span_end(unsigned kind);\n", "void am_lprof_span_end(unsigned kind);\nvoid am_lprof_extra(void);\n"))
mk("MS3", "S", "LP1", lambda: edit(H, "void am_lprof_den_end(unsigned reset_only, unsigned n, unsigned n_words, uint64_t serial);",
                                    "void am_lprof_den_end(const struct am_den_record *rec);"))
mk("MS4", "S", "LP1", lambda: edit(H, "#include <stdint.h>\n\n#ifdef AM_LINE_PROFILE", '#include <stdint.h>\n#include "aminds/am_denise.h"\n\n#ifdef AM_LINE_PROFILE'))
mk("MS5", "S", "LP1", lambda: edit(H, "(uint64_t)(rec)->serial);", "(uint64_t)(rec)->serial + (rec)->pa_n);"))


def ms6():
    edit(B, "    AM_LPROF_DEN_BEGIN()\n", "")
    edit(B, "    else (void)am_denise_replay(bus->denise, rec);\n", "    else (void)am_denise_replay(bus->denise, rec);\n    AM_LPROF_DEN_BEGIN()\n")


mk("MS6", "S", "LP2", ms6)


def ms7():
    edit(B, "        AM_LPROF_PAULA_END()\n", "")
    resub(B, r"(        if \(st != AM_OK \|\| p->cursor\.serial == s\) return;[^\n]*\n)", r"\1        AM_LPROF_PAULA_END()\n")


mk("MS7", "S", "LP2", ms7)
mk("MS8", "S", "LP2", lambda: edit(B, "void am_bus_deliver_samples(am_bus_t *bus)\n{\n    am_pa_sample_t s;\n", "void am_bus_deliver_samples(am_bus_t *bus)\n{\n    am_pa_sample_t s;\n    AM_LPROF_PAULA_BEGIN()\n"))
mk("MS9", "S", "LP2", lambda: edit(B, "    AM_LPROF_DEN_END(rec)\n", "    AM_LPROF_DEN_END(&bus->den_recs[0])\n"))


def ms10():
    edit(B, "    AM_LPROF_DEN_END(rec)\n", "")
    edit(B, "    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;\n",
         "    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;\n    AM_LPROF_DEN_END(rec)\n")


mk("MS10", "S", "LP2", ms10)
mk("MS11", "S", "LP3", lambda: append("src/machine/am_chipset.c", "\n#ifdef AM_LINE_PROFILE\n#endif\n"))
mk("MS12", "S", "LP3", lambda: append("src/machine/am_denise.c", "\nstatic void ms12(void) { am_lprof_span_begin(0u); }\n"))
mk("MS13", "S", "LP4", lambda: resub(CM, r'(option\(AMINDS_LINE_PROFILE "[^"]*" )OFF\)', r"\1ON)"))
mk("MS14", "S", "LP4", lambda: append("CMakeLists.txt", "\nadd_compile_definitions(AM_LINE_PROFILE=1)\n"))
mk("MS15", "S", "LP4", lambda: append(CM, "\ntarget_sources(aminds_rpi4_boot PRIVATE smp_lprof.c)\n"))
mk("MS16", "S", "LP4", lambda: edit(CM, '    set_source_files_properties(smp_lprof.c PROPERTIES COMPILE_OPTIONS "-fno-lto")\n', "    # (no per-file flags)\n"))
mk("MS17", "S", "LP4", lambda: resub(CM, r'if\(AMINDS_LINE_PROFILE AND NOT AMINDS_SMP_BARRIER\)\n    message\(FATAL_ERROR "R0537[^\n]*\nendif\(\)\n', ""), fire=True)
mk("MS18", "S", "LP5", lambda: edit(G, "    pmu_ok = am_pmu_rpi4_begin();\n", "    pmu_ok = am_pmu_rpi4_begin();\n    (void)pmu_ok;\n"))
mk("MS19", "S", "LP5", lambda: edit(B, "    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;\n", "    if (bus->denise->ring_overflow != 0u) bus->chipset->den_record_overflow = 1u;\n"))
mk("MS20", "S", "LP5", lambda: edit(SB, "    g_bar.prev_serial = serial;\n", ""))
mk("MS21", "S", "LP5", lambda: append(CM, "\nadd_compile_options(-DX)\n"))
# ---- R0539 (ADR-0078 D7.2 / specs/smp_flip.md 5.4 rows 7-8, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): one mutant per amended rule, each killed by
# the rule it names (the runner checks the named rule is among the failures)
mk("MS49", "S", "LP4", lambda: resub(CM, r"if\(AMINDS_SMP_BARRIER AND NOT AMINDS_SMP\)\n[^\n]*\nendif\(\)\n", ""), fire=True)   # the barrier's 'needs AMINDS_SMP' refusal deleted
mk("MS50", "S", "LP5", lambda: append(CM, "\nset(R0539_MUT 1)\n"))                                                              # a CMake line outside the profile blocks and the hunk
mk("MS22", "S", "LP6", lambda: append("src/machine/am_chipset.c", "\n/* ms22 */\n"))
mk("MS23", "S", "LP6", lambda: edit(B, '#include "aminds/am_line_profile.h"\n', '#include "aminds/am_line_profile.h"\n/* an eighth added line */\n'))
mk("MS24", "S", "LP6", lambda: append("reference/ms24_extra.txt", "x\n"))
mk("MS25", "S", "LP7", lambda: edit(LC, '#include "smp_lprof.h"\n', '#include "smp_lprof.h"\n#include "aminds/am_machine.h"\n'))
mk("MS26", "S", "LP7", lambda: append(LC, '\nstatic inline uint64_t ms26(void) { uint64_t v; __asm__ volatile("mrs %0, pmccntr_el0" : "=r"(v)); return v; }\n'))
mk("MS27", "S", "LP7", lambda: append(LC, "\nstatic const unsigned ms27 = sizeof(pa_n);\n"))
mk("MS28", "S", "LP7", lambda: edit(LC, '#include "smp_lprof.h"\n', '#include "smp_lprof.h"\n#include "smp_bar.h"\n'))
mk("MS29", "S", "LP8", lambda: edit(LC, "    if (g_lp.open_d) { g_lp.bad++; }\n    g_lp.open_d = 1u;", "    if (g_lp.open_d) { __atomic_fetch_add(&g_lp.bad, 1u, __ATOMIC_SEQ_CST); }\n    g_lp.open_d = 1u;"))


def ms30():
    edit(LC, '#include "smp_lprof.h"\n', '#include "smp_lprof.h"\nextern unsigned smp_rpi4_usable_mask(void);\n')
    edit(LC, "    if (!bar_on) {\n        uart0_puts(\"[LP] void reason=bar\\n\");", "    (void)smp_rpi4_usable_mask();\n    if (!bar_on) {\n        uart0_puts(\"[LP] void reason=bar\\n\");")


mk("MS30", "S", "LP8", ms30)
mk("MS31", "S", "LP8", lambda: edit(LC, "void am_lprof_span_begin(unsigned kind)\n{\n    if (!g_lp.on) { return; }",
                                     'void am_lprof_span_begin(unsigned kind)\n{\n    { uint64_t v_; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v_)); g_lp.sp_n[0] += v_ & 0u; }\n    if (!g_lp.on) { return; }'))


def ms32():
    edit(LC, "static am_display_sink_t g_lp_disp;\n", "static am_display_sink_t g_lp_disp;\nstatic volatile uint8_t g_lp_extra[64];\n")
    edit(LC, "    g_lp.have_te = g_lp.have_d = g_lp.open_d = 0u;\n    for (k = 0u; k < LP_NSPAN; k++) { g_lp.open_s[k]",
         "    g_lp_extra[0] = 0u;\n    g_lp.have_te = g_lp.have_d = g_lp.open_d = 0u;\n    for (k = 0u; k < LP_NSPAN; k++) { g_lp.open_s[k]")


mk("MS32", "S", "LP8", ms32)


def ms33():
    edit(LC, "    if (g_lp.open_d) { g_lp.bad++; }\n    g_lp.open_d = 1u;\n    g_lp.tb = lp_cyc();\n}", "    g_lp.tb = lp_cyc();\n    if (g_lp.open_d) { g_lp.bad++; }\n    g_lp.open_d = 1u;\n}")


mk("MS33", "S", "LP9", ms33)
mk("MS34", "S", "LP9", lambda: edit(LC, "    const uint64_t te = lp_cyc();\n\n    if (!g_lp.on) { return; }\n    lp_line(te, reset_only, n, n_words, serial);",
                                     "    if (!g_lp.on) { return; }\n    lp_line(g_lp.tb + 1u, reset_only, n, n_words, serial);\n    (void)lp_cyc();"))
mk("MS35", "S", "LP9", lambda: edit(LC, "    g_lp.last_d = d_raw;\n", "    (void)lp_cyc();\n    g_lp.last_d = d_raw;\n"))
mk("MS36", "S", "LP10", lambda: edit(LH, "#define LP_OFF_CLASSES  2u", "#define LP_OFF_CLASSES  3u"))
mk("MS37", "S", "LP10", lambda: resub(SB, r"_Static_assert\(BAR_NCLS == LP_NCLS[^\n]*\n", ""))
mk("MS38", "S", "LP10", lambda: edit(LH, "#define LP_E_NB         192u", "#define LP_E_NB         160u"))
mk("MS39", "S", "LP10", lambda: edit(LC, "uart0_puts(\"\\n[LP] begin elo=-\"); lp_put_dec(LP_E_LO);", "uart0_puts(\"\\n[LP] begin elo=-\"); lp_put_dec(8192);"))


def ms40():
    blk = ("#ifdef AMINDS_LINE_PROFILE\n    disp = smp_lprof_wrap_display(disp);")
    resub(G, r"#ifdef AMINDS_LINE_PROFILE\n    disp = smp_lprof_wrap_display\(disp\);[^\n]*\n#endif\n", "")
    edit(G, '    uart0_puts(" at reset\\n");\n\n    if (disp != NULL) {\n        (void)am_machine_attach_display_sink(m, disp);\n    }\n',
         '    uart0_puts(" at reset\\n");\n\n    if (disp != NULL) {\n        (void)am_machine_attach_display_sink(m, disp);\n    }\n#ifdef AMINDS_LINE_PROFILE\n    disp = smp_lprof_wrap_display(disp);\n#endif\n')


mk("MS40", "S", "LP11", ms40)
mk("MS41", "S", "LP11", lambda: edit(G, "            am_lprof_span_end(LP_SPAN_DRAIN);\n", ""))


def ms42():
    resub(G, r'(            uart0_puts\("\\n"\);\n)(#ifdef AMINDS_LINE_PROFILE\n            smp_lprof_after_status\([^\n]*\n#endif\n)(            next_status \+= KS_STATUS_CCK;)',
          lambda m: m.group(2) + m.group(1) + m.group(3))


mk("MS42", "S", "LP11", ms42)
mk("MS43", "S", "LP11", lambda: edit(SB, "        smp_lprof_field(cls, lp_counted);", "        smp_lprof_field(cls, lp_counted);\n        smp_lprof_field(cls, lp_counted);", count=1) if False else
   resub(SB, r"(        smp_lprof_field\(cls, lp_counted\);[^\n]*\n#endif\n)", r"\1#ifdef AMINDS_LINE_PROFILE\n        smp_lprof_field(cls, lp_counted);\n#endif\n"))


def ms44():
    edit(SB, "#ifdef AMINDS_LINE_PROFILE\n            lp_counted = 1u;\n#endif\n", "")
    resub(SB, r"(#ifdef AMINDS_LINE_PROFILE\n        smp_lprof_field\(cls, lp_counted\);)",
          "#ifdef AMINDS_LINE_PROFILE\n        if (g_bar.have_field && g_bar.taint == 0u && serial > g_bar.serial_prev_field && s > g_bar.s_prev) { lp_counted = 1u; }\n#endif\n\\1")


mk("MS44", "S", "LP11", ms44)
mk("MS45", "S", "LP12", lambda: edit(LC, 'lp_put_cs(" lp: A=", &g_win.cs[0]);', 'lp_put_cs(" lp:A=", &g_win.cs[0]);'))
mk("MS46", "S", "LP12", lambda: edit(LC, 'uart0_puts("[LP] t=");', 'uart0_puts("[LP]t=");', count=1) if False else
   resub(LC, r'for \(g = 0u; g < LP_NG; g\+\+\) \{\n        total = \(uint64_t\)g_win\.h\.eu_n\[g\] \+ g_win\.h\.eo_n\[g\];\n        for \(i = 0u; i < LP_E_NB; i\+\+\) \{ total \+= g_win\.h\.e\[g\]\[i\]; \}\n        uart0_puts\("\[LP\] t="\);',
         'for (g = 0u; g < LP_NG; g++) {\n        total = (uint64_t)g_win.h.eu_n[g] + g_win.h.eo_n[g];\n        for (i = 0u; i < LP_E_NB; i++) { total += g_win.h.e[g][i]; }\n        uart0_puts("[LP]t=");'))
mk("MS47", "B", "LP13", lambda: edit(B, "void am_bus_present(am_bus_t *bus)\n{\n    am_present_log_t *log;\n", "void am_bus_present(am_bus_t *bus)\n{\n    am_present_log_t *log;\n    AM_LPROF_PAULA_BEGIN()\n"))


def ms48():
    edit(H, "#define AM_LPROF_SPAN_PAULA 0u", "#define AM_LPROF_SPAN_PAULA 3u")
    edit(LH, "#define LP_SPAN_PAULA   0u", "#define LP_SPAN_PAULA   3u")
    edit(LH, "#define LP_NSPAN        3u", "#define LP_NSPAN        4u")        # so that kind 3 is an array index and the image builds (-Warray-bounds -Werror)


mk("MS48", "B", "LP13", ms48)

# ---------------------------------------------------------------- unit and live
mk("LU1", "U", "LT1", lambda: edit(LC, " - g_lp.d_out - (int64_t)(np + nr + nh) * g_lp.s_out;", " - (int64_t)(np + nr + nh) * g_lp.s_out;"))
mk("LU2", "U", "LT1", lambda: edit(LC, " - g_lp.d_out - (int64_t)(np + nr + nh) * g_lp.s_out;", " - g_lp.d_out;"))
mk("LU3", "U", "LT1", lambda: edit(LC, "    for (k = 0u; k < LP_NSPAN; k++) { g_lp.sp_acc[k] = 0u; g_lp.sp_n[k] = 0u; }\n    g_lp.te_prev = te;", "    for (k = 0u; k < LP_NSPAN; k++) { g_lp.sp_n[k] = 0u; }\n    g_lp.te_prev = te;"))
mk("LU4", "U", "LT1", lambda: edit(LC, "const int64_t e2 = e1 + (int64_t)pr - (int64_t)np * g_lp.s_in;", "const int64_t e2 = e1 + (int64_t)pr;"))
mk("LU5", "U", "LT2", lambda: edit(LC, "return (unsigned)((e + (int64_t)LP_E_LO) >> LP_E_SH);", "return (unsigned)((e + (int64_t)LP_E_LO + 128) >> LP_E_SH);"))
mk("LU6", "U", "LT2,LT7", lambda: edit(LC, "h->eu_s[g] += (uint64_t)(-e);", "h->eu_s[g] += (uint64_t)e;"))
mk("LU7", "U", "LT3", lambda: edit(LC, "if (g_lp.have_d && serial == g_lp.serial_prev + 1u) {", "if (g_lp.have_d) {"))
mk("LU8", "U", "LT3", lambda: edit(LC, "    if (reset_only) {                                   /* not a line", "    if (reset_only && g_lp.on == 2) {                   /* not a line"))
mk("LU9", "U", "LT4", lambda: edit(LC, "if (counted && cls < LP_NCLS) {", "if ((counted | 1u) && cls < LP_NCLS) {"))
mk("LU10", "U", "LT4", lambda: edit(LC, "if (cls < LP_OFF_CLASSES) {", "if (cls < LP_NCLS) {"))
mk("LU11", "U", "LT5", lambda: edit(LC, "    if (g_lp.open_s[kind]) { g_lp.bad++; }\n    g_lp.open_s[kind] = 1u;", "    g_lp.open_s[kind] = 1u;"))
mk("LU12", "U", "LT8", lambda: edit(LC, "g_lp.orig->on_line(g_lp.orig->ctx, line);", "g_lp.orig->on_line(NULL, line);"))
mk("LU13", "L", "LT11", lambda: edit(LD, "#else\n#define LD_SEAM_HOOK() do { } while (0)\n#endif",
                                      "#else\n#define LD_SEAM_HOOK() do { if (g_started && ++g_calls == 5000u) { g_m.cpu.pc ^= 2u; } } while (0)\n#endif"))

ns = sum(1 for m in M if m[1] in ("S", "B"))
print("=== R0537 mutation runner: %d mutants (%d structural, %d unit/live); scratch %s ===" % (len(M), ns, len(M) - ns, W))
fresh()
if not ONLY or any(m[1] == "B" for m in M if m[0] in ONLY):
    bd, err = build_klp("base")
    if bd is None:
        print("ERROR: the unmutated scratch tree does not build as K-LP:\n" + err); sys.exit(2)
    rc, f, out = structural("", bd)
    if rc != 0:
        print("ERROR: the unmutated copy fails the structural check on its own K-LP build: %s" % f); print(out[-3000:]); sys.exit(2)
    nrules = re.search(r"(\d+) rule\(s\) checked", out)
    print("  unmutated copy: structural rc 0 on its real K-LP build (%s rules, LP4 configures fired, no SKIP: %s)" % (nrules.group(1) if nrules else "?", "SKIP" not in out))
    shutil.rmtree(bd, ignore_errors=True)
rc, f, out = structural()
if rc != 0:
    print("ERROR: the unmutated copy fails the structural check (no build dir): %s" % f); print(out[-3000:]); sys.exit(2)
rc, f, out = unit(True)
if rc != 0:
    print("ERROR: the unmutated copy fails the host tests: %s" % f); print(out[-3000:]); sys.exit(2)
print("  unmutated copy: structural rc 0, host tests rc 0 (live included)")
killed = survived = 0
for mid, kind, named, fn, kw in M:
    if ONLY and mid not in ONLY:
        continue
    fresh()
    fn()
    if kind == "S":
        rc, fails, out = structural("" if kw.get("fire") else FAST)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    elif kind == "B":
        bd, err = build_klp(mid)
        if bd is None:
            print("  [ERROR]    %-5s the mutated tree does not build (the mutant must compile): %s" % (mid, err[-300:])); sys.exit(2)
        rc, fails, out = structural(FAST, bd)
        shutil.rmtree(bd, ignore_errors=True)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    elif kind == "U":
        rc, fails, out = unit(False)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    else:
        rc, fails, out = unit(True)
        ok = rc != 0
        detail = ",".join(fails)
        hit = any(n in fails for n in named.split(","))
    nt = False
    if ok and not hit:
        # R0539 (ADR-0078 D7.5 / Gate 2 C5): a kill by another rule alone does not count
        ok, nt = False, True
        print("  [NOT-TARGETED] %-5s named %-9s failed: %s   <- NOT by the named check: not a kill" % (mid, named, detail))
    if ok:
        killed += 1
        print("  [KILLED]   %-5s named %-9s failed: %s" % (mid, named, detail))
    else:
        survived += 1
        if not nt:
            print("  [SURVIVED] %-5s named %-9s  <- the check must be fixed (or the spec declares it equivalent)" % (mid, named))
    sys.stdout.flush()
shutil.rmtree(W, ignore_errors=True)
print("%d mutant(s): %d killed, %d survived" % (killed + survived, killed, survived))
sys.exit(1 if survived else 0)
PYEOF
