#!/usr/bin/env bash
# R0534 (SMP Substrate; specs/substrate_probe.md 6.2) - THE STRUCTURAL CHECK of the read-only substrate probe.
#
# WHY SOURCE-LEVEL, AND ONE OBJECT-LEVEL RULE. The invariants (I1-I7, spec 1) are about what the code MAY do: write one system register
# (CSSELR_EL1), store nothing but its own stack frame, print raw only the words 0xD8-0xFF, put a marker and a flush before every read
# that can hang, and leave the shipped image alone when the option is OFF.  A host unit test cannot execute the `mrs`/`ldr`/`msr` of the
# real accessors, so R2, R2b and R9 check them; R9 reads the probe's OBJECT (the unit is compiled -fno-lto exactly so that it is real code
# and not LTO bytecode, R8b/R9a), because under the project's -flto the link inlines uart0.c into the probe and its MMIO and ring
# stores would be indistinguishable from a violation.
#
# Rules (each prints one [PASS]/[FAIL]/[SKIP] line):
#   R1  includes / no `aminds/`        R2  asm templates         R2b  case -> mrs name       R3  forbidden mnemonics, R3b volatile, R3c stores
#   R4  GIC macros and 0xFF8.. literals R5  marker+flush before each Class B read, R5b before each Class A group
#   R6  boot.S OFF = baseline, ON = one bl, no new msr/mrs;  R6b the fragment's content   R7  OFF configure does not name the unit
#   R8  CMake refusals, R8b -fno-lto    R9a-d the object      R10 the memory-read allow-list (I7)
#
# Usage:  bash tests/check_substrate_probe.sh [probe-object.o]
#   probe-object.o   a probe build's CMakeFiles/aminds_rpi4_boot.dir/substrate_probe.c.obj (R9 reads it); without it R9 compiles the unit
#                    itself with the project's flags if the cross toolchain is present, and is SKIPPED (stated) if it is not.
# Environment:
#   SP_ROOT       the tree to check (default: the repository this script lives in); the mutation runners point it at a scratch copy
#   SP_SKIP       comma-separated skip tokens the given object was built with (R9d counts one `mrs` per un-skipped register)
#   SP_SKIP_R7    1 = do not configure an OFF build (the mutation runners, which do not mutate R7)
#   RPI4_TOOLCHAIN_BIN   the Arm toolchain's bin directory
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export SP_ROOT="${SP_ROOT:-$(cd "${HERE}/.." && pwd)}"
export SP_OBJ="${1:-}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import os, re, subprocess, sys, tempfile, shutil

ROOT = os.environ["SP_ROOT"]
OBJ = os.environ.get("SP_OBJ", "")
TCB = os.environ["RPI4_TOOLCHAIN_BIN"]
SKIP = [t for t in os.environ.get("SP_SKIP", "").split(",") if t]
SRC = os.path.join(ROOT, "src/hal/rpi4")
BASE = os.path.join(ROOT, "releases/R0534_Substrate_Probe/tests/host/boot_S_baseline.pp")
results = []


def rule(name, ok, msg):
    results.append(ok)
    print("  [%s] %s: %s" % ("PASS" if ok else "FAIL", name, msg))


def skip(name, msg):
    print("  [SKIP] %s: %s" % (name, msg))


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def strip_comments(s):
    """Remove /* */ and // comments, leaving string literals intact."""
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
            while j < n and s[j] != "'":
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
    """Top-level function bodies: [(name, body_text_between_braces)] by brace matching at depth 0."""
    res, depth, i, n = [], 0, 0, len(code)
    start_sig = 0
    while i < n:
        c = code[i]
        if c == '"':
            j = i + 1
            while j < n and code[j] != '"':
                j += 2 if code[j] == "\\" else 1
            i = j + 1; continue
        if c == "{":
            if depth == 0:
                sig = code[start_sig:i]
                m = re.search(r"(\w+)\s*\([^;{}]*\)\s*$", sig.strip(), re.S)
                body_start = i + 1
                name = m.group(1) if m else None
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0 and name:
                res.append((name, code[body_start:i]))
                start_sig = i + 1
        elif c == ";" and depth == 0:
            start_sig = i + 1
        elif c == "#" and depth == 0:
            # a preprocessor line at top level ends the previous "signature" text
            j = code.find("\n", i)
            j = n if j < 0 else j
            start_sig = j
            i = j; continue
        i += 1
    return res


