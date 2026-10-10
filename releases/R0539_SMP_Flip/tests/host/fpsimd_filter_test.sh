#!/usr/bin/env bash
# R0539 (specs/smp_flip.md 2.7, 4.1; ADR-0078 D3.5, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE FP/SIMD SCAN'S OWN TEST.
#
#   bash fpsimd_filter_test.sh              the sample through the filter, and the check script's scan behaviour (clean, dirty, controls)
#   bash fpsimd_filter_test.sh --mutants    the filter's mutants (4.1, including the numeric-range ones, C4) and the check script's (2.7, C3):
#                                           each is a mutated copy of tools/, and the sample part must FAIL on it
#
# Part 1 (the filter). fpsimd_filter_sample.S (48 instructions, each classed FP or ok in its own comment, from the architecture and not from the
# filter) is assembled and disassembled with the cross toolchain; the filter must print exactly the 31 FP lines and none of the 17 clean ones.
# Without the cross toolchain the committed disassembly fpsimd_filter_sample.dis is used and the live assembly is a printed [SKIP]. Added
# synthetic lines in objdump's TAB-separated form (clean: a branch to a symbol named b1, a symbol named d0, an address column "fadd0:",
# a load with an immediate; FP: an operand-only SIMD line in a literal-pool-looking position) complete it.
# Part 2 (the check script, C3): tools/check_rpi4_boot_image.sh runs with a fake objdump (prints a canned disassembly for -d), and its FP/SIMD
# section is read: a clean disassembly gives the controls' PASS and the scan's PASS; a dirty one gives the FAIL; with the filter removed it
# says "missing or unreadable"; with the filter replaced by `exit 0` it says "control mnemonic"; by `cat`, "control clean"; with the operand
# alternative dropped, "control operand". The filter's exit status is not trusted (it is 0 by design); its output is.
#
# Environment: FLIP_TOOLS_DIR (the tools/ directory under test; the mutants set it), RPI4_TOOLCHAIN_BIN.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
export FT_HERE="${HERE}" FT_ROOT="${ROOT}"
export FT_TOOLS="${FLIP_TOOLS_DIR:-${ROOT}/tools}"
export FT_MODE="${1:-sample}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile

HERE, ROOT, TOOLS, MODE, TCB = (os.environ[k] for k in ("FT_HERE", "FT_ROOT", "FT_TOOLS", "FT_MODE", "RPI4_TOOLCHAIN_BIN"))
GCC, OBJDUMP = os.path.join(TCB, "aarch64-none-elf-gcc"), os.path.join(TCB, "aarch64-none-elf-objdump")
HAVE = os.path.exists(GCC) and os.path.exists(OBJDUMP)
SAMPLE_S = os.path.join(HERE, "fpsimd_filter_sample.S")
SAMPLE_DIS = os.path.join(HERE, "fpsimd_filter_sample.dis")
W = tempfile.mkdtemp(prefix="r0539_ft.")

# synthetic objdump lines (TAB-separated: address, encoding, mnemonic, operands), class: True = the filter must print it
EXTRA = [
    ("   80100:\t14000040 \tb\t80200 <b1>", False),                 # a symbol named b1: removed with <...>
    ("   80104:\t94000040 \tbl\t80300 <d0>", False),                # a symbol named d0
    ("   fadd0:\tb9404ce0 \tldr\tw0, [x7, #72]", False),            # R0463: the address column reads "fadd0:" and must never be read
    ("   fadd4:\t9100a3e0 \tadd\tx0, sp, #0xb1", False),            # an immediate that looks like a register token
    ("   80108:\t6e311e10 \teor\tv16.16b, v16.16b, v17.16b", True),  # operand-only (R0468's list does not name eor)
    ("   8010c:\t4ea11c20 \tmov\tv0.16b, v1.16b", True),
]


def run_filter(tools, text):
    f = os.path.join(tools, "rpi4_fpsimd_filter.sh")
    r = subprocess.run(["bash", f], input=text, capture_output=True, text=True)
    return r.stdout


def disassembly():
    """(text, how): the sample's objdump -d, live when the toolchain exists, else the committed .dis"""
    committed = open(SAMPLE_DIS, encoding="utf-8").read() if os.path.exists(SAMPLE_DIS) else None
    if HAVE:
        o = os.path.join(W, "s.o")
        r = subprocess.run([GCC, "-c", "-x", "assembler", "-o", o, SAMPLE_S], capture_output=True, text=True)
        if r.returncode == 0:
            live = subprocess.run([OBJDUMP, "-d", o], capture_output=True, text=True).stdout
            return live, committed, "live"
    return committed, committed, "committed"


