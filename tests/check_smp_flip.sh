#!/usr/bin/env bash
# R0539 (R-SMP-FLIP; ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"; specs/smp_flip.md 5.5) - THE STRUCTURAL CHECK of the flip.
#
# What the flip changes is small and declared (the default of AMINDS_SMP, two refusal texts, seven gated boot.S instructions, one fpcr read,
# the compact boot line, the FP/SIMD scan, three comments), and the rest of the project is held by the older checks, which this release amends
# only where they assert the OFF default or an unchanged file. These rules (F1-F10) are R0539's own; each has mutants in
# releases/R0539_SMP_Flip/tests/host/mutate_flip.sh and each mutant must be killed BY THE RULE IT TARGETS (Gate 2 C5).
#
#   F1 options, refusals and their texts (source, and scratch configures)     F2 boot.S: the hunk, its gating, its place, its registers
#   F3 the declared hunks: pinned (sha256) and reverse-applying to the base   F4 the fpcr proof: where it is, in the object, and its call sites
#   F5 the print structure: no printing in the release loop, the compact path under #ifndef SMP_LONG_LINES, G6's text, the nine terms
#   F6 the FP/SIMD scan: the sample and the controls (fpsimd_filter_test.sh) and the check script's wiring and prose
#   F7 the comments (the three new texts, the old phrases gone, the frozen spec annotated)
#   F8 FP-neutrality: the ON image with and without the hunk, per symbol                F9 the sitting rule's self-test
#   F10 the registration in the root CMakeLists.txt
# [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16: F1 reads the hash
# refusal's condition as lifted at its one site, `if(AMINDS_SMP AND NOT AMINDS_SMP_CORES)` (ADR-0081 D6.3; refusal (11) of D6.2), its
# R0535/R0539 text kept and "R0542: or give -DAMINDS_SMP_CORES=ON" added; F3 reverse-applies R0539's patches to the PRE-R0542 VIEW of each
# file (tests/r0542_frozen_view.py: smp_entry.S with its AM_CORES block resolved OFF; CMakeLists.txt and tests/check_smp_release.sh with
# R0542's own pinned declared patch reverse-applied first). Everything else of F1-F10 is unchanged.]
# [Annotated by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), D4 (S3 = sì): the
# PRE-R0542 VIEW of src/hal/rpi4/CMakeLists.txt now has a third layer, R0543's pinned declared patch (the computed default of
# AMINDS_SMP_CORES), reverse-applied first by tests/r0542_frozen_view.py; this comment is the only edit of this file and F3's text is unchanged.]
# An object or execution part that cannot run prints a separate [SKIP] line and never passes silently (Gate 4 accepts no SKIP).
#
# Usage:  bash tests/check_smp_flip.sh
# Environment:
#   FLIP_ROOT       the tree to check (default: the repository this script lives in); the mutation runner points it at a scratch copy
#   FLIP_GIT        a git repository holding the base commit (default: FLIP_ROOT)
#   FLIP_BUILD_DIR  a real default (AMINDS_SMP ON) build directory: F4 then reads ITS smp_rpi4.c.obj (otherwise the unit is compiled here)
#   FLIP_SKIP_RUN   comma-separated execution parts not to run (the mutation runner, for speed): F1fire (the scratch configures), F8 (the two
#                   builds), F6run (fpsimd_filter_test.sh), F9run (the self-test). Each skip is printed.
#   RPI4_TOOLCHAIN_BIN   the Arm toolchain's bin directory
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export FLIP_ROOT="${FLIP_ROOT:-$(cd "${HERE}/.." && pwd)}"
export FLIP_GIT="${FLIP_GIT:-${FLIP_ROOT}}"
export FLIP_BUILD_DIR="${FLIP_BUILD_DIR:-}"
export FLIP_SKIP_RUN="${FLIP_SKIP_RUN:-}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import hashlib, os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["FLIP_ROOT"]
sys.dont_write_bytecode = True                      # R0542 (ADR-0081 D16): the shared pre-R0542 view, without a __pycache__ in tests/
sys.path.insert(0, os.path.join(ROOT, "tests"))
import r0542_frozen_view as _R0542
GITR = os.environ["FLIP_GIT"]
BDIR = os.environ.get("FLIP_BUILD_DIR", "")
SKIPRUN = set(t for t in os.environ.get("FLIP_SKIP_RUN", "").split(",") if t)
TCB = os.environ["RPI4_TOOLCHAIN_BIN"]
SRC = os.path.join(ROOT, "src/hal/rpi4")
REL = os.path.join(ROOT, "releases/R0539_SMP_Flip")
HOSTD = os.path.join(REL, "tests/host")
DECL = os.path.join(HOSTD, "declared")
BASE = open(os.path.join(HOSTD, "base_commit.txt")).read().strip()
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configures type -DAMINDS_KICKSTART_ROM=ON; the ROM variable and the ROM-absent SKIPs are deleted: the ROM was only the build's input.]
GCC = os.path.join(TCB, "aarch64-none-elf-gcc")
OBJDUMP = os.path.join(TCB, "aarch64-none-elf-objdump")
HAVE_CROSS = os.path.exists(GCC) and os.path.exists(OBJDUMP)
CC = os.environ.get("CC", "cc")
# the Francesco words and date that N11 pins into the source (a placeholder left in the source fails F7)
RAT_DATE = "2026-10-10"
RAT_WORDS = "A-Q1: sì; C1 a; C8 ramo"
# F3's pins: the sha256 of the five declared-hunk patches (cut at the end of Gate 3; a re-cut fails F3 until the pin is reviewed and changed here)
PINS = {
    "src__hal__rpi4__CMakeLists.txt.patch": "a1cbb68c86685db06cc444577ee31f67af522d41b9f34b3c8ee56d42f6bf7449",
    "src__hal__rpi4__boot.S.patch": "1851b8deef5a44b70563b3340fc4396b1579f268f53df08481224179b184eec1",
    "src__hal__rpi4__smp_entry.S.patch": "ffbbbc0e9920380d2beede0a42f6339cf298da1faf9cc4f8b7d36afc34408497",
    # R0541 (ADR-0079 D6, E-LPROF deleted; ADR-0080, RATIFIED by Francesco 2026-10-11): the hunk re-cut without the line profile's option (was 9f5bf7a1...)
    "src__hal__rpi4__smp_rpi4.c.patch": "bdc650b5e54c09ce293a979aac32547e3de0255ca90b8da8da741024139c31e4",
    "tests__check_smp_release.sh.patch": "dd741ef6e75289cb1adce98c89869a7151f37936acfbcfe9cb836351c8cd8be1",
}
results = []


