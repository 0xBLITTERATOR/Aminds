#!/usr/bin/env bash
#
# R0534 (specs/substrate_probe.md 6.6) - THE MUTANTS: the structural check (tests/check_substrate_probe.sh), the unit test
# (run_unit_tests.sh, which also runs check_log_grammar.sh on what the probe printed) and, for M6 and M22, the identity script and a real
# probe build must FAIL on each.  R0532's pattern: a scratch copy of the tree, one change, run, require a non-zero exit, discard.
#
#   The unmutated copy must pass FIRST.  An edit whose anchor is not found is an ERROR of the runner (exit 2), never a pass.
#   M1 msr hcr_el2 | M2 sev | M3 volatile store | M3b plain-pointer store | M4 extra GICC read | M5 flush deleted | M6 unconditional bl
#   M7 skip token ignored | M8 aminds/ include | M9 window table to 0x220 | M10 no wait | M11 lowercase hex | M12 CSSELR not restored
#   M13 mov sp deleted | M14 bss clear deleted | M15 x19 clobbered | M16 two calls | M17 fragment moved below the first msr
#   M18 B1 before B2 | M19 HCR case reads sctlr_el2 | M20 raw mem lines | M21a big-endian digest | M21b FNV-1 | M22 -fno-lto dropped
#
# Usage: bash mutate_probe.sh [repo-root]        (the repository is never modified; the scratch copy is deleted on exit)
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
export MP_ROOT="${ROOT}"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["MP_ROOT"]
W = tempfile.mkdtemp(prefix="r0534_mut.")
T = os.path.join(W, "t")
HOSTDIR = "releases/R0534_Substrate_Probe/tests/host"
PROBE = "src/hal/rpi4/substrate_probe.c"
BOOT = "src/hal/rpi4/boot.S"
CMAKE = "src/hal/rpi4/CMakeLists.txt"
TCB = os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin")


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(T)
    for d in ("src", "include", "third_party", "tools"):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(T, d), ignore=shutil.ignore_patterns("build*"))
    os.makedirs(os.path.join(T, "tests"))
    shutil.copy(os.path.join(ROOT, "tests/check_substrate_probe.sh"), os.path.join(T, "tests"))
    shutil.copytree(os.path.join(ROOT, HOSTDIR), os.path.join(T, HOSTDIR))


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


def structural(obj=None, extra_env=None):
    env = {"SP_ROOT": T, "SP_SKIP_R7": "1"}
    env.update(extra_env or {})
    cmd = ["bash", os.path.join(T, "tests/check_substrate_probe.sh")] + ([obj] if obj else [])
    rc, out = run(cmd, env)
    return rc, sorted(set(re.findall(r"\[FAIL\] (R\d+\w?)", out))), out


def unit():
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "run_unit_tests.sh"), T, os.path.join(T, "src/hal/rpi4")])
    tfail = sorted(set(re.findall(r"\[FAIL\]\s+(T\d+)", out)))
    if "does not compile" in out:
        tfail.append("compile")
    if re.search(r"\[FAIL\] check_log_grammar", out):
        tfail.append("grammar")
    if rc and not tfail:
        tfail.append("test-failed")
    return rc, tfail, out


def identity():
    rc, out = run(["bash", os.path.join(T, HOSTDIR, "offbuild_identity.sh"), "check", T])
    return rc, out