cfile = os.path.join(SRC, "substrate_probe.c")
hfile = os.path.join(SRC, "substrate_probe.h")
raw_c, raw_h = read(cfile), read(hfile)
code = strip_comments(raw_c)
codeh = strip_comments(raw_h)
print("=== R0534 substrate probe: structural check (%s) ===" % ROOT)

# ---------------------------------------------------------------- R1
bad = []
for nm, txt in (("substrate_probe.c", code), ("substrate_probe.h", codeh)):
    for m in re.finditer(r'#\s*include\s*([<"])([^>"]+)[>"]', txt):
        if m.group(2) not in ("stdint.h", "stddef.h", "uart0.h", "substrate_probe.h"):
            bad.append("%s includes %s" % (nm, m.group(2)))
if "aminds/" in raw_c or "aminds/" in raw_h:
    bad.append("the text 'aminds/' occurs")
rule("R1", not bad, "includes only <stdint.h>, <stddef.h>, \"uart0.h\", \"substrate_probe.h\"; no aminds/ text" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R2 / R2b
MRS = ["midr_el1", "mpidr_el1", "cntfrq_el0", "cntpct_el0", "sctlr_el2", "hcr_el2", "cptr_el2", "actlr_el2", "cpacr_el1", "clidr_el1",
       "ccsidr_el1", "csselr_el1", "s3_1_c15_c3_0", "s3_1_c15_c2_1", "s3_1_c15_c2_0", "s3_1_c11_c0_2"]
ALLOWED_T = {"mrs %%0, %s" % r for r in MRS} | {"msr csselr_el1, %0", "isb", "ldr %w0, [%1]", "ldr %0, [%1]"}
templates = re.findall(r'__asm__\s+volatile\s*\(\s*"([^"]*)"', code)
badt = [t for t in templates if t not in ALLOWED_T]
loose = [m for m in re.finditer(r"\b(?:__)?asm(?:__)?\b", code) if not re.match(r"__asm__\s+volatile\s*\(", code[m.start():])]
rule("R2", not badt and not loose and len(templates) >= 18,
     "%d asm templates, all in the allowed set (mrs by name, msr csselr_el1, isb, ldr w/x)" % len(templates) if not badt and not loose and len(templates) >= 18
     else "disallowed template(s) %r, %d asm not written __asm__ volatile, %d templates" % (badt, len(loose), len(templates)))

PAIR = {"SP_MIDR": "midr_el1", "SP_MPIDR": "mpidr_el1", "SP_CNTFRQ": "cntfrq_el0", "SP_CNTPCT": "cntpct_el0", "SP_SCTLR_EL2": "sctlr_el2",
        "SP_HCR_EL2": "hcr_el2", "SP_CPTR_EL2": "cptr_el2", "SP_ACTLR_EL2": "actlr_el2", "SP_CPACR_EL1": "cpacr_el1", "SP_CLIDR": "clidr_el1",
        "SP_CCSIDR": "ccsidr_el1", "SP_CBAR": "s3_1_c15_c3_0", "SP_CSSELR": "csselr_el1", "SP_CPUECTLR": "s3_1_c15_c2_1",
        "SP_CPUACTLR": "s3_1_c15_c2_0", "SP_L2CTLR": "s3_1_c11_c0_2"}
seam = code[code.find("#else", code.find("SP_HOST_SEAM")):] if "SP_HOST_SEAM" in code else ""
cases = re.findall(r'case\s+(SP_\w+)\s*:\s*__asm__\s+volatile\s*\(\s*"mrs %0, ([^"]+)"', seam)
got = {}
for r, n in cases:
    got.setdefault(r, []).append(n)
bad2 = [r for r in PAIR if got.get(r) != [PAIR[r]]]
rule("R2b", not bad2, "each of the 16 registers has one case, followed by its own mrs name" if not bad2
     else "register(s) whose case is missing, duplicated or reads another name: %s (%s)" % (bad2, {r: got.get(r) for r in bad2}))

# ---------------------------------------------------------------- R3 / R3b / R3c
scan = code.replace('"msr csselr_el1, %0"', '""')
words = ["sev", "sevl", "wfe", "wfi", "dc", "ic", "tlbi", "dsb", "dmb", "hvc", "smc", "svc", "eret", "str", "stp", "msr"]
hit = [w for w in words if re.search(r"\b%s\b" % w, scan)]
rule("R3", not hit, "none of sev wfe wfi dc ic tlbi dsb dmb hvc smc svc eret str stp msr (other than msr csselr_el1) appears" if not hit else "found: %s" % hit)
vol = [m.start() for m in re.finditer(r"\bvolatile\b", code)]
badv = [p for p in vol if not re.search(r"__asm__\s+$", code[max(0, p - 20):p])]
rule("R3b", not badv, "'volatile' occurs only as '__asm__ volatile' (%d times)" % len(vol) if not badv else "%d 'volatile' not part of __asm__ volatile" % len(badv))
ptr = []
if re.search(r"\*\s*\(\s*\(", code): ptr.append("a '*((' dereference")
if re.search(r"\*\s*\(\s*(?:(?:volatile|const)\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*\s*\*\s*\)", code): ptr.append("a '*(type *)' cast-dereference")
if re.search(r"(?m)^\s*(?:\(\s*)?\*", code): ptr.append("a line beginning with '*'")
if re.search(r"[;{}]\s*\*\s*\w", code): ptr.append("a statement beginning with '*'")
if re.search(r"\]\s*=(?!=)", code): ptr.append("an indexed store ']' '='")
if re.search(r"->\s*\w+\s*=(?!=)", code): ptr.append("a '->member =' store")
rule("R3c", not ptr, "no statement stores through a pointer (heuristic; R9c is its teeth)" if not ptr else "; ".join(ptr))

# ---------------------------------------------------------------- R4
defs = dict(re.findall(r"#\s*define\s+(SP_GIC\w+)\s+(\S+)", code))
WANT = {"SP_GICD_BASE": "0xFF841000u", "SP_GICC_BASE": "0xFF842000u", "SP_GICD_CTLR": "0x000u", "SP_GICD_TYPER": "0x004u",
        "SP_GICD_IIDR": "0x008u", "SP_GICC_CTLR": "0x000u", "SP_GICC_PMR": "0x004u", "SP_GICC_IIDR": "0x0FCu"}
used = set(re.findall(r"\bSP_GIC\w+", code))
lits = re.findall(r"0[xX][fF][fF]8[0-9a-fA-F]*", code)
okv = {k: v.lower() for k, v in defs.items()} == {k: v.lower() for k, v in WANT.items()}
rule("R4", okv and used <= set(WANT) and len(lits) == 2,
     "the only SP_GIC* macros are the eight of spec 2.3 with those values; the 0xFF8... literals are the two bases" if okv and used <= set(WANT) and len(lits) == 2
     else "defined %s, used-but-unknown %s, 0xFF8 literals %s" % (sorted(set(defs) ^ set(WANT)), sorted(used - set(WANT)), lits))

# ---------------------------------------------------------------- R5 / R5b / R10
funcs = functions(code)
CLASSB = re.compile(r"sp_rd_sysreg\s*\(\s*SP_(?:CPTR_EL2|CPACR_EL1|CBAR|CPUECTLR|CPUACTLR|L2CTLR)\s*\)|sp_rd32\s*\(\s*SP_GIC")
CLASSA = re.compile(r"sp_rd_sysreg\s*\(\s*SP_(?:MIDR|MPIDR|CNTFRQ|SCTLR_EL2|HCR_EL2|ACTLR_EL2|CLIDR|CSSELR|CCSIDR)\s*\)|sp_rd64\s*\(|sp_rd32\s*\(\s*0x")
ANYRD = re.compile(r"sp_rd_sysreg\s*\(|sp_rd32\s*\(|sp_rd64\s*\(")


def check_prefix(rx, marker_rx, label, expected):
    bad, n = [], 0
    for name, body in funcs:
        m = rx.search(body)
        if not m:
            continue
        n += 1
        pre = body[:m.start()]
        mm = re.search(marker_rx + r"\s*\([^;]*\)\s*;\s*uart0_tx_flush\s*\(\s*\)\s*;\s*(?:[\w\s]*=\s*)?$", pre, re.S)
        if not mm:
            bad.append("%s: not preceded by marker then flush" % name)
            continue
        if ANYRD.search(pre[mm.start():]):
            bad.append("%s: another read between the marker and the read" % name)
    if n != expected:
        bad.append("%d function(s) with a %s read, expected %d (vacuity guard)" % (n, label, expected))
    return bad


b5 = check_prefix(CLASSB, r"sp_marker_\w+", "Class B", 8)
rule("R5", not b5, "before each of the 8 Class B reads (GICD, GICC, CPTR_EL2, CPACR_EL1, CBAR, CPUECTLR, CPUACTLR, L2CTLR): marker, uart0_tx_flush, nothing between" if not b5 else "; ".join(b5))
b5b = check_prefix(CLASSA, r"sp_step", "Class A", 4)
rule("R5b", not b5b, "before each of the 4 Class A groups (id, el2, cache, mem): a step marker and uart0_tx_flush" if not b5b else "; ".join(b5b))

calls = []
for name, body in funcs:
    for m in re.finditer(r"\b(sp_rd32|sp_rd64)\s*\(([^()]*)\)", body):
        calls.append((name, m.group(1), re.sub(r"\s+", " ", m.group(2)).strip()))
bad10 = []
for name, fn, arg in calls:
    ok = False
    if fn == "sp_rd32":
        ok = (re.fullmatch(r"SP_GIC[DC]_BASE \+ SP_GIC[DC]_(?:CTLR|TYPER|IIDR|PMR)", arg) is not None
              or (arg in ("0xF8u", "0xFCu") and name == "sp_a_mem")
              or (arg == "a" and name == "sp_digest_window"))
    else:
        ok = arg in ("0xD8u", "0xE0u", "0xE8u", "0xF0u") and name == "sp_a_mem"
    if not ok:
        bad10.append("%s(%s) in %s" % (fn, arg, name))
n32 = sum(1 for c in calls if c[1] == "sp_rd32"); n64 = sum(1 for c in calls if c[1] == "sp_rd64")
if (n32, n64) != (9, 4):
    bad10.append("%d sp_rd32 and %d sp_rd64 calls, expected 9 (6 GIC, 2 literals, 1 digest) and 4" % (n32, n64))
rule("R10", not bad10, "the memory reads are the 6 GIC words, the digest's own read, and the 6 approved literals (0xD8 0xE0 0xE8 0xF0 / 0xF8 0xFC)" if not bad10 else "; ".join(bad10))

# ---------------------------------------------------------------- R6 / R6b
cc = os.environ.get("CC", "cc")


def pp(defs_):
    cmd = [cc, "-E", "-P", "-x", "assembler-with-cpp"] + defs_ + [os.path.join(SRC, "boot.S")]
    return subprocess.run(cmd, capture_output=True, text=True).stdout


off = pp([])
on = pp(["-DAMINDS_SUBSTRATE_PROBE=1"])
base = read(BASE) if os.path.exists(BASE) else None
if base is None:
    rule("R6", False, "baseline %s missing" % BASE)
else:
    def cnt(t, mn):
        return len(re.findall(r"(?m)^\s*%s\b" % mn, t))
    same = off == base
    nbl = len(re.findall(r"(?m)^\s*bl\s+substrate_probe\s*$", on))
    msrs = (cnt(on, "msr") == cnt(base, "msr") and cnt(on, "mrs") == cnt(base, "mrs"))
    rule("R6", same and nbl == 1 and msrs,
         "boot.S with the option undefined is token-identical to the baseline; defined it has one 'bl substrate_probe' and no msr/mrs the baseline lacks"
         if same and nbl == 1 and msrs else
         "OFF identical to baseline: %s; 'bl substrate_probe' count with the option on: %d; msr/mrs counts equal: %s" % (same, nbl, msrs))

lines = [re.sub(r"\s+", " ", l).strip() for l in on.splitlines()]
try:
    a = max(i for i, l in enumerate(lines) if l == "lsr x19, x19, #2")
    b = next(i for i in range(a + 1, len(lines)) if lines[i] == "cmp x19, #2")
    frag = lines[a + 1:b]
except (ValueError, StopIteration):
    a = b = -1
    frag = []
probs = []
if not frag:
    probs.append("no fragment between 'lsr x19, x19, #2' and 'cmp x19, #2'")
else:
    seq = [r"ldr x0, =_stack_top", r"mov sp, x0", r"ldr x0, =__bss_start", r"ldr x1, =__bss_end", r"(\w+):", r"cmp x0, x1",
           r"b\.ge (\w+)", r"str xzr, \[x0\], #8", r"b (\w+)", r"(\w+):", r"mov x0, x19", r"bl substrate_probe"]
    pos = 0
    labels = []
    for s in seq:
        for i in range(pos, len(frag)):
            m = re.fullmatch(s, frag[i])
            if m:
                pos = i + 1
                labels.append(m.group(1) if m.groups() else None)
                break
        else:
            probs.append("missing, or out of order: '%s'" % s.replace("\\", ""))
            break
    if len(labels) == len(seq):
        if labels[6] != labels[9] or labels[8] != labels[4]:
            probs.append("the clear loop's branch targets are not its labels")
    for l in frag:
        m = re.match(r"([a-z.]+) ([xw]19)\b", l)
        if m and m.group(1) not in ("cmp", "cmn", "tst", "str", "stp", "strb", "strh", "cbz", "cbnz", "b", "bl", "br", "blr", "msr"):
            probs.append("writes x19: '%s'" % l)
        if re.search(r"\[[xw]19\b", l) or re.match(r"ldp [xw]\d+, [xw]19\b", l):
            probs.append("uses x19 as a base or second destination: '%s'" % l)
    if sum(1 for l in frag if re.fullmatch(r"bl substrate_probe", l)) != 1:
        probs.append("not exactly one 'bl substrate_probe' in the fragment")
    pre = lines[:b]
    if any(re.match(r"msr\b", l) for l in pre):
        probs.append("an msr appears before the end of the fragment")
rule("R6b", not probs, "the fragment sits between 'lsr x19, x19, #2' and 'cmp x19, #2': sp, bss clear loop, mov x0, x19, one bl; x19 untouched; no msr before it" if not probs else "; ".join(probs))

# ---------------------------------------------------------------- R7
tc = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
have_cross = os.path.exists(os.path.join(TCB, "aarch64-none-elf-gcc"))
if os.environ.get("SP_SKIP_R7") == "1":
    skip("R7", "SP_SKIP_R7=1 (the mutation runners do not mutate R7; the unmutated run and offbuild_identity.sh cover it)")
elif not have_cross:
    skip("R7", "no cross toolchain at %s; offbuild_identity.sh checks the generated files of real OFF builds" % TCB)
else:
    d = tempfile.mkdtemp(prefix="r0534_r7.")
    try:
        r = subprocess.run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=r7"], capture_output=True, text=True)
        names = []
        for dp, _, fs in os.walk(d):
            for f in fs:
                if f.endswith((".make", ".cmake", ".txt", "Makefile", ".ninja")) or f == "Makefile":
                    try:
                        if "substrate_probe" in read(os.path.join(dp, f)):
                            names.append(os.path.join(dp, f))
                    except OSError:
                        pass
        rule("R7", r.returncode == 0 and not names, "the OFF configure's generated build files do not name substrate_probe.c" if r.returncode == 0 and not names
             else "configure rc %d; %d generated file(s) name the unit" % (r.returncode, len(names)))
    finally:
        shutil.rmtree(d, ignore_errors=True)

# ---------------------------------------------------------------- R8 / R8b
cm = read(os.path.join(SRC, "CMakeLists.txt"))
cmc = re.sub(r"(?m)#.*$", "", cm)
txt_fatal = re.findall(r"message\s*\(\s*FATAL_ERROR[^)]*\)", cmc, re.S)
skip_ok = any("AMINDS_SUBSTRATE_PROBE_SKIP" in t and "OFF" in t for t in txt_fatal) and \
    re.search(r"elseif\s*\(\s*AMINDS_SUBSTRATE_PROBE_SKIP\s*\)", cmc)
hash_ok = any("AMINDS_SUBSTRATE_PROBE" in t and "AMINDS_BOARD_HASH" in t for t in txt_fatal) and \
    re.search(r"if\s*\(\s*AMINDS_BOARD_HASH\s*\).*?if\s*\(\s*AMINDS_SUBSTRATE_PROBE\s*\)\s*message\s*\(\s*FATAL_ERROR", cmc, re.S)
rule("R8", bool(skip_ok and hash_ok), "CMakeLists.txt refuses SKIP without the option and the option with AMINDS_BOARD_HASH (FATAL_ERROR)" if skip_ok and hash_ok
     else "refusal missing: skip-without-option=%s, probe-with-board-hash=%s" % (bool(skip_ok), bool(hash_ok)))
sfp = re.findall(r"set_source_files_properties\s*\(([^)]*)\)", cmc)
rule("R8b", any("substrate_probe.c" in s and "-fno-lto" in s for s in sfp), "CMakeLists.txt sets -fno-lto on substrate_probe.c (one set_source_files_properties statement)" if any("substrate_probe.c" in s and "-fno-lto" in s for s in sfp)
     else "no set_source_files_properties naming substrate_probe.c and -fno-lto")

# ---------------------------------------------------------------- R9
OBJDUMP = os.environ.get("RPI4_OBJDUMP", os.path.join(TCB, "aarch64-none-elf-objdump"))
READELF = os.environ.get("RPI4_READELF", os.path.join(TCB, "aarch64-none-elf-readelf"))
GCC = os.path.join(TCB, "aarch64-none-elf-gcc")
tmpd = None
obj = OBJ
if not obj and os.path.exists(GCC) and os.path.exists(OBJDUMP):
    tmpd = tempfile.mkdtemp(prefix="r0534_r9.")
    obj = os.path.join(tmpd, "substrate_probe.c.obj")
    cmd = [GCC, "-c", "-O3", "-mcpu=cortex-a72", "-fno-lto", "-Wall", "-Wextra", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only",
           "-std=gnu17", "-I", SRC, '-DAMINDS_IMAGE_NAME="r9"', '-DAMINDS_IMAGE_CONFIG="r9"'] + \
          ["-DAM_SP_SKIP_%s=1" % t.upper() for t in SKIP] + ["-o", obj, cfile]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        rule("R9a", False, "the probe unit does not compile with the project's flags (warnings are the build's business, errors this rule's): %s" % r.stderr[:200])
        obj = ""
if not obj or not os.path.exists(OBJDUMP):
    skip("R9", "no cross toolchain / object (give a probe build's substrate_probe.c.obj, or install the Arm toolchain)")
else:
    sec = subprocess.run([READELF, "-S", "-W", obj], capture_output=True, text=True).stdout
    text_sz = 0
    m = re.search(r"\.text\s+PROGBITS\s+\S+\s+\S+\s+([0-9a-f]+)", sec)
    if m:
        text_sz = int(m.group(1), 16)
    lto = re.findall(r"\.gnu\.lto_\S*", sec)
    rule("R9a", text_sz > 0 and not lto, "the object has a non-empty .text (%d bytes) and no .gnu.lto_* section" % text_sz if text_sz > 0 and not lto
         else ".text %d bytes, LTO sections %s: an LTO object holds no machine code and R9b-d would pass on nothing" % (text_sz, lto[:3]))
    dis = subprocess.run([OBJDUMP, "-d", obj], capture_output=True, text=True).stdout
    insns = []
    for l in dis.splitlines():
        m = re.match(r"\s*[0-9a-f]+:\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$", l)
        if m:
            insns.append((m.group(1), m.group(2).split("//")[0].strip()))
    FORB = {"sev", "sevl", "wfe", "wfi", "wfet", "wfit", "dc", "ic", "tlbi", "dsb", "dmb", "hvc", "smc", "svc", "eret", "eretaa", "eretab"}
    b9 = [mn for mn, op in insns if mn in FORB]
    b9 += ["msr %s" % op for mn, op in insns if mn == "msr" and not op.startswith("csselr_el1")]
    rule("R9b", not b9 and insns, "%d instructions; none of sev wfe wfi dc ic tlbi dsb dmb hvc smc svc eret; the only msr writes csselr_el1" % len(insns) if not b9 and insns
         else "forbidden: %s" % b9[:6])
    st = [(mn, op) for mn, op in insns if re.match(r"(?:str|stp|stur|stl|stx|stn|st[1-4]|stg|stz|stlur)", mn)]
    nsp = [(mn, op) for mn, op in st if not re.search(r"\[sp[,\]]", op)]
    rule("R9c", not nsp, "all %d stores (str/stp/stur...) are sp-relative: the unit's stores are its stack frame's" % len(st) if not nsp
         else "%d store(s) not relative to sp, e.g. %s %s" % (len(nsp), nsp[0][0], nsp[0][1]))
    b1 = {"s3_1_c15_c3_0": "cbar", "s3_1_c15_c2_1": "cpuectlr", "s3_1_c15_c2_0": "cpuactlr", "s3_1_c11_c0_2": "l2ctlr"}
    nb1 = sum(1 for mn, op in insns if mn == "mrs" and op.split(",")[-1].strip() in b1)
    nb3 = sum(1 for mn, op in insns if mn == "mrs" and op.split(",")[-1].strip() in ("cptr_el2", "cpacr_el1"))
    w1 = 4 - sum(1 for t in SKIP if t in b1.values())
    w3 = 2 - sum(1 for t in SKIP if t in ("cptr", "cpacr"))
    rule("R9d", nb1 == w1 and nb3 == w3, "mrs of the B1 encodings: %d (expected %d); of cptr_el2/cpacr_el1: %d (expected %d)" % (nb1, w1, nb3, w3))
if tmpd:
    shutil.rmtree(tmpd, ignore_errors=True)

fails = sum(1 for r in results if not r)
print("%d rule(s) checked, %d failed" % (len(results), fails))
sys.exit(1 if fails else 0)
PYEOF