def rule(name, ok, msg):
    results.append(ok)
    print("  [%s] %s: %s" % ("PASS" if ok else "FAIL", name, msg))


def skip(name, msg):
    print("  [SKIP] %s: %s" % (name, msg))


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def git_show(path):
    r = subprocess.run(["git", "-C", GITR, "show", "%s:%s" % (BASE, path)], capture_output=True)
    return r.stdout if r.returncode == 0 else None


def norm(s):
    """one line, comment leaders and runs of blanks gone: for phrase searches across wrapped comments"""
    return re.sub(r"\s+", " ", re.sub(r"(?m)^\s*(?:\*|#|//)\s?", " ", s))



def strip_comments(s):
    """Remove /* */ and // comments, leaving string literals intact (C and the .S, which uses /* */ only)."""
    out, i, n = [], 0, len(s)
    while i < n:
        c = s[i]
        if c == '"':
            j = i + 1
            while j < n and s[j] != '"':
                j += 2 if s[j] == "\\" else 1
            out.append(s[i:j + 1]); i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and s[j] != "'" and s[j] != "\n":
                j += 2 if s[j] == "\\" else 1
            out.append(s[i:j + 1]); i = j + 1
        elif s.startswith("/*", i):
            j = s.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("\n" * s.count("\n", i, j)); i = j
        elif s.startswith("//", i):
            j = s.find("\n", i)
            i = n if j < 0 else j
        else:
            out.append(c); i += 1
    return "".join(out)


def functions(code):
    """Top-level C function bodies: {name: body} by brace matching at depth 0 (R0534's helper)."""
    res, depth, i, n = {}, 0, 0, len(code)
    start_sig, name, body_start = 0, None, 0
    while i < n:
        c = code[i]
        if c == '"':
            j = i + 1
            while j < n and code[j] != '"':
                j += 2 if code[j] == "\\" else 1
            i = j + 1; continue
        if c == "{":
            if depth == 0:
                sig = code[start_sig:i].strip()
                name = None
                if sig.endswith(")") and "=" not in sig:   # the identifier before the LAST parenthesised group (not __attribute__)
                    d_, k_ = 0, len(sig) - 1
                    while k_ >= 0:
                        d_ += 1 if sig[k_] == ")" else (-1 if sig[k_] == "(" else 0)
                        if d_ == 0:
                            break
                        k_ -= 1
                    m = re.search(r"(\w+)\s*$", sig[:k_]) if k_ > 0 else None
                    name = m.group(1) if m else None
                body_start = i + 1
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                if name:
                    res.setdefault(name, code[body_start:i])
                start_sig = i + 1
                name = None
        elif c == ";" and depth == 0:
            start_sig = i + 1
        elif c == "#" and depth == 0:
            j = code.find("\n", i)
            j = n if j < 0 else j
            start_sig = j
            i = j; continue
        i += 1
    return res


tmpd = tempfile.mkdtemp(prefix="r0539_chk.")
print("=== R0539 SMP flip: structural check (%s) ===" % ROOT)

# ---------------------------------------------------------------- F1 options, refusals, texts
bad = []
CM = read(os.path.join(SRC, "CMakeLists.txt"))
CMC = re.sub(r"(?m)#.*$", "", CM)
# R0541 (ADR-0079 D6, E-LPROF deleted; ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the line profile's option is gone
for o, dflt in (("AMINDS_SMP", "ON"), ("AMINDS_SMP_FAULT_TEST", "OFF"), ("AMINDS_SMP_BARRIER", "OFF")):
    if not re.search(r'option\(\s*%s\s+"[^"]*"\s+%s\s*\)' % (o, dflt), CMC):
        bad.append("%s is not an option defaulting %s" % (o, dflt))
m_probe = re.search(r'if\s*\(\s*AMINDS_SMP\s+AND\s+AMINDS_SUBSTRATE_PROBE\s*\)\s*message\s*\(\s*FATAL_ERROR\s+"(R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused[^"]*)"', CMC, re.S)
m_hash = re.search(r'if\s*\(\s*AMINDS_SMP\s+AND\s+NOT\s+AMINDS_SMP_CORES\s*\)\s*message\s*\(\s*FATAL_ERROR\s+"(R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused[^"]*)"', CMC, re.S)   # R0542 (ADR-0081 D6.3): the lift
if not m_probe:
    bad.append("the probe refusal (if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE) ... R0535 prefix) is missing")
elif "R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF" not in re.sub(r"\s+", " ", m_probe.group(1)):
    bad.append("the probe refusal does not say 'R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF'")