def mutants():
    M = []

    def m(name, fn, expect, extra=None):
        M.append((name, fn, expect, extra))

    m("M1", lambda: edit(PROBE, '    uart0_puts("[SUBSTRATE] ");\n}', '    uart0_puts("[SUBSTRATE] ");\n    __asm__ volatile("msr hcr_el2, x0");\n}'), "R2,R3,R9b")
    m("M2", lambda: edit(PROBE, '    uart0_puts("[SUBSTRATE] ");\n}', '    uart0_puts("[SUBSTRATE] ");\n    __asm__ volatile("sev");\n}'), "R3,R9b")
    m("M3", lambda: edit(PROBE, '    e0 = sp_rd64(0xE0u);', '    *(volatile uint32_t *)0xE0 = 1u;\n    e0 = 0u;'), "R3b,R3c,R2")
    m("M3b", lambda: edit(PROBE, '    e0 = sp_rd64(0xE0u);', '    *(uint32_t *)0xE0 = 1u;\n    e0 = 0u;'), "R3c,R9c")

    def m4():
        edit(PROBE, '#define SP_GICC_IIDR   0x0FCu', '#define SP_GICC_IIDR   0x0FCu\n#define SP_GICC_IAR    0x00Cu')
        edit(PROBE, '    i = sp_rd32(SP_GICC_BASE + SP_GICC_IIDR);', '    i = sp_rd32(SP_GICC_BASE + SP_GICC_IIDR);\n    i = i + sp_rd32(SP_GICC_BASE + SP_GICC_IAR);')
    m("M4", m4, "R4,T7")
    m("M5", lambda: edit(PROBE, '    sp_marker_b1("CPUECTLR_EL1");\n    uart0_tx_flush();\n', '    sp_marker_b1("CPUECTLR_EL1");\n'), "R5,T2")

    def m6():
        edit(BOOT, '#ifdef AMINDS_SUBSTRATE_PROBE\n', '')
        edit(BOOT, '    bl      substrate_probe\n#endif\n', '    bl      substrate_probe\n')
    m("M6", m6, "R6,identity", "identity")

    def m7():
        edit(PROBE, '#ifdef AM_SP_SKIP_GICD\n    sp_skipped("GICD");\n#else\n', '')
        edit(PROBE, '    sp_hex(i, 8);\n    uart0_puts("\\n");\n#endif\n}\n\nstatic void sp_b_gicc', '    sp_hex(i, 8);\n    uart0_puts("\\n");\n}\n\nstatic void sp_b_gicc')
    m("M7", m7, "T3")
    m("M8", lambda: edit(PROBE, '#include "uart0.h"\n', '#include "uart0.h"\n#include "aminds/am_machine.h"\n'), "R1")
    m("M9", lambda: edit(PROBE, '#define SP_NWIN 15u', '#define SP_NWIN 16u'), "T6")
    m("M10", lambda: edit(PROBE, '    sp_wait(freq);\n}', '    if (freq == 1u) {\n        sp_wait(freq);\n    }\n}'), "T9")
    m("M11", lambda: edit(PROBE, '"0123456789ABCDEF"', '"0123456789abcdef"'), "T8,T1")
    m("M12", lambda: edit(PROBE, '    sp_wr_csselr(saved);\n', '    (void)saved;\n'), "T5")
    m("M13", lambda: edit(BOOT, '    mov     sp, x0\n    ldr     x0, =__bss_start\n    ldr     x1, =__bss_end\nsp_bss_clear_loop:', '    ldr     x0, =__bss_start\n    ldr     x1, =__bss_end\nsp_bss_clear_loop:'), "R6b")
    m("M14", lambda: edit(BOOT, 'sp_bss_clear_loop:\n    cmp     x0, x1\n    b.ge    sp_bss_clear_done\n    str     xzr, [x0], #8\n    b       sp_bss_clear_loop\nsp_bss_clear_done:\n', ''), "R6b")
    m("M15", lambda: edit(BOOT, '    mov     x0, x19\n    bl      substrate_probe\n', '    mov     x19, x0\n    mov     x0, x19\n    bl      substrate_probe\n'), "R6b")
    m("M16", lambda: edit(BOOT, '    bl      substrate_probe\n', '    bl      substrate_probe\n    bl      substrate_probe\n'), "R6,R6b")

    def m17():
        p = os.path.join(T, BOOT)
        s = open(p).read()
        a = s.index('#ifdef AMINDS_SUBSTRATE_PROBE')
        b = s.index('#endif\n', a) + len('#endif\n')
        frag = s[a:b]
        s = s[:a] + s[b:]
        anchor = '    msr     hcr_el2, x0\n'
        assert s.count(anchor) == 1
        s = s.replace(anchor, anchor + '\n' + frag)
        open(p, "w").write(s)
    m("M17", m17, "R6b")

    def m18():
        edit(PROBE, '    sp_b_gicd();\n    sp_b_gicc();\n\n    sp_b_cptr(entry_el);\n    sp_b_cpacr();\n\n    sp_b_cbar();\n    sp_b_cpu(entry_el);\n',
             '    sp_b_cbar();\n    sp_b_cpu(entry_el);\n\n    sp_b_gicd();\n    sp_b_gicc();\n\n    sp_b_cptr(entry_el);\n    sp_b_cpacr();\n')
    m("M18", m18, "T2")
    m("M19", lambda: edit(PROBE, '"mrs %0, hcr_el2"', '"mrs %0, sctlr_el2"'), "R2b,T1")

    def m20():
        edit(PROBE, '    for (n = 0u; n < SP_NWIN; n++) {\n        h = sp_digest_window',
             '    {\n        unsigned q, k;\n        for (q = 0u; q < 0x200u; q += 32u) {\n            sp_pfx();\n            uart0_puts("mem ");\n            for (k = 0u; k < 8u; k++) {\n                sp_hex(sp_rd32(q + 4u * k), 8);\n                uart0_putc(\' \');\n            }\n            uart0_puts("\\n");\n        }\n    }\n    for (n = 0u; n < SP_NWIN; n++) {\n        h = sp_digest_window')
    m("M20", m20, "R10,T12,grammar")
    m("M21a", lambda: edit(PROBE, 'h = sp_fnv1a_byte(h, w >> (8u * k));', 'h = sp_fnv1a_byte(h, w >> (24u - 8u * k));'), "T11")
    m("M21b", lambda: edit(PROBE, '    h = h ^ (uint64_t)(b & 0xFFu);\n    h = h * SP_FNV_PRIME;\n', '    h = h * SP_FNV_PRIME;\n    h = h ^ (uint64_t)(b & 0xFFu);\n'), "T11")
    m("M22", lambda: edit(CMAKE, 'set_source_files_properties(substrate_probe.c PROPERTIES COMPILE_OPTIONS "-fno-lto")', 'set_source_files_properties(substrate_probe.c PROPERTIES COMPILE_OPTIONS "")'), "R8b,R9a", "build")
    return M