def classes():
    """per instruction of the sample, in order: True (FP) / False (ok), from the comments of the .S"""
    out = []
    for l in open(SAMPLE_S, encoding="utf-8"):
        if l.startswith("//") or l.strip() in ("", ".text"):
            continue
        m = re.search(r"//\s*(FP|ok)\s*$", l)
        out.append(m.group(1) == "FP")
    return out


def sample_part(tools, quiet=False):
    """returns (failures, messages)"""
    msgs, bad = [], []
    dis, committed, how = disassembly()
    if dis is None:
        return ["no disassembly of the sample (toolchain absent and fpsimd_filter_sample.dis missing)"], msgs
    lines = [l for l in dis.split("\n") if l.count("\t") >= 2]
    cls = classes()
    if len(lines) != len(cls):
        bad.append("the sample disassembles to %d instructions, the .S classes %d" % (len(lines), len(cls)))
        return bad, msgs
    if how == "live" and committed is not None and dis[dis.index("Disassembly of section"):].rstrip() != committed[committed.index("Disassembly of section"):].rstrip():
        bad.append("the committed fpsimd_filter_sample.dis differs from the live disassembly")
    want = [l for l, c in zip(lines, cls) if c]
    wantn = [l for l, c in zip(lines, cls) if not c]
    got = run_filter(tools, "\n".join(lines) + "\n").split("\n")
    got = [g for g in got if g]
    # compare as multisets of "mnemonic\toperands" (the filter prints $3 TAB $4)
    def key(l):
        f = l.split("\t")
        return f[2] + ("\t" + f[3] if len(f) > 3 else "")
    wk = [key(l) for l in want]
    if sorted(got) != sorted(wk):
        missing = [k for k in wk if k not in got]
        extra = [g for g in got if g not in wk]
        bad.append("the filter printed %d lines, expected %d (the FP lines of the sample); missed %s; extra %s" % (len(got), len(wk), missing[:3], extra[:3]))
    msgs.append("sample: %d instructions (%s disassembly), the filter prints %d of the %d FP lines and %d of the %d clean ones"
                % (len(lines), how, len([g for g in got if g in wk]), len(wk), len([g for g in got if g not in wk]), len(wantn)))
    # the synthetic lines
    got2 = [g for g in run_filter(tools, "\n".join(l for l, _ in EXTRA) + "\n").split("\n") if g]
    for l, c in EXTRA:
        k = key(l)
        if c and k not in got2:
            bad.append("synthetic FP line not printed: %r" % l)
        if not c and k in got2:
            bad.append("synthetic clean line printed: %r" % l)
    msgs.append("synthetic lines: %d clean, %d FP (a symbol named b1/d0, the address column fadd0:, an immediate #0xb1, operand-only lines)"
                % (sum(1 for _, c in EXTRA if not c), sum(1 for _, c in EXTRA if c)))
    return bad, msgs


FAKE_OBJDUMP = """#!/bin/sh
# a fake objdump: -d prints the canned disassembly named by FT_DIS; anything else goes to the real tool
if [ "$1" = "-d" ]; then cat "$FT_DIS"; else exec %s "$@"; fi
"""


def scan_section(chk, disfile):
    fake = os.path.join(W, "fake-objdump")
    env = dict(os.environ, FT_DIS=disfile, RPI4_OBJDUMP=fake, RPI4_NM="/bin/true", RPI4_READELF="/bin/true")
    r = subprocess.run(["bash", chk, "/bin/true", "/bin/true"], capture_output=True, text=True, env=env)
    m = re.search(r"=== Checking for floating-point/SIMD instructions ===\n(.*?)(?==== Checking kernel8)", r.stdout, re.S)
    return m.group(1) if m else ""


def sub1(text, old, new):
    if text.count(old) != 1:
        print("ERROR (runner, not a pass): anchor found %d time(s), want 1: %r" % (text.count(old), old)); sys.exit(2)
    return text.replace(old, new)


OPALT = "        ops ~ /(^|[^A-Za-z0-9_.])[vqdshb]([0-9]|[12][0-9]|3[01])([^A-Za-z0-9_]|$)/"