if not m_hash:
    bad.append("the hash refusal (if(AMINDS_SMP) ... R0535 prefix) is missing")
else:
    t = re.sub(r"\s+", " ", m_hash.group(1))
    if "R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF" not in t:
        bad.append("the hash refusal does not say 'R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF'")
    if "the hash image is the proof that the board computes what the host computes" not in t or "(ADR-0078 D2)" not in t:
        bad.append("the hash refusal does not state its corrected reason (ADR-0078 D2)")
    if "would corrupt" in t:
        bad.append("the hash refusal still states the old reason ('would corrupt')")
fire = ""
if "F1fire" in SKIPRUN:
    skip("F1 (fire)", "FLIP_SKIP_RUN=F1fire (the mutation runner; the unmutated run and the F1 mutants run it)")
elif not HAVE_CROSS:
    skip("F1 (fire)", "no cross toolchain: the option matrix is not configured")
else:
    tc = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
    HA, PR = ["-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=ON"], ["-DAMINDS_SUBSTRATE_PROBE=ON"]
    # (label, args, needs the ROM, expected: None = configures, else the refusal text, text expected in the configure output)
    combos = [("the default plain image", [], False, None, "R0535 secondary release: ON"),
              ("the probe with the default", PR, False, "build the probe image with -DAMINDS_SMP=OFF", None),
              ("the board hash with the default", HA, True, "build the hash image with -DAMINDS_SMP=OFF", None),
              ("the probe with -DAMINDS_SMP=OFF", ["-DAMINDS_SMP=OFF"] + PR, False, None, "R0535 secondary release: OFF"),
              ("the board hash with -DAMINDS_SMP=OFF", ["-DAMINDS_SMP=OFF"] + HA, True, None, "R0535 secondary release: OFF"),
              ("the barrier alone", ["-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=ON"], True, None, "R0535 secondary release: ON"),
              ("the barrier with -DAMINDS_SMP=OFF", ["-DAMINDS_SMP=OFF", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=ON"], True,
               "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_SMP=ON", None)]
    fired = []
    for nm_, args, needs_rom, refusal, stdout_has in combos:
        d = tempfile.mkdtemp(prefix="r0539_f1.")           # outside every work tree: the ROM placement rule allows it; removed at once
        try:
            r = run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=f1"] + args)
        finally:
            shutil.rmtree(d, ignore_errors=True)
        out = re.sub(r"\s+", " ", r.stdout + r.stderr)
        if refusal is None:
            if r.returncode != 0:
                bad.append("configure %s: rc %d, expected to configure (%s)" % (nm_, r.returncode, out[-160:]))
            elif stdout_has and stdout_has not in out:
                bad.append("configure %s: '%s' not printed" % (nm_, stdout_has))
            else:
                fired.append(nm_ + " OK")
        else:
            if r.returncode == 0 or refusal not in out:
                bad.append("configure %s: rc %d, refusal text %s" % (nm_, r.returncode, "present" if refusal in out else "absent"))
            else:
                fired.append(nm_ + " refused")
    fire = "; scratch configures: %s" % ", ".join(fired)
rule("F1", not bad, "AMINDS_SMP ON, the fault test / barrier OFF; the probe and hash refusals keep their R0535 prefixes and say what to type; the hash reason is the corrected one" + fire if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F2 boot.S
bad = []
HUNK = ["mrs x0, cptr_el2", "bic x0, x0, #(1 << 10)", "msr cptr_el2, x0", "mrs x0, cpacr_el1", "orr x0, x0, #(3 << 20)", "msr cpacr_el1, x0", "isb"]


def pp(path, defs):
    return run([CC, "-E", "-P", "-x", "assembler-with-cpp"] + defs + [path]).stdout


def lines_of(t):
    return [re.sub(r"\s+", " ", l).strip() for l in t.splitlines() if l.strip()]


bootS = os.path.join(SRC, "boot.S")
base_boot = git_show("src/hal/rpi4/boot.S")
if base_boot is None:
    bad.append("no base boot.S at %s in %s" % (BASE[:8], GITR))
else:
    bd = os.path.join(tmpd, "basepp")
    os.makedirs(bd, exist_ok=True)
    open(os.path.join(bd, "boot.S"), "wb").write(base_boot)
    base_pp = pp(os.path.join(bd, "boot.S"), [])
    off, on = pp(bootS, []), pp(bootS, ["-DAMINDS_SMP=1"])
    r0534 = os.path.join(ROOT, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp")
    if off != base_pp:
        bad.append("boot.S preprocessed without AMINDS_SMP differs from the base's")
    if os.path.exists(r0534) and off != read(r0534):
        bad.append("boot.S preprocessed without AMINDS_SMP differs from R0534's boot_S_baseline.pp")
    bl, ol = lines_of(base_pp), lines_of(on)
    idx = [i for i, l in enumerate(bl) if l == "msr mdcr_el2, x0"]
    if len(idx) != 1:
        bad.append("the base has %d 'msr mdcr_el2, x0'" % len(idx))
    else:
        i = idx[0]
        if i + 1 >= len(bl) or bl[i + 1] != "ldr x0, =0x30D00800":
            bad.append("the base line after 'msr mdcr_el2, x0' is not 'ldr x0, =0x30D00800'")
        want = bl[:i + 1] + HUNK + bl[i + 1:]
        if ol != want:
            k = next((n for n in range(min(len(ol), len(want))) if ol[n] != want[n]), min(len(ol), len(want)))
            bad.append("boot.S with AMINDS_SMP is not the base plus exactly the seven lines after 'msr mdcr_el2, x0' (first difference at line %d: %r against %r)"
                       % (k, ol[k] if k < len(ol) else None, want[k] if k < len(want) else None))
        eret = [n for n, l in enumerate(ol) if l == "eret"]
        if not eret or not (i + 1 + len(HUNK) <= eret[0]):
            bad.append("the hunk does not lie before eret")
    if "msr mdcr_el2, x0" in ol:
        seg = ol[ol.index("msr mdcr_el2, x0") + 1:][:len(HUNK)]
        gp = [l for l in seg if re.search(r"\b[xw](?!0\b)\d+\b", l)]
        if gp:
            bad.append("the hunk names a general register other than x0: %s" % gp[:2])
    code = strip_comments(read(bootS))
    regs = re.findall(r"#ifdef AMINDS_SMP\n(.*?)#endif", code, re.S)
    if len(regs) != 1 or lines_of(regs[0]) != HUNK:
        bad.append("boot.S does not hold exactly one '#ifdef AMINDS_SMP ... #endif' region with the seven lines (found %d region(s))" % len(regs))
rule("F2", not bad, "boot.S: the OFF preprocessing is the base's and R0534's baseline; the ON preprocessing is the base plus exactly the seven lines of 2.2, after 'msr mdcr_el2, x0' and before 'ldr x0, =0x30D00800', x0 only, before eret, under one #ifdef AMINDS_SMP" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F3 the declared hunks
bad = []
present = sorted(os.listdir(DECL)) if os.path.isdir(DECL) else []
if present != sorted(PINS):
    bad.append("tests/host/declared holds %s, not exactly the five declared patches %s" % (present, sorted(PINS)))
for name, pin in sorted(PINS.items()):
    pf = os.path.join(DECL, name)
    if not os.path.exists(pf):
        bad.append("%s is missing" % name); continue
    h = hashlib.sha256(open(pf, "rb").read()).hexdigest()
    if h != pin:
        bad.append("%s: sha256 %s is not the pinned %s" % (name, h[:16], pin[:16]))
    rel = name[:-len(".patch")].replace("__", "/")
    cur = os.path.join(ROOT, rel)
    _pre = _R0542.pre_r0542(ROOT, rel, open(cur, "rb").read()) if os.path.exists(cur) else None   # R0542 (ADR-0081 D16): the pre-R0542 view
    if _pre is None:
        bad.append("%s: the pre-R0542 view cannot be made (R0542's declared patch missing, its pin wrong, or it does not reverse-apply)" % rel); continue
    cur = os.path.join(tmpd, "pre_" + name)
    open(cur, "wb").write(_pre)
    out = os.path.join(tmpd, "rev_" + name)
    r = run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, cur, pf])
    bb = git_show(rel)
    if rel == "src/hal/rpi4/CMakeLists.txt" and bb is not None:
        # R0541 (ADR-0079 D6.3: E-LPROF deleted, Gate 3 commit 1; ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i
        # gruppi."): this file lost the line profile's block after the base was cut, so the base blob is compared with the same deletion
        # applied - R0537's own hunks of the file (88848b33) reverse-applied with zero fuzz. Nothing else of the rule changes.
        bt = os.path.join(tmpd, "elprof_base_CMakeLists.txt")
        open(bt, "wb").write(bb)
        lp = subprocess.run(["git", "-C", GITR, "show", "88848b33", "--", rel], capture_output=True)
        pr = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", bt + ".out", bt], input=lp.stdout, capture_output=True)
        bb = open(bt + ".out", "rb").read() if lp.returncode == 0 and pr.returncode == 0 else None
    if r.returncode != 0 or bb is None:
        bad.append("%s does not reverse-apply to %s with zero fuzz (%s)" % (name, rel, (r.stdout + r.stderr).strip()[:80]))
    elif open(out, "rb").read() != bb:
        bad.append("%s reverse-applied to %s does not give the base blob at %s" % (name, rel, BASE[:8]))
rule("F3", not bad, "the five declared patches are the only files in tests/host/declared, their sha256 are the pinned ones, and each reverse-applies (patch -R -F 0) to exactly the base blob" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F4 the fpcr proof
bad = []
C_RAW = read(os.path.join(SRC, "smp_rpi4.c"))
C = strip_comments(C_RAW)
CF = functions(C)
body = CF.get("smp_rpi4_core0_vectors", "")
iv, ir = body.find("smp_wr_vbar_el1("), body.find("smp_rd_fpcr(")
if iv < 0 or ir < 0 or not iv < ir:
    bad.append("smp_rpi4_core0_vectors does not call smp_wr_vbar_el1 and then smp_rd_fpcr")
if len(re.findall(r"\bsmp_rd_fpcr\s*\(", body)) != 1:
    bad.append("smp_rpi4_core0_vectors calls smp_rd_fpcr %d times (want exactly 1)" % len(re.findall(r"\bsmp_rd_fpcr\s*\(", body)))
others = [nm_ for nm_, b in CF.items() if nm_ != "smp_rpi4_core0_vectors" and re.search(r"\bsmp_rd_fpcr\s*\(", b)]
if others:
    bad.append("smp_rd_fpcr is called from %s as well" % others)
if len(re.findall(r'mrs\s+%0,\s*fpcr', C)) != 1:
    bad.append("the seam's 'mrs %%0, fpcr' occurs %d times in smp_rpi4.c (want 1)" % len(re.findall(r'mrs\s+%0,\s*fpcr', C)))
MAINC = strip_comments(read(os.path.join(SRC, "main.c")))
i_v = [m.start() for m in re.finditer(r"\bsmp_rpi4_core0_vectors\s*\(\s*\)\s*;", MAINC)]
i_m = [m.start() for m in re.finditer(r"\bmmu_enable\s*\(\s*\)\s*;", MAINC)]
i_r = [m.start() for m in re.finditer(r"\bsmp_rpi4_release_all\s*\(\s*\)\s*;", MAINC)]
if len(i_v) != 1 or len(i_m) != 1 or len(i_r) != 1 or not (i_v[0] < i_m[0] < i_r[0]):
    bad.append("main.c: smp_rpi4_core0_vectors() / mmu_enable() / smp_rpi4_release_all() are not once each, in that order (%s %s %s)" % (i_v, i_m, i_r))
elif not re.search(r"#ifdef AMINDS_SMP\s*smp_rpi4_core0_vectors\s*\(\s*\)\s*;\s*#endif", MAINC):
    bad.append("main.c: smp_rpi4_core0_vectors() is not alone under #ifdef AMINDS_SMP")
OBJ_C = None
if BDIR:
    OBJ_C = os.path.join(BDIR, "CMakeFiles/aminds_rpi4_boot.dir/smp_rpi4.c.obj")
    if not os.path.exists(OBJ_C):
        OBJ_C = None
        skip("F4 (object)", "FLIP_BUILD_DIR=%s has no smp_rpi4.c.obj" % BDIR)
elif HAVE_CROSS:
    OBJ_C = os.path.join(tmpd, "smp_rpi4.c.obj")
    r = run([GCC, "-c", "-O3", "-mcpu=cortex-a72", "-fno-lto", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only", "-std=gnu17", "-I", SRC, "-DAMINDS_SMP=1",
             "-o", OBJ_C, os.path.join(SRC, "smp_rpi4.c")])
    if r.returncode != 0:
        bad.append("smp_rpi4.c does not compile with the project's flags: " + r.stderr[:200])
        OBJ_C = None
else:
    skip("F4 (object)", "no cross toolchain at %s" % TCB)
objmsg = ""
if OBJ_C:
    txt = run([OBJDUMP, "-d", OBJ_C]).stdout
    syms = {}
    cur = None
    for l in txt.splitlines():
        m = re.match(r"^[0-9a-f]+ <([^>]+)>:$", l)
        if m:
            cur = m.group(1); syms[cur] = []; continue
        m = re.match(r"\s*[0-9a-f]+:\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$", l)
        if m and cur:
            syms[cur].append((m.group(1), m.group(2).split("//")[0].strip()))
    allfp = [(s, i) for s, v in syms.items() for i in v if i[0] == "mrs" and re.search(r",\s*fpcr$", i[1])]
    f = syms.get("smp_rpi4_core0_vectors", [])
    k = next((n for n, i in enumerate(f) if i[0] == "msr" and i[1].startswith("vbar_el1,")), -1)
    if k < 0 or k + 1 >= len(f) or f[k + 1][0] != "isb":
        bad.append("object: smp_rpi4_core0_vectors has no 'msr vbar_el1' followed by 'isb'")
    else:
        after = [i for i in f[k + 2:] if i[0] == "mrs" and re.search(r",\s*fpcr$", i[1])]
        if len(after) != 1:
            bad.append("object: smp_rpi4_core0_vectors has %d 'mrs xN, fpcr' after the isb (want exactly 1)" % len(after))
    if len(allfp) != 1 or allfp[0][0] != "smp_rpi4_core0_vectors":
        bad.append("object: 'mrs ..., fpcr' occurs %d time(s) in the unit, in %s (want once, in smp_rpi4_core0_vectors)" % (len(allfp), sorted(set(s for s, _ in allfp))))
    objmsg = "; object (%s): msr vbar_el1, isb, one mrs fpcr, and no other fpcr read in the unit" % os.path.basename(OBJ_C)
rule("F4", not bad, "smp_rpi4_core0_vectors writes VBAR_EL1 and then reads fpcr once (the only fpcr read in smp_rpi4.c); main.c calls it once, under #ifdef AMINDS_SMP, before mmu_enable and before release_all" + objmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F5 print structure
bad = []
ra = CF.get("smp_rpi4_release_all", "")
loop = None
for m in re.finditer(r"\bfor\s*\([^)]*\)\s*\{", ra):          # the loop that releases the cores (the canary loop comes first)
    d_, j = 1, m.end()
    while j < len(ra) and d_:
        d_ += 1 if ra[j] == "{" else (-1 if ra[j] == "}" else 0)
        j += 1
    if "smp_release_core(" in ra[m.end():j - 1]:
        loop = ra[m.end():j - 1]
        break
if loop is None:
    bad.append("smp_rpi4_release_all has no for loop that calls smp_release_core")
else:
    if re.search(r"\buart0_puts\s*\(|\bsmp_print_\w+\s*\(|\bsmp_put_\w+\s*\(", loop):
        bad.append("the release loop prints (uart0_puts / smp_print_* / smp_put_*): printing waits for the third core")
if not re.search(r"#ifndef SMP_LONG_LINES\s*static void smp_print_compact\s*\(", C):
    bad.append("smp_print_compact is not defined under #ifndef SMP_LONG_LINES")
if not re.search(r"#ifndef SMP_LONG_LINES\s*if\s*\(\s*nominal\s*\)\s*\{\s*smp_print_compact\s*\(\s*o\s*\)\s*;\s*return\s*;\s*\}\s*#else\s*\(void\)\s*nominal\s*;\s*#endif", C):
    bad.append("the compact path in smp_rpi4_release_all is not exactly '#ifndef SMP_LONG_LINES if (nominal) { smp_print_compact(o); return; } #else (void)nominal; #endif'")
dm = re.findall(r"#if\s+([^\n]*)\n\s*#define\s+SMP_LONG_LINES\b[^\n]*\n\s*#endif", C)
# R0541 (ADR-0079 D6, E-LPROF deleted; ADR-0080, RATIFIED by Francesco 2026-10-11): the research images that print the long lines are two
if len(dm) != 1 or sorted(re.findall(r"defined\((\w+)\)", dm[0])) != sorted(["AMINDS_SMP_FAULT_TEST", "AMINDS_SMP_BARRIER"]) \
        or re.sub(r"defined\(\w+\)|\|\||\s", "", dm[0]) != "":
    bad.append("SMP_LONG_LINES is not defined exactly for AMINDS_SMP_FAULT_TEST || AMINDS_SMP_BARRIER (found %s)" % dm)
if len(re.findall(r"#\s*define\s+SMP_LONG_LINES\b", C)) != 1:
    bad.append("SMP_LONG_LINES is defined %d times in smp_rpi4.c" % len(re.findall(r"#\s*define\s+SMP_LONG_LINES\b", C)))
pc = CF.get("smp_print_compact", "")
lits = re.findall(r'uart0_puts\(\s*"((?:[^"\\]|\\.)*)"\s*\)', pc)
G6_HEAD = "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us="
if lits != [G6_HEAD, "/", "\\n"]:
    bad.append("smp_print_compact's string literals are %s, not [G6's head, '/', '\\n']" % lits)
nom = CF.get("smp_nominal", "")
terms = [("the release result", r"o->result\s*!=\s*SMP_R_ARRIVED"), ("fp_ok", r"j\.fp_ok"), ("join_ok", r"j\.join_ok"), ("stk_ok", r"j\.stk_ok"),
         ("hyp_b", r"j\.hyp_b"), ("hyp_c", r"j\.hyp_c"), ("e_f_valid", r"r->e_f_valid\s*==\s*0u"), ("l_f_valid", r"r->l_f_valid\s*==\s*0u"),
         ("l_state", r"r->l_state\s*!=\s*SMP_ST_FAULT")]
miss = [n_ for n_, rx in terms if not re.search(rx, nom)]
if miss:
    bad.append("smp_nominal lacks the term(s): %s" % miss)
if re.search(r"\|\|", nom):
    bad.append("smp_nominal combines terms with || (all nine must hold)")
if len(re.findall(r"\bsmp_judge\s*\(", C)) < 3:
    bad.append("smp_judge is not the one definition used by smp_nominal and smp_print_arrived")
if not re.search(r"int nominal\s*=\s*1\s*;", ra):
    bad.append("nominal is not initialised to 1 in smp_rpi4_release_all")
rule("F5", not bad, "no printing in the release loop; the compact path and smp_print_compact are under #ifndef SMP_LONG_LINES; SMP_LONG_LINES is defined for exactly the three research options; G6's text is 3.2's; smp_nominal holds the nine terms" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F6 the FP/SIMD scan
bad = []
CHK = read(os.path.join(ROOT, "tools/check_rpi4_boot_image.sh"))
FLT = os.path.join(ROOT, "tools/rpi4_fpsimd_filter.sh")
if not os.path.isfile(FLT):
    bad.append("tools/rpi4_fpsimd_filter.sh is missing")
for need, why in (('FILTER="$(dirname "${BASH_SOURCE[0]}")/rpi4_fpsimd_filter.sh"', "the filter path"), ('[ -f "${FILTER}" ] && [ -r "${FILTER}" ]', "the readable-file test"),
                  ('| bash "${FILTER}")', "the image pipe through the filter"), ("control mnemonic", "the mnemonic control"), ("control operand", "the operand control"),
                  ("control clean", "the clean control"), ("1e222820", "the mnemonic control's line"), ("6e311e10", "the operand control's line"), ("d53b4400", "the clean control's line"),
                  ("the FP/SIMD scan is broken", "the broken-scan message"),
                  ("no floating-point/SIMD instruction or register operand in disassembly (instruction columns)", "the PASS text")):
    if need not in CHK:
        bad.append("tools/check_rpi4_boot_image.sh lacks %s (%r)" % (why, need))
for old in ("in an image whose CPACR_EL1 is never configured", "core 0 never configures CPACR_EL1; R0535 cores 1-3 enable FP/SIMD only in AMINDS_SMP images",
            "CPACR_EL1 is still never configured", "no floating-point/SIMD instructions in disassembly (mnemonic column)"):
    if old in norm(CHK):
        bad.append("tools/check_rpi4_boot_image.sh still says %r" % old)
if "AMINDS_SMP=OFF" not in CHK:
    bad.append("the check's prose does not qualify the 'never configured' premise to AMINDS_SMP=OFF images")
if "F6run" in SKIPRUN:
    skip("F6 (sample and controls)", "FLIP_SKIP_RUN=F6run (the mutation runner; the unmutated run and the F6 mutants run it)")
else:
    r = run(["bash", os.path.join(HOSTD, "fpsimd_filter_test.sh")], env=dict(os.environ, FLIP_TOOLS_DIR=os.path.join(ROOT, "tools")))
    if r.returncode != 0:
        bad.append("fpsimd_filter_test.sh fails: %s" % (r.stdout + r.stderr).strip().splitlines()[-1][:160])
rule("F6", not bad, "the operand filter passes 4.1's 48-instruction sample (31 FP lines, 17 clean, registers 0-31), the check script pipes the image through it, refuses when it is absent and runs the three embedded controls first; its prose is qualified" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F7 the comments
bad = []
boot_t, entry_t, cm_t = norm(read(os.path.join(SRC, "boot.S"))), norm(read(os.path.join(SRC, "smp_entry.S"))), norm(CM)
RATIFIED = 'RATIFIED by Francesco %s, "%s"' % (RAT_DATE, RAT_WORDS)
for nm_, t, phrase in (
        ("CMakeLists.txt comment", cm_t, "R0539 (ADR-0078 D1, " + RATIFIED + ") flipped the default to ON"),
        ("boot.S hunk comment", boot_t, "R0539 (ADR-0078 D3, " + RATIFIED + "; R-SMP-FP0"),
        ("boot.S header comment", boot_t, "(the default since R0539, ADR-0078 D1)"),
        ("boot.S header comment", boot_t, "are not expected to reach _start at all"),
        ("smp_entry.S fault-test comment", entry_t, "core 0's [SMP] boot lines (printed synchronously right after the releases) are out before any fault"),
        ("smp_entry.S fault-test comment", entry_t, "(R0535 Gate 4 F3, reworded by R0539)")):
    if re.sub(r"\s+", " ", phrase) not in t:
        bad.append("%s lacks %r" % (nm_, phrase[:70]))
if "<date>" in boot_t or "<date>" in cm_t or "<his words>" in boot_t or "<his words>" in cm_t:
    bad.append("a placeholder '<date>' / '<his words>' is left in the source")
for nm_, t, phrase in (("boot.S", boot_t, "Cores 1-3 are independently re-checked and parked here via MPIDR_EL1"), ("boot.S", boot_t, "rather than relying on the firmware's own undocumented spin-table parking behavior"),
                       ("smp_entry.S", entry_t, "so the boot lines and the first status lines are out first"),
                       ("CMakeLists.txt", cm_t, "Flipping the default is R-SMP-FLIP's (ADR-0074 D1.5), not this release's"),
                       ("CMakeLists.txt", cm_t, "special kernels only). OFF by default, and with it OFF the shipped images are BYTE-IDENTICAL")):
    if phrase in t:
        bad.append("%s still holds the old phrase %r" % (nm_, phrase[:60]))
BSEQ = norm(read(os.path.join(ROOT, "releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md")))
if ('[Annotated by ADR-0078 (R0539), RATIFIED by Francesco %s ("%s")' % (RAT_DATE, RAT_WORDS)) not in BSEQ:
    bad.append("releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md lacks the annotation by ADR-0078 with Francesco's words")
if "would replace this parking loop with real spin-table wakeup logic, not remove it" not in BSEQ:
    bad.append("the frozen text of boot_sequence.md was rewritten (its sentence is gone)")
rule("F7", not bad, "the three new comments and the ratification words/date are in the source, the old phrases are gone, the frozen spec is annotated (and its text kept)" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F8 FP-neutrality
bad = []
if "F8" in SKIPRUN:
    skip("F8", "FLIP_SKIP_RUN=F8 (the mutation runner; the unmutated run and the F8 mutants run it)")
elif not HAVE_CROSS:
    skip("F8", "no cross toolchain at %s" % TCB)
else:
    scr = os.path.join(tmpd, "nohunk")
    os.makedirs(scr)
    for dname in ("src", "include", "third_party", "tools", "firmware", "reference"):
        if os.path.isdir(os.path.join(ROOT, dname)):
            shutil.copytree(os.path.join(ROOT, dname), os.path.join(scr, dname), ignore=shutil.ignore_patterns("build*"))
    bs = read(os.path.join(scr, "src/hal/rpi4/boot.S"))
    a = bs.find("#ifdef AMINDS_SMP\n")
    b = bs.find("#endif\n", a)
    if a < 0 or b < 0:
        bad.append("no '#ifdef AMINDS_SMP ... #endif' in boot.S to delete")
    else:
        open(os.path.join(scr, "src/hal/rpi4/boot.S"), "w", encoding="utf-8").write(bs[:a] + bs[b + len("#endif\n"):])
    elfs, flags = {}, {}
    for tag, tree in (("on", ROOT), ("nohunk", scr)):
        bdir = os.path.join(tmpd, "b_" + tag)
        r = run(["cmake", "-B", bdir, "-S", os.path.join(tree, "src/hal/rpi4"), "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(tree, "tools/rpi4-baremetal.toolchain.cmake"), "-DAMINDS_IMAGE_NAME=f8"])
        if r.returncode == 0:
            r = run(["cmake", "--build", bdir, "-j4"])
        if r.returncode != 0:
            bad.append("the %s build fails: %s" % (tag, (r.stdout + r.stderr).strip()[-160:])); break
        elfs[tag] = os.path.join(bdir, "aminds_rpi4_boot.elf")
        fm = read(os.path.join(bdir, "CMakeFiles/aminds_rpi4_boot.dir/flags.make"))
        flags[tag] = fm.replace(bdir, "@BUILD@").replace(tree, "@TREE@")
    f8msg = ""
    if len(elfs) == 2:
        def funcs(elf):
            out = run([OBJDUMP, "-d", "--no-show-raw-insn", elf]).stdout
            d, cur = {}, None
            for l in out.split("\n"):
                m = re.match(r"^[0-9a-f]+ <(.+)>:$", l)
                if m:
                    cur = m.group(1); d[cur] = []; continue
                m = re.match(r"^\s*[0-9a-f]+:\t(.*)$", l)
                if m and cur:
                    t = m.group(1)
                    t = re.sub(r"<[^>]*>", "<>", t)
                    t = re.sub(r"\b[0-9a-f]{5,6}\b", "ADDR", t)        # branch targets and literal addresses
                    t = re.sub(r"\s*//.*$", "", t)
                    t = re.sub(r"#-?0x[0-9a-f]+", "#X", t)
                    d[cur].append(re.sub(r"\s+", " ", t).strip())
            return d
        fa, fb = funcs(elfs["on"]), funcs(elfs["nohunk"])
        if set(fa) != set(fb):
            bad.append("the symbol sets differ: only in the ON image %s, only without the hunk %s" % (sorted(set(fa) - set(fb))[:4], sorted(set(fb) - set(fa))[:4]))
        diff = sorted(k for k in fa if k in fb and fa[k] != fb[k])
        if diff != ["hang", "primary_core"]:
            bad.append("the functions whose masked instruction streams differ are %s, not exactly [hang, primary_core]" % diff)
        elif len(fa["primary_core"]) - len(fb["primary_core"]) != 7:
            bad.append("primary_core grows by %d instructions, not 7" % (len(fa["primary_core"]) - len(fb["primary_core"])))
        if flags["on"] != flags["nohunk"]:
            bad.append("flags.make differs between the ON build and the same tree without the hunk")
        if "-mgeneral-regs-only" not in flags["on"] or "-mgeneral-regs-only" not in flags["nohunk"]:
            bad.append("-mgeneral-regs-only is not in both builds' flags.make")
        f8msg = "; %d symbols, differing set %s, flags.make equal and holding -mgeneral-regs-only" % (len(fa), diff)
    rule("F8", not bad, "the ON image and the same tree without the boot.S hunk differ, per symbol and with addresses masked, in exactly {hang, primary_core}%s" % f8msg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F9 the sitting rule
bad = []
RULE = os.path.join(HOSTD, "flip_sitting_rule.py")
if "F9run" in SKIPRUN:
    skip("F9", "FLIP_SKIP_RUN=F9run (the mutation runner; the unmutated run and the F9 mutants run it)")
else:
    r = run([sys.executable, "-I", "-B", RULE, "--selftest"])
    last = (r.stdout.strip().splitlines() or [""])[-1]
    if r.returncode != 0 or not re.fullmatch(r"\d+ case\(s\), 0 failed", last):
        bad.append("flip_sitting_rule.py --selftest: rc %d, last line %r" % (r.returncode, last))
    elif int(last.split()[0]) < 40:
        bad.append("the self-test runs only %s cases (spec 6.5 lists more)" % last.split()[0])
    gp = os.path.join(tmpd, "garbage.log")
    open(gp, "wb").write(b"\x00 garbage\n")
    r2 = run([sys.executable, "-I", "-B", RULE, gp, gp, gp, gp])
    if r2.returncode in (0, 10, 11) or "TIER" in r2.stdout:
        bad.append("the script does not reject a malformed capture (rc %d)" % r2.returncode)
    rule("F9", not bad, "flip_sitting_rule.py --selftest: %s; a malformed capture is rejected (rc %d)" % (last, r2.returncode) if not bad else "; ".join(bad))

# ---------------------------------------------------------------- F10 registration
bad = []
RC = read(os.path.join(ROOT, "CMakeLists.txt"))
for nm_, rx in (("flip_check", r"add_test\(NAME flip_check COMMAND bash \$\{CMAKE_SOURCE_DIR\}/tests/check_smp_flip\.sh\)"),
                ("flip_unit", r"add_test\(NAME flip_unit COMMAND bash \$\{CMAKE_SOURCE_DIR\}/releases/R0539_SMP_Flip/tests/host/run_unit_tests\.sh\)")):
    if not re.search(rx, RC):
        bad.append("add_test %s is not registered" % nm_)
# [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-5.3(b): flip_identity is RETIRED (class I: a Kickstart image against a pre-R0592 one that embedded the ROM); its add_test is a comment naming ADR-0097 and must stay one]
if re.search(r"^add_test\(NAME flip_identity ", RC, re.M) or "[Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: flip_identity compared" not in RC:
    bad.append("flip_identity is registered again, or its retirement comment is missing")
vt = RC[RC.find("add_custom_target(verify"):]
vt = vt[:vt.find("\n)\n")] if "\n)\n" in vt else vt
for nm_, rx in (("tests/check_smp_flip.sh", r"COMMAND bash \$\{CMAKE_SOURCE_DIR\}/tests/check_smp_flip\.sh"),
                ("the unit test", r"COMMAND bash \$\{CMAKE_SOURCE_DIR\}/releases/R0539_SMP_Flip/tests/host/run_unit_tests\.sh"),
                ("the filter test", r"COMMAND bash \$\{CMAKE_SOURCE_DIR\}/releases/R0539_SMP_Flip/tests/host/fpsimd_filter_test\.sh"),
                ("the sitting rule's self-test", r"COMMAND python3 -I -B \$\{CMAKE_SOURCE_DIR\}/releases/R0539_SMP_Flip/tests/host/flip_sitting_rule\.py --selftest")):
    if not re.search(rx, vt):
        bad.append("verify does not run %s" % nm_)
rule("F10", not bad, "tests/check_smp_flip.sh, the unit test and the identity script are add_test'ed beside R0535's; verify runs the check, the unit test, the filter test and the sitting rule's self-test" if not bad else "; ".join(bad))

shutil.rmtree(tmpd, ignore_errors=True)
fails = sum(1 for r in results if not r)
print("%d rule(s) checked, %d failed" % (len(results), fails))
sys.exit(1 if fails else 0)
PYEOF