def main():
    print("=== R0534 mutants (scratch: %s) ===" % T)
    fresh()
    rc, fails, out = structural()
    rc2, tf, out2 = unit()
    print("unmutated: structural rc %d %s; unit rc %d %s" % (rc, fails, rc2, tf))
    if rc or rc2:
        print("ERROR: the unmutated tree must pass first\n" + out[-800:] + out2[-800:])
        sys.exit(2)
    unkilled = []
    rows = []
    for name, fn, expect, extra in mutants():
        fresh()
        fn()
        rc, fails, out = structural()
        urc, tf, uout = unit()
        killers = list(fails) + ["unit:" + x for x in tf]
        if extra == "identity":
            irc, iout = identity()
            if irc:
                killers.append("identity")
        if extra == "build":
            d = os.path.join(T, "build-m22")
            cfg = ["cmake", "-B", d, "-S", os.path.join(T, "src/hal/rpi4"), "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(T, "tools/rpi4-baremetal.toolchain.cmake"),
                   "-DAMINDS_SUBSTRATE_PROBE=ON", "-DAMINDS_IMAGE_NAME=m22", "-DCMAKE_C_FLAGS=-Wno-error=unused-function"]
            r1, o1 = run(cfg)
            r2, o2 = run(["cmake", "--build", d, "-j4"])
            obj = os.path.join(d, "CMakeFiles/aminds_rpi4_boot.dir/substrate_probe.c.obj")
            if r1 == 0 and r2 == 0 and os.path.exists(obj):
                rc3, f3, o3 = structural(obj)
                killers += ["%s(on the probe build's object)" % x for x in f3 if x.startswith("R9")]
            else:
                killers.append("build-failed")
        killed = bool(killers)
        rows.append((name, killed, killers, expect))
        print("  %-5s %-8s killed by: %-48s (spec: %s)" % (name, "KILLED" if killed else "SURVIVED", ", ".join(killers) or "-", expect))
        if not killed:
            unkilled.append(name)
    print("%d mutants, %d killed, %d survived%s" % (len(rows), len(rows) - len(unkilled), len(unkilled), (": " + ", ".join(unkilled)) if unkilled else ""))
    shutil.rmtree(W, ignore_errors=True)
    sys.exit(1 if unkilled else 0)


try:
    main()
finally:
    shutil.rmtree(W, ignore_errors=True)
PYEOF