def check_part(tools):
    """the check script's FP/SIMD section under a fake objdump (C3, 2.7). Returns (failures, messages)."""
    bad, msgs = [], []
    chk = os.path.join(tools, "check_rpi4_boot_image.sh")
    fake = os.path.join(W, "fake-objdump")
    open(fake, "w").write(FAKE_OBJDUMP % OBJDUMP)
    os.chmod(fake, 0o755)
    clean = os.path.join(W, "clean.dis")
    dirty = os.path.join(W, "dirty.dis")
    dis, _, _ = disassembly()
    cl = [l for l, c in zip([l for l in (dis or "").split("\n") if l.count("\t") >= 2], classes()) if not c]
    open(clean, "w").write("\n".join(cl) + "\n")
    open(dirty, "w").write("\n".join(cl + ["   80108:\t6e311e10 \teor\tv16.16b, v16.16b, v17.16b"]) + "\n")
    c = scan_section(chk, clean)
    d = scan_section(chk, dirty)
    if not ("[PASS] FP/SIMD scan controls hold" in c and "[PASS] no floating-point/SIMD instruction or register operand" in c and "[FAIL]" not in c):
        bad.append("check script, clean disassembly: %r" % c[:300])
    if not ("[FAIL] floating-point/SIMD instruction found" in d and "eor" in d and "[PASS] no floating-point" not in d):
        bad.append("check script, a disassembly with one operand-only SIMD line: %r" % d[:300])
    msgs.append("check script: clean disassembly -> controls PASS and scan PASS; one SIMD line -> FAIL naming it")
    # the broken-scan cases (C3): the tools directory is copied, the filter is spoiled, the check script must say the scan is broken
    def spoil(name, edit, want):
        t = os.path.join(W, "broken_tools")
        shutil.rmtree(t, ignore_errors=True)
        shutil.copytree(tools, t)
        edit(os.path.join(t, "rpi4_fpsimd_filter.sh"))
        sec = scan_section(os.path.join(t, "check_rpi4_boot_image.sh"), clean)
        if not ("[FAIL] the FP/SIMD scan is broken" in sec and want in sec and "[PASS] no floating-point/SIMD instruction" not in sec):
            bad.append("broken scan, %s: expected '[FAIL] the FP/SIMD scan is broken' with %r and no scan PASS, got %r" % (name, want, sec.strip()[:200]))
    def f_exit0(p): open(p, "w").write("#!/usr/bin/env bash\nexit 0\n")
    def f_cat(p): open(p, "w").write("#!/usr/bin/env bash\ncat\n")
    def f_noop(p):
        t0 = open(p).read()
        open(p, "w").write(sub1(t0, OPALT, "        0"))
    spoil("filter removed", os.remove, "missing or unreadable")
    spoil("filter replaced by exit 0", f_exit0, "(control mnemonic)")
    spoil("filter replaced by cat", f_cat, "(control clean)")
    spoil("filter without the operand alternative", f_noop, "(control operand)")
    msgs.append("broken scan: the filter removed / `exit 0` / `cat` / without the operand alternative -> '[FAIL] the FP/SIMD scan is broken', never the scan's PASS")
    return bad, msgs


def main_sample():
    bad, msgs = sample_part(TOOLS)
    b2, m2 = check_part(TOOLS)
    for m in msgs + m2:
        print("  [info] " + m)
    allbad = bad + b2
    for b in allbad:
        print("  [FAIL] " + b)
    if not allbad:
        print("  [PASS] fpsimd_filter_test: the sample (31 FP lines, 17 clean, registers 0-31), the synthetic lines and the check script's scan hold")
    return 1 if allbad else 0


# ------------------------------------------------------------------------------------------------ mutants
REG = "[vqdshb]([0-9]|[12][0-9]|3[01])"


def filter_mutants():
    M = []
    # (name, note, edit function on the filter text, expected-equivalent)
    M.append(("operand alternative dropped (back to R0468's list)", lambda t: sub1(t, "        ops ~ /(^|[^A-Za-z0-9_.])[vqdshb]([0-9]|[12][0-9]|3[01])([^A-Za-z0-9_]|$)/", "        0"), False))
    M.append(("register class restricted to v", lambda t: sub1(t, "[vqdshb]([0-9]", "[v]([0-9]"), False))
    M.append(("register class without h and b", lambda t: sub1(t, "[vqdshb]([0-9]", "[vqds]([0-9]"), False))
    M.append(("<...> removal dropped", lambda t: sub1(t, '    gsub(/<[^>]*>/, "", ops)\n', ""), False))
    M.append(("numeric immediates not removed", lambda t: sub1(sub1(t, '    gsub(/#?-?0x[0-9a-fA-F]+/, "", ops)\n', ""), '    gsub(/#-?[0-9]+/, "", ops)\n', ""), True))
    M.append(("the address column read (the mnemonic test on the whole line)", lambda t: sub1(t, "if (mn ~ /^(fmov|fadd|fsub|fmul|fdiv|fcvt)([^A-Za-z0-9_]|$)/", "if ($0 ~ /(fmov|fadd|fsub|fmul|fdiv|fcvt)/"), False))
    M.append(("fpcr added to the register class", lambda t: sub1(t, "ops ~ /(^|[^A-Za-z0-9_.])[vqdshb]", "ops ~ /(^|[^A-Za-z0-9_.])(fpcr|fpsr)|(^|[^A-Za-z0-9_.])[vqdshb]"), False))
    M.append(("register required at the start of the operand field only", lambda t: sub1(t, "ops ~ /(^|[^A-Za-z0-9_.])[vqdshb]", "ops ~ /^[vqdshb]"), False))
    # C4: numeric-range mutants (the first three survive revision 1's 34-line sample; revision 2's rows 9-31 and the x10-x29 lines kill them)
    M.append(("C4: [12][0-9] dropped from the register number", lambda t: sub1(t, "([0-9]|[12][0-9]|3[01])", "([0-9]|3[01])"), False))
    M.append(("C4: 3[01] dropped from the register number", lambda t: sub1(t, "([0-9]|[12][0-9]|3[01])", "([0-9]|[12][0-9])"), False))
    M.append(("C4: single digit only", lambda t: sub1(t, "([0-9]|[12][0-9]|3[01])", "([0-9])"), False))
    M.append(("C4: register class any letter [a-z]", lambda t: sub1(t, "[vqdshb]([0-9]", "[a-z]([0-9]"), False))
    return M


def check_mutants():
    """mutants of the CHECK SCRIPT (2.7, C3): each must make part 2's broken-scan cases fail"""
    M = []

    def no_controls(d):
        p = os.path.join(d, "check_rpi4_boot_image.sh")
        t = open(p).read()
        a = t.index("    CTL_MN=$(")
        e = t.index('if [ "${SCAN_OK}" = 1 ]; then\nFPSIMD=')
        open(p, "w").write(t[:a] + "    :\nfi\n" + t[e:])

    def no_ftest(d):
        p = os.path.join(d, "check_rpi4_boot_image.sh")
        t = open(p).read()
        open(p, "w").write(sub1(t, 'if ! { [ -f "${FILTER}" ] && [ -r "${FILTER}" ]; }; then', "if false; then"))

    M.append(("the embedded controls deleted from the check", no_controls))
    M.append(("the `[ -f ]` / `[ -r ]` test deleted from the check", no_ftest))
    return M


def main_mutants():
    # the unmutated tree must pass first
    if main_sample() != 0:
        print("ERROR: the unmutated tools do not pass the sample part"); return 2
    print("--- filter mutants (4.1, C4): each must make the sample part fail")
    killed = survived = equiv = 0
    for name, fn, equivalent in filter_mutants():
        d = os.path.join(W, "mut_tools")
        shutil.rmtree(d, ignore_errors=True)
        shutil.copytree(TOOLS, d)
        p = os.path.join(d, "rpi4_fpsimd_filter.sh")
        txt = open(p).read()
        open(p, "w").write(fn(txt))
        bad, _ = sample_part(d)
        if bad:
            killed += 1
            print("  [KILLED]   %s: %s" % (name, bad[0][:110]))
        elif equivalent:
            equiv += 1
            print("  [EQUIVALENT, stated] %s: survives every input objdump can print (Release Document, Gate 3)" % name)
        else:
            survived += 1
            print("  [SURVIVED] %s" % name)
    print("--- check-script mutants (2.7, C3): the broken-scan cases must fail")
    for name, fn in check_mutants():
        d = os.path.join(W, "mut_tools")
        shutil.rmtree(d, ignore_errors=True)
        shutil.copytree(TOOLS, d)
        fn(d)
        bad, _ = check_part(d)
        if bad:
            killed += 1
            print("  [KILLED]   %s: %s" % (name, bad[0][:110]))
        else:
            survived += 1
            print("  [SURVIVED] %s" % name)
    print("%d mutants killed, %d survived, %d equivalent (stated)" % (killed, survived, equiv))
    return 1 if survived else 0


try:
    rc = main_sample() if MODE in ("sample", "") else (main_mutants() if MODE == "--mutants" else 2)
finally:
    shutil.rmtree(W, ignore_errors=True)
sys.exit(rc)
PYEOF
