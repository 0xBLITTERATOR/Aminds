#!/usr/bin/env bash
# R0535 (SMP Substrate; ADR-0074, RATIFIED 2026-10-09; specs/secondary_release.md 5.2) - THE STRUCTURAL CHECK of the secondary release.
#
# WHY SOURCE-LEVEL, PLUS OBJECT-LEVEL RULES. The invariants (I1-I10, spec 1) are about what the code MAY do: core 0 releases after
# mmu_enable and never before, reads every record word through one protocol (dc civac, dsb sy, load), stores only to spin words, the
# parameter line and the canaries; a secondary calls nothing, prints nothing, writes each record line with one attribute, and halts on
# a fault after recording it. A host unit test cannot run the assembly or the target accessors, so these rules read the source (comment
# stripped, and the assembly preprocessed both with and without AMINDS_SMP_FAULT_TEST, its own gas macros expanded) and the OBJECTS:
# smp_rpi4.c is compiled -fno-lto exactly so that its object holds machine code (R2, R3); the vector tables are checked where they land
# (R6); the storage's sizes and alignments are read from the symbols (R19); a K-SMP image must contain no hvc (R15).
#
# Rules (one [PASS]/[FAIL] line each; an object part that cannot run prints a separate [SKIP] line, never a silent pass):
#   R1 includes / no machine header     R2 one sev after str, dc cvac, dsb sy; noinline    R3 the read protocol (source and object)
#   R4 calls and branch targets         R5 set/way only in mmu.c     R6 the vector tables    R6b the fault handlers' shape
#   R7 main.c's call sites               R8 untouched files            R9 base registers before/after the join
#   R10 FP enable and proof              R11 SMPEN only if clear       R12 HCR whole; event streams and MDCR clears
#   R13 no UART, PMU, .bss or MMU names  R14 the idle loop             R15 sev / hvc confinement     R16 core 0's stores
#   R17 the bounded wait                 R18 CMake options and refusals                          R19 stacks and storage
#   R20 the record layout compiles       R21 fault slots: valid last   R22 JOINED last, after dsb    R23 ctest/verify registration
#   R24 the PMU guard's three texts and its run                       R25 the three syntax passes   R26 the four copied constants
#   R27 the EL1 handler's early/late selection                        R28 the one-shot guard on core 0's fault path
#   R29 no mrs/msr of a PMU register in smp_layout.h, smp_rpi4.h, smp_rpi4.c (the guard's allow-list, Francesco 2026-10-09)
# [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16 and
# specs/denise_core1_board.md 3.4: in images built with AMINDS_SMP_CORES core 1 leaves smp_idle for Denise's worker. The assembly is
# preprocessed in a third variant, "cores" (-DAM_CORES=1): R4 there allows exactly one branch out of the file, smp_idle's
# `b.eq smp_den_worker`, and requires the worker's only bl to be in smp_den_worker.S (one bl, to smp_den_worker_main; every other branch
# target a label of that file); R13 and R15 also read smp_den_worker.S; R14 there is `cmp x21, #1; b.eq smp_den_worker` before the
# unchanged idle loop. R8 compares the pre-R0542 view of mmu.h and link.ld (tests/r0542_frozen_view.py: R0542's comment annotations of
# ADR-0081 D6.5 deleted); R18 reads the lift of the board-hash refusal (`AMINDS_SMP AND NOT AMINDS_SMP_CORES`, ADR-0081 D6.3). The plain
# and fault variants and every other rule are unchanged.]
#
# Usage:  bash tests/check_smp_release.sh
# Environment:
#   SMP_ROOT        the tree to check (default: the repository this script lives in); the mutation runner points it at a scratch copy
#   SMP_GIT         a git repository holding the base commit, for R8 (default: SMP_ROOT)
#   SMP_BUILD_DIR   a real AMINDS_SMP build directory (K-SMP or K-SMP-FAULT): the object rules then read ITS smp_rpi4.c.obj,
#                   smp_entry.S.obj and aminds_rpi4_boot.elf (Gate 3 runs both; spec 5.2, C3). Without it the cross toolchain compiles
#                   the two units itself with the project's flags; without the toolchain the object parts are SKIPPED, stated.
#   SMP_SKIP_RUN    comma-separated execution parts not to run (the mutation runner, for speed, on mutants that do not target them):
#                   R18fire (the scratch configures), R24run (the guard), R25run (the syntax passes). Each skip is printed.
#   RPI4_TOOLCHAIN_BIN   the Arm toolchain's bin directory
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export SMP_ROOT="${SMP_ROOT:-$(cd "${HERE}/.." && pwd)}"
export SMP_GIT="${SMP_GIT:-${SMP_ROOT}}"
export SMP_BUILD_DIR="${SMP_BUILD_DIR:-}"
export SMP_SKIP_RUN="${SMP_SKIP_RUN:-}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import os, re, subprocess, sys, tempfile, shutil

ROOT = os.environ["SMP_ROOT"]
GITR = os.environ["SMP_GIT"]
sys.dont_write_bytecode = True                      # R0542 (ADR-0081 D16): the shared pre-R0542 view, without a __pycache__ in tests/
sys.path.insert(0, os.path.join(ROOT, "tests"))
import r0542_frozen_view as _R0542
BDIR = os.environ.get("SMP_BUILD_DIR", "")
SKIPRUN = set(t for t in os.environ.get("SMP_SKIP_RUN", "").split(",") if t)
TCB = os.environ["RPI4_TOOLCHAIN_BIN"]
SRC = os.path.join(ROOT, "src/hal/rpi4")
REL = os.path.join(ROOT, "releases/R0535_Secondary_Release")
NEWF = ["smp_layout.h", "smp_rpi4.h", "smp_rpi4.c", "smp_entry.S"]
ROM = os.environ.get("AMINDS_KICKSTART_ROM", "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom")
GCC = os.path.join(TCB, "aarch64-none-elf-gcc")
OBJDUMP = os.path.join(TCB, "aarch64-none-elf-objdump")
READELF = os.path.join(TCB, "aarch64-none-elf-readelf")
NM = os.path.join(TCB, "aarch64-none-elf-nm")
HAVE_CROSS = all(os.path.exists(p) for p in (GCC, OBJDUMP, READELF, NM))
CC = os.environ.get("CC", "cc")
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


def unflip(rel):
    """R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"; specs/smp_flip.md 5.4): <rel> as it was before the flip - the file with R0539's PINNED declared hunks
    reverse-applied (releases/R0539_SMP_Flip/tests/host/declared/; the pin is R0539's own T-DECL). A path; the file itself when it has no
    declared hunk; None when the hunks do not reverse-apply (the file was edited outside them). The rules that call it were written
    against the pre-flip files and are unchanged except where marked R0539."""
    # [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16: the file is first taken in its PRE-R0542 VIEW
    # (tests/r0542_frozen_view.py - the AM_CORES* conditionals resolved OFF, R0542's comment annotations deleted, or R0542's pinned declared
    # patch reverse-applied), so these pins hold with the option OFF; None when that view cannot be made.]
    p = os.path.join(ROOT, rel)
    pre = _R0542.pre_r0542(ROOT, rel, open(p, "rb").read()) if os.path.exists(p) else None
    if pre is None:
        return None
    fd, src = tempfile.mkstemp(prefix="r0542_pre.")
    os.write(fd, pre)
    os.close(fd)
    pf = os.path.join(ROOT, "releases/R0539_SMP_Flip/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf):
        return src
    fd, out = tempfile.mkstemp(prefix="r0539_unflip.")
    os.close(fd)
    r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, src, pf], capture_output=True, text=True)
    os.unlink(src)
    return out if r.returncode == 0 else None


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


def imm(s):
    """Evaluate an assembler immediate such as '#(3 << 20)', '#0x40', '#4' (digits, hex, shifts, |, &, +, -, ~, parens only)."""
    t = s.strip().lstrip("#").strip()
    if not re.fullmatch(r"[0-9a-fA-FxX()<>|&+\-~*\s]+", t):
        return None
    try:
        return int(eval(t, {"__builtins__": {}}, {}))
    except Exception:
        return None


def layout_values():
    vals = {}
    for m in re.finditer(r"(?m)^\s*#\s*define\s+(SMP_\w+)\s+(0[xX][0-9a-fA-F]+|\d+)\b", strip_comments(read(os.path.join(SRC, "smp_layout.h")))):
        vals[m.group(1)] = int(m.group(2), 0)
    return vals


LAY = layout_values()

# ---------------------------------------------------------------- the assembly: preprocessed two ways, its gas macros expanded


def cpp_asm(defs, symbolic):
    """cpp of smp_entry.S. symbolic=True keeps the smp_layout.h names (an empty smp_layout.h beside a copy), so rules can name the
    offsets; symbolic=False is the real preprocessing (gcc -E -x assembler-with-cpp), the numbers the assembler sees."""
    if symbolic:
        d = tempfile.mkdtemp(prefix="r0535_cpp.")
        try:
            shutil.copy(os.path.join(SRC, "smp_entry.S"), d)
            open(os.path.join(d, "smp_layout.h"), "w").close()
            r = run([CC, "-E", "-P", "-x", "assembler-with-cpp"] + defs + [os.path.join(d, "smp_entry.S")])
        finally:
            shutil.rmtree(d, ignore_errors=True)
    else:
        r = run([CC, "-E", "-P", "-x", "assembler-with-cpp", "-I", SRC] + defs + [os.path.join(SRC, "smp_entry.S")])
    return r.stdout if r.returncode == 0 else None


def gas_expand(text):
    """Expand the file's own .macro/.endm (STEP_E, SMP_SLOT, SMP_TABLE) into a stream of entries:
       ('label', name) | ('ins', 'mnemonic operands') | ('dir', '.directive args') | ('step', k)   (k = a STEP_E marker)."""
    lines = [l.strip() for l in text.splitlines()]
    macros, body, cur = {}, [], None
    for l in lines:
        if not l:
            continue
        m = re.match(r"\.macro\s+(\w+)\s*(.*)$", l)
        if m:
            cur = (m.group(1), [a.strip() for a in m.group(2).split(",") if a.strip()], [])
            continue
        if l == ".endm" and cur:
            macros[cur[0]] = (cur[1], cur[2]); cur = None
            continue
        if cur:
            cur[2].append(l)
        else:
            body.append(l)
    out = []

    def emit(l, depth=0):
        if depth > 8:
            return
        m = re.match(r"^(\w+):\s*(.*)$", l)
        if m:
            out.append(("label", m.group(1)))
            l = m.group(2).strip()
            if not l:
                return
        tok = l.split(None, 1)
        name = tok[0]
        if name in macros:
            params, mbody = macros[name]
            args = [a.strip() for a in (tok[1] if len(tok) > 1 else "").split(",")] if len(tok) > 1 else []
            if name == "STEP_E" and args:
                out.append(("step", int(args[0], 0)))
            for bl in mbody:
                for p, a in zip(params, args):
                    bl = bl.replace("\\" + p, a)
                emit(bl, depth + 1)
            return
        if name.startswith("."):
            out.append(("dir", re.sub(r"\s+", " ", l)))
            return
        ops = re.sub(r"\s+", " ", tok[1]).strip() if len(tok) > 1 else ""
        ops = re.sub(r"\s*,\s*", ", ", ops)
        out.append(("ins", (name.lower() + " " + ops).strip()))

    for l in body:
        if l.startswith("#"):
            continue
        emit(l)
    return out, macros


def mnem(e):
    return e[1].split(" ", 1)[0]


def ops(e):
    return e[1].split(" ", 1)[1] if " " in e[1] else ""


def lab_idx(st, name):
    for i, e in enumerate(st):
        if e == ("label", name):
            return i
    return -1


def region(st, a, b):
    i, j = lab_idx(st, a), lab_idx(st, b)
    if i < 0 or j < 0 or j < i:
        return None
    return st[i + 1:j]


def insns(seq):
    return [e for e in seq if e[0] == "ins"]


def memop(e):
    """(kind, base, offset_text) of a load/store; kind 'st'|'ld'|None."""
    m = mnem(e)
    if not re.match(r"^(str|stp|stur|strb|strh|stlr|ldr|ldp|ldur|ldrb|ldrh|ldar)$", m):
        return None
    mm = re.search(r"\[(\w+)(?:,\s*([^\]]*))?\]", ops(e))
    if not mm:
        return None
    return ("st" if m.startswith("st") else "ld", mm.group(1), (mm.group(2) or "").strip())


RAW_S = read(os.path.join(SRC, "smp_entry.S"))
CS_S = strip_comments(RAW_S)
VAR = {}
for tag, defs in (("plain", []), ("fault", ["-DAMINDS_SMP_FAULT_TEST=1"]), ("cores", ["-DAM_CORES=1"])):   # R0542 (ADR-0081 D16): "cores"
    sym = cpp_asm(defs, True)
    num = cpp_asm(defs, False)
    VAR[tag] = {"sym": sym, "num": num}
    if sym is not None:
        VAR[tag]["st"], VAR[tag]["macros"] = gas_expand(sym)
    if num is not None:
        VAR[tag]["stn"], _ = gas_expand(num)
ASM_OK = all(VAR[t]["sym"] is not None and VAR[t]["num"] is not None for t in VAR)
C_RAW = read(os.path.join(SRC, "smp_rpi4.c"))
C = strip_comments(C_RAW)
CF = functions(C)
H = strip_comments(read(os.path.join(SRC, "smp_rpi4.h")))
L = strip_comments(read(os.path.join(SRC, "smp_layout.h")))
print("=== R0535 secondary release: structural check (%s) ===" % ROOT)
if not ASM_OK:
    rule("cpp", False, "smp_entry.S does not preprocess with %s" % CC)

# ---------------------------------------------------------------- the objects (real build, or compiled here)
OBJ_C = OBJ_S = OBJ_SF = ELF = None
OBJ_WHY = ""
tmpd = tempfile.mkdtemp(prefix="r0535_obj.")
fault_build = False
if BDIR:
    d = os.path.join(BDIR, "CMakeFiles/aminds_rpi4_boot.dir")
    OBJ_C, OBJ_S, ELF = os.path.join(d, "smp_rpi4.c.obj"), os.path.join(d, "smp_entry.S.obj"), os.path.join(BDIR, "aminds_rpi4_boot.elf")
    cache = read(os.path.join(BDIR, "CMakeCache.txt")) if os.path.exists(os.path.join(BDIR, "CMakeCache.txt")) else ""
    fault_build = re.search(r"(?m)^AMINDS_SMP_FAULT_TEST:BOOL=ON$", cache) is not None
    missing = [p for p in (OBJ_C, OBJ_S, ELF) if not os.path.exists(p)]
    if missing or not HAVE_CROSS:
        OBJ_WHY = "SMP_BUILD_DIR=%s lacks %s or no cross toolchain" % (BDIR, missing)
        OBJ_C = OBJ_S = ELF = None
    OBJ_SRC = "the real build %s (%s)" % (BDIR, "K-SMP-FAULT" if fault_build else "K-SMP")
elif HAVE_CROSS:
    base = [GCC, "-c", "-O3", "-mcpu=cortex-a72", "-fno-lto", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only", "-std=gnu17", "-I", SRC]
    OBJ_C = os.path.join(tmpd, "smp_rpi4.c.obj")
    r = run(base + ["-DAMINDS_SMP=1", "-o", OBJ_C, os.path.join(SRC, "smp_rpi4.c")])
    if r.returncode != 0:
        OBJ_WHY = "smp_rpi4.c does not compile with the project's flags: " + r.stderr[:300]
        OBJ_C = None
    OBJ_S = os.path.join(tmpd, "smp_entry.S.obj")
    r = run([GCC, "-c", "-mcpu=cortex-a72", "-mgeneral-regs-only", "-x", "assembler-with-cpp", "-I", SRC, "-o", OBJ_S, os.path.join(SRC, "smp_entry.S")])
    if r.returncode != 0:
        OBJ_WHY += " smp_entry.S does not assemble: " + r.stderr[:300]
        OBJ_S = None
    OBJ_SRC = "objects compiled here with the project's flags (no SMP_BUILD_DIR; no linked ELF)"
else:
    OBJ_WHY = "no cross toolchain at %s" % TCB
    OBJ_SRC = "none"
print("  object source: %s" % (OBJ_SRC if not OBJ_WHY else OBJ_WHY))


def disasm(path, extra=()):
    out = run([OBJDUMP, "-d"] + list(extra) + [path]).stdout
    res = []
    for l in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$", l)
        if m:
            res.append((int(m.group(1), 16), m.group(2), m.group(3).split("//")[0].strip()))
    return res


# ---------------------------------------------------------------- R1
bad = []
inc = lambda t: [m.group(1) for m in re.finditer(r'#\s*include\s*[<"]([^>"]+)[>"]', t)]
if sorted(inc(C)) != sorted(["stdint.h", "stddef.h", "uart0.h", "smp_layout.h", "smp_rpi4.h"]):
    bad.append("smp_rpi4.c includes %s" % inc(C))
if not set(inc(H)) <= {"stdint.h", "stddef.h", "smp_layout.h"}:
    bad.append("smp_rpi4.h includes %s" % inc(H))
if inc(L):
    bad.append("smp_layout.h includes %s" % inc(L))
if inc(CS_S) != ["smp_layout.h"]:
    bad.append("smp_entry.S includes %s" % inc(CS_S))
for f in NEWF:
    if "aminds/" in read(os.path.join(SRC, f)):
        bad.append("the text 'aminds/' occurs in %s" % f)
rule("R1", not bad, "no machine header; smp_rpi4.c includes exactly <stdint.h> <stddef.h> \"uart0.h\" \"smp_layout.h\" \"smp_rpi4.h\"; smp_layout.h includes nothing" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R2
bad = []
if not re.search(r"static\s+__attribute__\s*\(\(\s*noinline\s*\)\)\s+void\s+smp_release_core\s*\(", C):
    bad.append("smp_release_core is not declared static __attribute__((noinline)) void")
calls = [(nm_, len(re.findall(r"\bsmp_release_core\s*\(", b))) for nm_, b in CF.items() if re.search(r"\bsmp_release_core\s*\(", b)]
if calls != [("smp_rpi4_release_all", 1)]:
    bad.append("smp_release_core is called from %s, not exactly once from smp_rpi4_release_all" % calls)
else:
    ra = CF["smp_rpi4_release_all"]
    ci = re.search(r"\bsmp_release_core\s*\(", ra).start()
    fo = [m.end() for m in re.finditer(r"\bfor\s*\([^)]*\)\s*\{", ra) if m.end() <= ci]
    if not fo or ra[fo[-1]:ci].count("{") - ra[fo[-1]:ci].count("}") < 0:
        bad.append("the call is not inside smp_rpi4_release_all's loop")
objmsg = ""
if OBJ_C:
    ins = disasm(OBJ_C)
    sev = [i for i, x in enumerate(ins) if x[1] == "sev"]
    if len(sev) != 1:
        bad.append("object: %d sev (want exactly 1)" % len(sev))
    else:
        k = sev[0]
        if not (k >= 1 and ins[k - 1][1] == "dsb" and ins[k - 1][2] == "sy"):
            bad.append("object: the instruction before sev is not dsb sy")
        else:
            dcv = [j for j in (k - 2, k - 3) if j >= 0 and ins[j][1] == "dc" and ins[j][2].startswith("cvac")]
            if not dcv:
                bad.append("object: no dc cvac within the two instructions before the dsb")
            else:
                j = dcv[0]
                if not any(ins[t][1] in ("str", "stp", "stur") for t in range(max(0, j - 3), j)):
                    bad.append("object: no str within the three instructions before the dc cvac")
        objmsg = "; object (%s): one sev, dsb sy before it, dc cvac and str before that" % os.path.basename(OBJ_C)
else:
    skip("R2 (object)", OBJ_WHY or "no object")
rule("R2", not bad, "smp_release_core is noinline and called once, from the release loop" + objmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R3
bad = []
tgt_a = C.find("#ifndef SMP_HOST_SEAM")
tgt_b = C.find("#else", tgt_a)
tgt_c = C.find("#endif", tgt_b)
if min(tgt_a, tgt_b, tgt_c) < 0:
    bad.append("no '#ifndef SMP_HOST_SEAM ... #else ... #endif' seam block")
else:
    tgt, host = C[tgt_a:tgt_b], C[tgt_b:tgt_c]
    m = re.search(r"smp_fetch\s*\(\s*uintptr_t\s+\w+\s*\)\s*\{(.*?)\n\s*return[^;]*;\s*\}", tgt, re.S) or \
        re.search(r"smp_fetch\s*\(\s*uintptr_t\s+\w+\s*\)\s*\{(.*?)\}", tgt, re.S)
    if not m:
        bad.append("no target smp_fetch")
    else:
        body = m.group(1)
        stmts = re.findall(r'__asm__\s+volatile\s*\(\s*((?:"[^"]*"\s*)+)', body)
        if len(stmts) != 1 or len(re.findall(r"\b(?:__)?asm(?:__)?\b", body)) != 1:
            bad.append("the target smp_fetch has %d asm statements, not exactly one" % len(re.findall(r"\b(?:__)?asm(?:__)?\b", body)))
        else:
            tmpl = "".join(re.findall(r'"([^"]*)"', stmts[0])).replace("\\n", "\n").replace("\\t", "")
            seq = [re.sub(r"\s+", " ", x).strip() for x in tmpl.split("\n") if x.strip()]
            if not (len(seq) == 3 and re.match(r"dc civac\b", seq[0]) and seq[1] == "dsb sy" and re.match(r"ldr\b", seq[2])):
                bad.append("the target template is %r, not exactly dc civac / dsb sy / ldr" % seq)
    others = [t for t in re.findall(r'__asm__\s+volatile\s*\(\s*"([^"]*)"', C) if "civac" not in t]
    if any(re.search(r"\bldr\b|\bldp\b|\bldur\b", t) for t in others):
        bad.append("an asm template other than smp_fetch's loads")
    hm = re.search(r"smp_fetch\s*\(\s*uintptr_t\s+(\w+)\s*\)\s*\{([^}]*)\}", host)
    if not hm:
        bad.append("no host smp_fetch")
    else:
        hb = hm.group(2)
        pos = [hb.find(t) for t in ("smp_dc_civac", "smp_dsb_sy", "smp_rd64")]
        if min(pos) < 0 or not (pos[0] < pos[1] < pos[2]):
            bad.append("the host smp_fetch is not smp_dc_civac, smp_dsb_sy, smp_rd64 in that order")
    if len(re.findall(r"\bsmp_rd64\s*\(", C)) != 1:
        bad.append("'smp_rd64(' occurs %d times in smp_rpi4.c (want exactly 1)" % len(re.findall(r"\bsmp_rd64\s*\(", C)))
objmsg = ""
if OBJ_C:
    ins = disasm(OBJ_C)
    dcs = [i for i, x in enumerate(ins) if x[1] == "dc" and x[2].startswith("civac")]
    if not dcs:
        bad.append("object: no dc civac at all")
    for i in dcs:
        base = ins[i][2].split(",")[1].strip()
        ok = i + 2 < len(ins) and ins[i + 1][1] == "dsb" and ins[i + 1][2] == "sy" and ins[i + 2][1] == "ldr" \
            and re.search(r"\[%s\]$" % re.escape(base), ins[i + 2][2])
        if not ok:
            bad.append("object: dc civac at 0x%x is not followed at once by dsb sy and ldr from [%s]" % (ins[i][0], base))
            break
    objmsg = "; object: all %d dc civac are followed at once by dsb sy and an ldr from the same base" % len(dcs)
else:
    skip("R3 (object)", OBJ_WHY or "no object")
rule("R3", not bad, "target smp_fetch is one asm block dc civac/dsb sy/ldr, nothing else loads; host form civac, dsb, rd64; smp_rd64( once" + objmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R4
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    labels = {e[1] for e in st if e[0] == "label"}
    nums = {l for l in labels if l.isdigit()}
    a, b = lab_idx(st, "smp_core0_fault"), lab_idx(st, "smp_core0_fault_end")
    calls = [(i, e) for i, e in enumerate(st) if e[0] == "ins" and mnem(e) in ("bl", "blr", "br")]
    if len(calls) != 1 or ops(calls[0][1]) != "smp_core0_fatal" or mnem(calls[0][1]) != "bl" or not (a < calls[0][0] < b):
        bad.append("%s: calls %s (want one 'bl smp_core0_fatal' inside smp_core0_fault..._end)" % (tag, [e[1] for _, e in calls]))
    for e in insns(st):
        mn = mnem(e)
        if mn == "b" or mn.startswith("b.") or mn in ("cbz", "cbnz", "tbz", "tbnz"):
            t = ops(e).split(",")[-1].strip()
            mm = re.fullmatch(r"(\d+)[fb]", t)
            if tag == "cores" and e[1] == "b.eq smp_den_worker":   # R0542 (ADR-0081 D2.1): the one branch out of the file, in smp_idle
                continue
            if not ((mm and mm.group(1) in nums) or t in labels):
                bad.append("%s: '%s' branches to '%s', not a label of the file" % (tag, e[1], t))
    if tag == "cores":
        outs = [e[1] for e in insns(st) if e[1] == "b.eq smp_den_worker"]
        k_ = lab_idx(st, "smp_idle")
        if len(outs) != 1 or k_ < 0 or ("ins", "b.eq smp_den_worker") not in st[k_ + 1:k_ + 4]:
            bad.append("cores: %d 'b.eq smp_den_worker' (want exactly one, in smp_idle)" % len(outs))
# R0542 (ADR-0081 D2.2, D16): the worker's only bl is in smp_den_worker.S - one bl, to smp_den_worker_main, every other branch to a label of
# that file; it is the cores images' file (CMake adds it only with AMINDS_SMP_CORES)
_dw = strip_comments(read(os.path.join(SRC, "smp_den_worker.S"))) if os.path.exists(os.path.join(SRC, "smp_den_worker.S")) else ""
if not _dw:
    bad.append("smp_den_worker.S is missing")
else:
    _lab = set(re.findall(r"(?m)^\s*([A-Za-z_]\w*):", _dw))
    _bl = re.findall(r"(?m)^\s*(bl|blr|br)\s+(\S+)", _dw)
    if _bl != [("bl", "smp_den_worker_main")]:
        bad.append("smp_den_worker.S calls %s (want exactly one 'bl smp_den_worker_main')" % _bl)
    for m_ in re.finditer(r"(?m)^\s*(b|b\.\w+|cbn?z|tbn?z)\s+(?:[^\n]*,\s*)?([A-Za-z_]\w*)\s*$", _dw):
        if m_.group(2) not in _lab:
            bad.append("smp_den_worker.S: '%s' branches to '%s', not a label of the file" % (m_.group(1), m_.group(2)))
rule("R4", not bad, "the only call is bl smp_core0_fatal inside smp_core0_fault; every branch target is a label of the file (both variants)" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R5
hits = []
for f in sorted(os.listdir(SRC)):
    if f.endswith((".c", ".h", ".S")) and re.search(r"\bdc\s+(?:isw|csw|cisw)\b", strip_comments(read(os.path.join(SRC, f)))):
        hits.append(f)
rule("R5", set(hits) <= {"mmu.c"}, "dc isw/csw/cisw occur in src/hal/rpi4 only in mmu.c (%s)" % hits if set(hits) <= {"mmu.c"} else "set/way maintenance outside mmu.c: %s" % hits)

# ---------------------------------------------------------------- R6
bad = []
mac = VAR["plain"].get("macros") or {}
slot = mac.get("SMP_SLOT", ([], []))[1]
table = mac.get("SMP_TABLE", ([], []))[1]
if not slot or re.sub(r"\s+", " ", slot[0]) != ".balign 0x80":
    bad.append("SMP_SLOT does not begin with .balign 0x80 (%r)" % (slot[:1],))
want_tab = ["SMP_SLOT %d, \\handler" % k for k in range(16)]
got_tab = [re.sub(r"\s+", " ", re.sub(r"\s*,\s*", ", ", x)) for x in table if x.startswith("SMP_SLOT")]
if got_tab != want_tab:
    bad.append("SMP_TABLE does not expand SMP_SLOT 0..15 in order (%d expansions)" % len(got_tab))
raw_lines = [re.sub(r"\s+", " ", x.strip()) for x in (VAR["plain"]["sym"] or "").splitlines() if x.strip()]
for tname, h in (("smp_vectors_el2", "smp_fault_el2"), ("smp_vectors_el1", "smp_fault_el1")):
    try:
        k = raw_lines.index(tname + ":")
        if raw_lines[k - 1] not in (".balign 2048", ".global %s" % tname) or ".balign 2048" not in raw_lines[max(0, k - 2):k]:
            bad.append("%s is not preceded by .balign 2048" % tname)
        if raw_lines[k + 1] != "SMP_TABLE %s" % h:
            bad.append("%s is not followed by exactly one 'SMP_TABLE %s'" % (tname, h))
    except ValueError:
        bad.append("no %s label" % tname)
st = VAR["plain"].get("st") or []
for tname in ("smp_vectors_el2", "smp_vectors_el1"):
    i = lab_idx(st, tname)
    n_slots = 0
    for e in st[i + 1:]:
        if e[0] == "label":
            break
        if e[0] == "ins" and re.fullmatch(r"mov w15, #\d+", e[1]):
            n_slots += 1
    if n_slots != 16:
        bad.append("%s expands to %d slots, not 16" % (tname, n_slots))


def slot_check(path, base_of, label):
    res = []
    for tname in ("smp_vectors_el2", "smp_vectors_el1"):
        b = base_of.get(tname)
        if b is None:
            res.append("%s: no symbol %s" % (label, tname)); continue
        # an address window, not -j: in a linked ELF .text.smp_vec is merged into .text
        ins = {a: (m, o) for a, m, o in disasm(path, ["--start-address=0x%x" % b, "--stop-address=0x%x" % (b + 0x800)])}
        if b % 2048:
            res.append("%s: %s at 0x%x is not 2 KiB aligned" % (label, tname, b))
        for k in range(16):
            x = ins.get(b + 0x80 * k)
            mm = re.fullmatch(r"w15,\s*#(\S+)", x[1]) if x and x[0] == "mov" else None
            if not mm or int(mm.group(1), 0) != k:
                res.append("%s: %s slot %d at +0x%x is %r, not mov w15, #%d" % (label, tname, k, 0x80 * k, x, k)); break
    return res


objmsg = ""
if OBJ_S:
    sec = run([READELF, "-S", "-W", OBJ_S]).stdout
    m = re.search(r"\.text\.smp_vec\s+PROGBITS\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+(\d+)", sec)
    al = int(m.group(1)) if m else 0
    if al < 2048:
        bad.append("object: .text.smp_vec is aligned %d, not >= 2048" % al)
    syms = {}
    for l in run([NM, OBJ_S]).stdout.splitlines():
        p = l.split()
        if len(p) == 3 and p[2] in ("smp_vectors_el1", "smp_vectors_el2"):
            syms[p[2]] = int(p[0], 16)
    bad += slot_check(OBJ_S, syms, "smp_entry.S.obj")
    objmsg = "; object: .text.smp_vec aligned %d, slot k's mov w15,#k at +0x80*k in both tables" % al
    if ELF:
        syms = {}
        for l in run([NM, ELF]).stdout.splitlines():
            p = l.split()
            if len(p) == 3 and p[2] in ("smp_vectors_el1", "smp_vectors_el2"):
                syms[p[2]] = int(p[0], 16)
        bad += slot_check(ELF, syms, "ELF")
        objmsg += "; ELF: el2 table at 0x%x, el1 at 0x%x, both 2 KiB aligned" % (syms.get("smp_vectors_el2", 0), syms.get("smp_vectors_el1", 0))
else:
    skip("R6 (object)", OBJ_WHY or "no object")
rule("R6", not bad, "SMP_SLOT begins .balign 0x80; each table is one SMP_TABLE of 16 slots after .balign 2048" + objmsg if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R6b
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    for a, b, el, other in (("smp_fault_el2", "smp_fault_el1", "el2", "el1"), ("smp_fault_el1", "smp_core0_fault", "el1", "el2")):
        rg = region(st, a, b)
        if rg is None:
            bad.append("%s: no region %s..%s" % (tag, a, b)); continue
        ii = insns(rg)
        if any(re.search(r"\bsp\b", e[1]) or mnem(e) in ("stp", "ldp") for e in ii):
            bad.append("%s: %s uses sp, stp or ldp" % (tag, a))
        if not ii or ii[-1][1] != "b smp_halt":
            bad.append("%s: %s does not end in b smp_halt" % (tag, a))
        reads = {re.sub(r"^\w+, ", "", ops(e)) for e in ii if mnem(e) == "mrs"}
        for r_ in ("esr", "elr", "far", "spsr"):
            if "%s_%s" % (r_, el) not in reads or "%s_%s" % (r_, other) in reads:
                bad.append("%s: %s does not read %s_%s (only)" % (tag, a, r_, el))
    rg = region(st, "smp_core0_fault", "smp_core0_fault_end")
    if rg is None:
        bad.append("%s: no smp_core0_fault..._end" % tag)
    else:
        ii = insns(rg)
        sps = [k for k, e in enumerate(ii) if re.search(r"\bsp\b", e[1])]
        blk = [k for k, e in enumerate(ii) if e[1] == "bl smp_core0_fatal"]
        if len(sps) != 1 or ii[sps[0]][1] != "mov sp, x5" or not blk or sps[0] > blk[0]:
            bad.append("%s: smp_core0_fault's sp use is %s (want one 'mov sp, x5' before the bl)" % (tag, [ii[k][1] for k in sps]))
rule("R6b", not bad, "the EL2 and EL1 handlers are stackless, read their own EL's esr/elr/far/spsr and end in b smp_halt; core 0's path sets sp once, before the bl" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R7
bad = []
MC = strip_comments(read(os.path.join(SRC, "main.c")))
MF = functions(MC)
km = MF.get("kernel_main", "")
keys = ['marker("3', "smp_rpi4_core0_vectors();", "mmu_enable();", 'marker("4', "smp_rpi4_release_all();", 'marker("5']
pos = []
for k in keys:
    c = km.count(k)
    if c != 1:
        bad.append("'%s' occurs %d times in kernel_main" % (k, c))
    pos.append(km.find(k))
if not bad and pos != sorted(pos):
    bad.append("order in kernel_main is not marker 3, core0_vectors, mmu_enable, marker 4, release_all, marker 5")


def under_ifdef(text, call):
    i = text.find(call)
    if i < 0:
        return False
    pre = text[:i]
    a = pre.rfind("#ifdef AMINDS_SMP\n")
    if a < 0 or re.search(r"#\s*(?:endif|else|elif|if)", pre[a + 1:]):
        return False
    post = text[i + len(call):]
    nxt = re.search(r"#\s*\w+", post)
    return bool(nxt) and nxt.group(0).replace(" ", "") == "#endif" and not post[:nxt.start()].strip()


for call in ("smp_rpi4_core0_vectors();", "smp_rpi4_release_all();"):
    if not under_ifdef(km, call):
        bad.append("%s is not alone under #ifdef AMINDS_SMP" % call)
ks = MF.get("ks_on_status", "")
if MC.count("smp_rpi4_status_field();") != 1 or not under_ifdef(ks, "smp_rpi4_status_field();"):
    bad.append("smp_rpi4_status_field(); is not once, in ks_on_status, under #ifdef AMINDS_SMP")
if not re.search(r'#ifdef AMINDS_SMP\n#include "smp_rpi4\.h"\s*\n#endif', MC):
    bad.append('#include "smp_rpi4.h" is not alone under #ifdef AMINDS_SMP')
rule("R7", not bad, "kernel_main: marker 3, core0_vectors, mmu_enable, marker 4, release_all, marker 5, each call once under #ifdef AMINDS_SMP; the status field and the include likewise" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R8
bad = []
bc_path = os.path.join(REL, "tests/host/base_commit.txt")
basec = read(bc_path).strip() if os.path.exists(bc_path) else ""
if not basec:
    bad.append("tests/host/base_commit.txt missing")
else:
    for f in ("mmu.c", "mmu.h", "boot.S", "link.ld", "uart0.c", "uart0.h"):
        r = subprocess.run(["git", "-C", GITR, "show", "%s:src/hal/rpi4/%s" % (basec, f)], capture_output=True)
        if r.returncode != 0:
            bad.append("git show %s:%s failed (SMP_GIT=%s)" % (basec[:8], f, GITR)); continue
        up = unflip("src/hal/rpi4/" + f)         # R0539 (ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the file as it was before the flip's declared hunks
        if up is None:
            bad.append("%s: R0539's declared hunks do not reverse-apply" % f)
        else:
            with open(up, "rb") as fh:
                if fh.read() != r.stdout:
                    bad.append("%s differs from the base %s" % (f, basec[:8]))
for f in NEWF:
    t = strip_comments(read(os.path.join(SRC, f)))
    for nm_ in ("MAIR_VALUE", "TCR_VALUE", "g_level1", "build_tables", "mmu_enable"):
        if re.search(r"\b%s\b" % nm_, t):
            bad.append("%s names %s" % (f, nm_))
rule("R8", not bad, "mmu.c mmu.h boot.S link.ld uart0.c uart0.h equal the base %s; the new files name no MMU internals" % basec[:8] if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R9
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    a, j = lab_idx(st, "smp_secondary_entry"), lab_idx(st, "smp_joined")
    k = lab_idx(st, "smp_idle")
    if min(a, j, k) < 0:
        bad.append("%s: labels missing" % tag); continue
    end = k
    while end < len(st) and not (st[end][0] == "ins" and st[end][1] == "b smp_idle"):
        end += 1
    pre = insns(st[a + 1:j])
    for e in pre:
        mo = memop(e)
        if mo and not ((mo[0] == "st" and mo[1] == "x20") or (mo[0] == "ld" and mo[1] == "x0")):
            bad.append("%s: before the join '%s' (stores use x20, the parameter loads x0)" % (tag, e[1]))
    post = st[j + 1:end + 1]
    ta, th = lab_idx(post, "smp_test_abort"), lab_idx(post, "smp_test_hvc")
    for idx, e in enumerate(post):
        if e[0] != "ins":
            continue
        mo = memop(e)
        if not mo:
            continue
        if tag == "fault" and ta >= 0 and ta < idx < th and e[1] == "ldr x0, [x1]":
            continue                     # the deliberate fault (R15 confines it)
        if mo[1] not in ("x26", "sp"):
            bad.append("%s: after the join '%s' (record accesses use x26 or sp)" % (tag, e[1]))
    ii = insns(st[a + 1:j])
    js = [n for n, e in enumerate(ii) if e[1] == "msr sctlr_el1, x0" and n >= 2 and ii[n - 1][1] == "orr x0, x0, x1"]
    if len(js) != 1:
        bad.append("%s: no single 'orr x0, x0, x1; msr sctlr_el1, x0' (the join)" % tag)
    else:
        n = js[0]
        movs = [e for e in ii[:n - 1] if re.fullmatch(r"mov x1, #\S+", e[1])]
        if not movs or movs[-1][1] != "mov x1, #SMP_SCTLR_MCI":
            bad.append("%s: x1 is not SMP_SCTLR_MCI at the join" % tag)
        if [e[1] for e in ii[n + 1:]] != ["isb"]:
            bad.append("%s: the join's msr is followed by %s before smp_joined, not only isb" % (tag, [e[1] for e in ii[n + 1:]]))
rule("R9", not bad, "before smp_joined every store is x20-based and the loads x0-based; after it every record access is x26 or sp; the join's msr (orr with SMP_SCTLR_MCI) is followed only by isb" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R10
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    ii = insns(st)
    er = [n for n, e in enumerate(ii) if e[1] == "eret"]
    if len(er) != 1:
        bad.append("%s: %d eret" % (tag, len(er))); continue
    main = ii[:er[0]]
    for reg, prev_mn, val in (("cpacr_el1", "orr", 3 << 20), ("cptr_el2", "bic", 1 << 10)):
        w = [n for n, e in enumerate(main) if mnem(e) == "msr" and ops(e).startswith(reg + ",")]
        if len(w) != 1:
            bad.append("%s: %d msr %s before eret" % (tag, len(w), reg)); continue
        p = main[w[0] - 1]
        if mnem(p) != prev_mn or imm(ops(p).split(",")[-1]) != val:
            bad.append("%s: msr %s preceded by '%s', not %s #0x%x" % (tag, reg, p[1], prev_mn, val))
    fp = [n for n, e in enumerate(st) if e[0] == "ins" and mnem(e) == "mrs" and ops(e).endswith(", fpcr")]
    at, s16 = lab_idx(st, "smp_at_el1"), next((n for n, e in enumerate(st) if e == ("step", 16)), -1)
    if len(fp) != 1 or not (at < fp[0] < s16):
        bad.append("%s: mrs fpcr x%d, not once between smp_at_el1 and STEP_E 16" % (tag, len(fp)))
tot = {}
for f in os.listdir(SRC):
    if f.endswith((".c", ".h", ".S")):
        t = strip_comments(read(os.path.join(SRC, f)))
        for reg in ("cpacr_el1", "cptr_el2"):
            c = len(re.findall(r"\bmsr\s+%s\b" % reg, t))
            if c:
                tot.setdefault(reg, []).append((f, c))
for reg in ("cpacr_el1", "cptr_el2"):
    if sorted(tot.get(reg, [])) != [("boot.S", 1), ("smp_entry.S", 1)]:     # R0539 (ADR-0078 D3, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): core 0's enable, once, in boot.S (F2 of tests/check_smp_flip.sh pins where)
        bad.append("msr %s in src/hal/rpi4: %s (want once in boot.S, R0539's, and once in smp_entry.S)" % (reg, tot.get(reg)))
rule("R10", not bad, "one msr cpacr_el1 after orr #(3<<20), one msr cptr_el2 after bic #(1<<10), both at EL2 and nowhere else in src/hal/rpi4; one mrs fpcr between smp_at_el1 and STEP_E 16" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R11 / R12
b11, b12 = [], []
for tag in VAR:
    st = VAR[tag].get("st") or []
    ii = insns(st)
    w = [n for n, e in enumerate(ii) if mnem(e) == "msr" and ops(e).startswith("s3_1_c15_c2_1,")]
    if len(w) != 1:
        b11.append("%s: %d msr s3_1_c15_c2_1" % (tag, len(w)))
    else:
        n = w[0]
        reg = ops(ii[n]).split(",")[1].strip()
        o, t = ii[n - 1], ii[n - 2]
        if not (mnem(o) == "orr" and ops(o).startswith("%s, %s," % (reg, reg)) and imm(ops(o).split(",")[-1]) == 0x40):
            b11.append("%s: msr preceded by '%s', not orr %s, %s, #0x40" % (tag, o[1], reg, reg))
        mt = re.fullmatch(r"tbnz (\w+), #6, (\w+)", t[1])
        if not mt or mt.group(1) != reg:
            b11.append("%s: '%s' before the orr is not tbnz %s, #6" % (tag, t[1], reg))
        else:
            tgt = mt.group(2)
            lab = re.fullmatch(r"(\d+)f", tgt)
            idx = [k for k, e in enumerate(st) if e[0] == "label" and e[1] == (lab.group(1) if lab else tgt)]
            msr_i = [k for k, e in enumerate(st) if e == ii[n]][0]
            if not idx or not any(k > msr_i for k in idx):
                b11.append("%s: the tbnz does not skip the msr" % tag)
    if any(mnem(e) == "mov" and imm(ops(e).split(",")[-1]) == 0x40 for e in ii + insns(VAR[tag].get("stn") or []) if "," in ops(e)):
        b11.append("%s: a mov of #0x40" % tag)
    w = [n for n, e in enumerate(ii) if mnem(e) == "msr" and ops(e).startswith("hcr_el2,")]
    if len(w) != 1:
        b12.append("%s: %d msr hcr_el2" % (tag, len(w)))
    else:
        n = w[0]
        reg = ops(ii[n]).split(",")[1].strip()
        p = ii[n - 1]
        if not (mnem(p) == "mov" and ops(p).startswith(reg + ",") and imm(ops(p).split(",")[-1]) == 0x80000000):
            b12.append("%s: msr hcr_el2 preceded by '%s', not mov %s, #0x80000000" % (tag, p[1], reg))
    for reg, val in (("cnthctl_el2", 4), ("cntkctl_el1", 4), ("mdcr_el2", 3 << 5)):
        w = [n for n, e in enumerate(ii) if mnem(e) == "msr" and ops(e).startswith(reg + ",")]
        if len(w) != 1:
            b12.append("%s: %d msr %s" % (tag, len(w), reg)); continue
        p = ii[w[0] - 1]
        if not (mnem(p) == "bic" and imm(ops(p).split(",")[-1]) == val):
            b12.append("%s: msr %s preceded by '%s', not bic #0x%x" % (tag, reg, p[1], val))
rule("R11", not b11, "one msr CPUECTLR_EL1, preceded by tbnz #6 (skipping it) and orr #0x40; no mov #0x40" if not b11 else "; ".join(b11))
rule("R12", not b12, "msr hcr_el2 written whole from mov #0x80000000; bic #4 before cnthctl_el2 and cntkctl_el1; bic #(3<<5) before mdcr_el2" if not b12 else "; ".join(b12))

# ---------------------------------------------------------------- R13
hits = re.findall(r"uart0|am_pmu|kernel_main|mmu_enable|build_tables|__bss_start|__bss_end|_stack_top", CS_S)
hits += re.findall(r"uart0|am_pmu|kernel_main|mmu_enable|build_tables|__bss_start|__bss_end|_stack_top|pm\w+_el0",   # R0542 (ADR-0081 D16): and the worker's file
                   strip_comments(read(os.path.join(SRC, "smp_den_worker.S"))) if os.path.exists(os.path.join(SRC, "smp_den_worker.S")) else "")
# [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"), D4; spec revision 5, 10.4: R13's second findall reads
#  the USB worker's file too, as it reads the den worker's. The text above is not changed.]
hits += re.findall(r"uart0|am_pmu|kernel_main|mmu_enable|build_tables|__bss_start|__bss_end|_stack_top|pm\w+_el0",
                   strip_comments(read(os.path.join(SRC, "smp_usb_worker.S"))) if os.path.exists(os.path.join(SRC, "smp_usb_worker.S")) else "")
rule("R13", not hits, "smp_entry.S names no uart0, am_pmu, kernel_main, mmu_enable, build_tables, __bss_start/__bss_end, _stack_top" if not hits else "found: %s" % sorted(set(hits)))

# ---------------------------------------------------------------- R14
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    k = lab_idx(st, "smp_idle")
    if tag == "cores":   # R0542 (ADR-0081 D2.1, D16): core 1's exit first, then the unchanged idle loop
        pre2 = insns(st[k + 1:k + 1 + 6])[:2]
        if [e[1] for e in pre2] != ["cmp x21, #1", "b.eq smp_den_worker"]:
            bad.append("cores: smp_idle begins %s (want cmp x21, #1; b.eq smp_den_worker)" % [e[1] for e in pre2])
        st = st[:k + 1] + [e for e in st[k + 1:] if e not in pre2][:]   # the rest of the rule reads the loop after them
    seq = insns(st[k + 1:k + 1 + 12])[:5]
    ok = len(seq) == 5 and seq[0][1] == "wfe" and mnem(seq[1]) == "ldr" and mnem(seq[2]) == "add" and imm(ops(seq[2]).split(",")[-1]) == 1 \
        and mnem(seq[3]) == "str" and seq[4][1] == "b smp_idle"
    if not ok:
        bad.append("%s: smp_idle is %s" % (tag, [e[1] for e in seq]))
    if any(mnem(e) in ("wfi", "sev", "sevl") for e in insns(st)):
        bad.append("%s: a wfi or sev in the file" % tag)
rule("R14", not bad, "smp_idle is wfe, ldr, add #1, str, b smp_idle; no wfi, no sev in the file" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R15
bad = []
nsev = {f: len(re.findall(r"\bsev\b", strip_comments(read(os.path.join(SRC, f))))) for f in NEWF}
if nsev != {"smp_layout.h": 0, "smp_rpi4.h": 0, "smp_rpi4.c": 1, "smp_entry.S": 0}:
    bad.append("sev counts %s (want once, in smp_rpi4.c)" % nsev)
_dws = strip_comments(read(os.path.join(SRC, "smp_den_worker.S"))) if os.path.exists(os.path.join(SRC, "smp_den_worker.S")) else ""
if re.search(r"\b(sev|sevl|hvc|smc|wfi)\b", _dws):   # R0542 (ADR-0081 D16): the cores worker's file has none either
    bad.append("smp_den_worker.S holds a sev, sevl, hvc, smc or wfi")
# [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23, D4; spec revision 5, 10.4: R15's _dws reads the USB worker's file too.]
_dws = strip_comments(read(os.path.join(SRC, "smp_usb_worker.S"))) if os.path.exists(os.path.join(SRC, "smp_usb_worker.S")) else ""
if re.search(r"\b(sev|sevl|hvc|smc|wfi)\b", _dws):
    bad.append("smp_usb_worker.S holds a sev, sevl, hvc, smc or wfi")
if any(mnem(e) == "hvc" for e in insns(VAR.get("cores", {}).get("st") or [])):
    bad.append("the cores variant of smp_entry.S holds an hvc")
pl, fl = insns(VAR["plain"].get("st") or []), insns(VAR["fault"].get("st") or [])
for tag, ii, want in (("without the macro", pl, 0), ("with the macro", fl, 1)):
    h = sum(1 for e in ii if mnem(e) == "hvc")
    mz = sum(1 for e in ii if e[1] == "movz x1, #0x10, lsl #32")
    if (h, mz) != (want, want):
        bad.append("%s: %d hvc and %d 'movz x1, #0x10, lsl #32' (want %d each)" % (tag, h, mz, want))
objmsg = ""
if ELF and not fault_build:
    n = sum(1 for _, m, _ in disasm(ELF) if m == "hvc")
    if n:
        bad.append("the K-SMP ELF contains %d hvc" % n)
    objmsg = "; the K-SMP ELF has no hvc"
elif ELF and fault_build:
    objmsg = "; (a K-SMP-FAULT build: its ELF is not required to be hvc-free)"
elif OBJ_S:
    n = sum(1 for _, m, _ in disasm(OBJ_S) if m == "hvc")
    if n:
        bad.append("smp_entry.S.obj (no macro) contains %d hvc" % n)
    objmsg = "; the assembled object without the macro has no hvc"
else:
    skip("R15 (object)", OBJ_WHY or "no object")
rule("R15", not bad, "sev once, in smp_rpi4.c; hvc and the fault address only under AMINDS_SMP_FAULT_TEST" + objmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R16
bad = []
for m in re.finditer(r"\bsmp_wr64\s*\(", C):
    pre = C[max(0, m.start() - 40):m.start()]
    if re.search(r"void\s+$", pre):
        continue                               # the definition
    i, depth = m.end(), 0
    j = i
    while j < len(C):
        if C[j] == "(":
            depth += 1
        elif C[j] == ")":
            if depth == 0:
                break
            depth -= 1
        elif C[j] == "," and depth == 0:
            break
        j += 1
    a = re.sub(r"^\(\s*uintptr_t\s*\)\s*", "", C[i:j].strip())
    if not (a.startswith("SMP_SPIN_WORD(") or a.startswith("&g_smp_param.") or a.startswith("SMP_STACK_BASE(")):
        bad.append("smp_wr64(%s, ...)" % C[i:j].strip())
occ = [C[max(0, m.start() - 60):m.end() + 20] for m in re.finditer(r"\bg_smp_rec\b", C)]
okocc = [o for o in occ if re.search(r"smp_rec_t\s+g_smp_rec\s*\[", o) or re.search(r"#define\s+SMP_REC_EARLY\(n\)\s+\(\(uintptr_t\)&g_smp_rec\[", o)]
if len(occ) != 2 or len(okocc) != 2:
    bad.append("g_smp_rec occurs %d times; outside its definition and SMP_REC_EARLY: %d" % (len(occ), len(occ) - len(okocc)))
if re.search(r"\bmem(?:set|cpy|move)\b", C):
    bad.append("memset/memcpy/memmove in smp_rpi4.c")
rule("R16", not bad, "every smp_wr64 call stores to a spin word, a g_smp_param field or a stack-base canary; g_smp_rec only in its definition and SMP_REC_EARLY" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R17
bad = []
rc_ = CF.get("smp_release_core", "")
fl_ = re.search(r"for\s*\(\s*;\s*;\s*\)\s*\{(.*)", rc_, re.S)
if not fl_ or not re.search(r"\bnow\s*-\s*o->t0\s*>=\s*tmo\s*\)\s*\{[^}]*\bbreak\s*;", fl_.group(1), re.S):
    bad.append("the poll loop of smp_release_core has no 'now - o->t0 >= tmo' break")
if not re.search(r"\btmo\s*=\s*freq\s*/\s*SMP_TIMEOUT_DIV\b", rc_):
    bad.append("tmo is not freq / SMP_TIMEOUT_DIV in smp_release_core")
if not re.search(r"\bfreq\s*=\s*smp_freq\s*\(\s*\)", CF.get("smp_rpi4_release_all", "")) or \
        not re.search(r"\bsmp_release_core\s*\(\s*n\s*,\s*freq\s*,", CF.get("smp_rpi4_release_all", "")) or \
        not re.search(r"\bsmp_rd_freq\s*\(\s*\)", CF.get("smp_freq", "")):
    bad.append("freq is not smp_freq() (from smp_rd_freq()) passed to smp_release_core")
if LAY.get("SMP_TIMEOUT_DIV") != 100:
    bad.append("SMP_TIMEOUT_DIV is %s, not 100" % LAY.get("SMP_TIMEOUT_DIV"))
rule("R17", not bad, "the poll loop breaks on now - t0 >= tmo; tmo = freq / SMP_TIMEOUT_DIV (100) with freq from smp_rd_freq()" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R18
bad = []
CM = read(os.path.join(SRC, "CMakeLists.txt"))
CMC = re.sub(r"(?m)#.*$", "", CM)
for o in ("AMINDS_SMP", "AMINDS_SMP_FAULT_TEST"):
    dflt = "ON" if o == "AMINDS_SMP" else "OFF"      # R0539 (ADR-0078 D1, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): AMINDS_SMP defaults ON
    if not re.search(r'option\(\s*%s\s+"[^"]*"\s+%s\s*\)' % (o, dflt), CMC):
        bad.append("%s is not an option defaulting %s" % (o, dflt))
fat = lambda cond, text: re.search(r"if\s*\(\s*%s\s*\)\s*message\s*\(\s*FATAL_ERROR\s+\"%s" % (cond, re.escape(text)), CMC, re.S)
if not fat(r"AMINDS_SMP_FAULT_TEST\s+AND\s+NOT\s+AMINDS_SMP", "R0535: AMINDS_SMP_FAULT_TEST=ON needs AMINDS_SMP=ON"):
    bad.append("no fault-test-without-SMP refusal")
if not fat(r"AMINDS_SMP\s+AND\s+AMINDS_SUBSTRATE_PROBE", "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused"):
    bad.append("no SMP-with-probe refusal (m9)")
hb = re.search(r"if\s*\(\s*AMINDS_BOARD_HASH\s*\)(.*?)\nendif\(\)", CMC, re.S)
if not hb or not re.search(r'if\s*\(\s*AMINDS_SMP\s+AND\s+NOT\s+AMINDS_SMP_CORES\s*\)\s*message\s*\(\s*FATAL_ERROR\s+"R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused', hb.group(1)):   # R0542 (ADR-0081 D6.3): the lift, at its one site
    bad.append("no SMP-with-board-hash refusal in the AMINDS_BOARD_HASH block")
sfp = re.findall(r"set_source_files_properties\s*\(([^)]*)\)", CMC)
if not any("smp_rpi4.c" in s and "-fno-lto" in s for s in sfp):
    bad.append("smp_rpi4.c does not carry -fno-lto")
a_ = CMC.find('string(APPEND _img_cfg " smp=on")')
fz = CMC.find("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
if a_ < 0 or fz < 0 or a_ > fz:
    bad.append("' smp=on' is not appended to _img_cfg above the freeze")
fire = ""
if "R18fire" in SKIPRUN:
    skip("R18 (fire)", "SMP_SKIP_RUN=R18fire (the mutation runner; the unmutated run and M30/M47 run it)")
elif not HAVE_CROSS:
    skip("R18 (fire)", "no cross toolchain: the refusals are not configured")
else:
    tc = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
    combos = [("fault test without SMP", ["-DAMINDS_SMP=OFF", "-DAMINDS_SMP_FAULT_TEST=ON"], "R0535: AMINDS_SMP_FAULT_TEST=ON needs AMINDS_SMP=ON"),
              ("SMP with the probe", ["-DAMINDS_SMP=ON", "-DAMINDS_SUBSTRATE_PROBE=ON"], "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON"),
              ("SMP with the board hash", ["-DAMINDS_SMP=ON", "-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=" + ROM],
               "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON"),
              # R0539 (ADR-0078 D2, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the DEFAULT is ON, so the probe and the hash image without -DAMINDS_SMP=OFF stop, and say what to type
              ("the probe with the default", ["-DAMINDS_SUBSTRATE_PROBE=ON"], "build the probe image with -DAMINDS_SMP=OFF"),
              ("the board hash with the default", ["-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=" + ROM], "build the hash image with -DAMINDS_SMP=OFF")]
    fired = []
    for nm_, args, msg in combos:
        if any("BOARD_HASH" in a for a in args) and not os.path.exists(ROM):
            skip("R18 (fire, %s)" % nm_, "the Kickstart ROM %s is not present (the hash image needs it before the refusal)" % ROM)
            continue
        d = tempfile.mkdtemp(prefix="r0535_r18.")   # outside every work tree: the ROM placement rule allows it; removed at once
        try:
            r = run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=r18"] + args)
        finally:
            shutil.rmtree(d, ignore_errors=True)
        out = re.sub(r"\s+", " ", r.stdout + r.stderr)      # R0539 (ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): cmake wraps a long message; the new texts are longer than the old prefixes
        if r.returncode == 0 or msg not in out:
            bad.append("configure with %s: rc %d, refusal message %s" % (nm_, r.returncode, "absent" if msg not in out else "present"))
        else:
            fired.append(nm_)
    for nm_, args in (("the probe with -DAMINDS_SMP=OFF", ["-DAMINDS_SMP=OFF", "-DAMINDS_SUBSTRATE_PROBE=ON"]),        # R0539 (ADR-0078 D2, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the explicit OFF is accepted
                      ("the board hash with -DAMINDS_SMP=OFF", ["-DAMINDS_SMP=OFF", "-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=" + ROM])):
        if "BOARD_HASH" in args[1] and not os.path.exists(ROM):
            skip("R18 (accepted, %s)" % nm_, "the Kickstart ROM %s is not present (the hash image needs it)" % ROM)      # N5: printed, never silent; Gate 4 accepts no SKIP
            continue
        d = tempfile.mkdtemp(prefix="r0539_r18.")
        try:
            r = run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=r18"] + args)
        finally:
            shutil.rmtree(d, ignore_errors=True)
        if r.returncode != 0:
            bad.append("configure with %s: rc %d, not accepted" % (nm_, r.returncode))
        else:
            fired.append(nm_ + " accepted")
    fire = "; scratch configures: %s" % ", ".join(fired)
rule("R18", not bad, "options default (AMINDS_SMP ON, the fault test OFF); the three refusals exist; -fno-lto on smp_rpi4.c; ' smp=on' above the freeze" + fire if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R19
bad = []
for tag in VAR:
    ii = insns(VAR[tag].get("st") or [])
    w = [n for n, e in enumerate(ii) if e[1].startswith("msr sp_el1,")]
    if len(w) != 1:
        bad.append("%s: %d msr sp_el1" % (tag, len(w))); continue
    n = w[0]
    reg = ops(ii[n]).split(",")[1].strip()
    if ii[n - 1][1] != "add %s, %s, #SMP_STACK_SIZE" % (reg, reg) or ii[n - 2][1] != "add %s, %s, x22, lsl #SMP_STACK_SHIFT" % (reg, reg):
        bad.append("%s: msr sp_el1 preceded by %s" % (tag, [ii[n - 2][1], ii[n - 1][1]]))
if LAY.get("SMP_STACK_SIZE") != 1 << LAY.get("SMP_STACK_SHIFT", 0):
    bad.append("SMP_STACK_SIZE %s != 1 << SMP_STACK_SHIFT %s" % (LAY.get("SMP_STACK_SIZE"), LAY.get("SMP_STACK_SHIFT")))
WANT = {"g_smp_stack": (49152, 64), "g_smp_rec": (1536, 256), "g_smp_param": (64, 64)}
objmsg = ""
if ELF:
    got = {}
    for l in run([NM, "-S", ELF]).stdout.splitlines():
        p = l.split()
        if len(p) == 4 and p[3] in WANT:
            got[p[3]] = (int(p[1], 16), int(p[0], 16))
    for s, (size, al) in WANT.items():
        if s not in got or got[s][0] != size or got[s][1] % al:
            bad.append("ELF: %s is %s, want %d bytes, %d-aligned" % (s, got.get(s), size, al))
    objmsg = "; ELF: " + ", ".join("%s %d B at 0x%x" % (s, got[s][0], got[s][1]) for s in WANT if s in got)
elif OBJ_C:
    sec = run([READELF, "-S", "-W", OBJ_C]).stdout
    secal = {}
    for m in re.finditer(r"\[\s*(\d+)\]\s+(\S+)\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+\S+\s+(\d+)", sec):
        secal[int(m.group(1))] = (m.group(2), int(m.group(3)))
    for l in run([READELF, "-s", "-W", OBJ_C]).stdout.splitlines():
        p = l.split()
        if len(p) >= 8 and p[7] in WANT:
            val, size = int(p[1], 16), int(p[2])
            sal = secal.get(int(p[6]), ("?", 0))[1] if p[6].isdigit() else 0
            sname, al = WANT[p[7]]
            if size != sname or sal < al or val % al:
                bad.append("object: %s size %d, section align %d, offset 0x%x" % (p[7], size, sal, val))
    objmsg = "; object: sizes 49152/1536/64 and alignments 64/256/64 (section alignment and offset)"
else:
    skip("R19 (object)", OBJ_WHY or "no object")
rule("R19", not bad, "sp_el1 = g_smp_stack + (n-1) << SMP_STACK_SHIFT + SMP_STACK_SIZE; SMP_STACK_SIZE == 1 << SMP_STACK_SHIFT" + objmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R20
tu = os.path.join(tmpd, "r20.c")
with open(tu, "w") as f:
    f.write('#include "smp_rpi4.h"\nint r20_unused_tu_symbol;\n')
r = run([CC, "-std=c17", "-Wall", "-Wextra", "-Werror", "-fsyntax-only", "-I", SRC, tu])
rule("R20", r.returncode == 0, "smp_rpi4.h compiles (host cc -std=c17 -Wall -Wextra -Werror) with every offset _Static_assert" if r.returncode == 0
     else "smp_rpi4.h does not compile: %s" % (r.stderr.strip().splitlines() or [""])[0][:200])

# ---------------------------------------------------------------- R21
bad = []


def slot_path(seq, label, prefix, late):
    ii = insns(seq)
    st_ = [(n, e) for n, e in enumerate(ii) if memop(e) and memop(e)[0] == "st"]
    fields = [re.sub(r"^#", "", memop(e)[2]) for _, e in st_]
    vi = [k for k, f in enumerate(fields) if f == prefix + "F_VALID"]
    if len(vi) != 1:
        return ["%s: %d valid stores" % (label, len(vi))]
    v = vi[0]
    need = [prefix + "F_" + x for x in ("VEC", "ESR", "ELR", "FAR", "SPSR", "CUREL")]
    res = []
    if set(need) - set(fields[:v]):
        res.append("%s: %s not stored before valid" % (label, sorted(set(need) - set(fields[:v]))))
    after = fields[v + 1:]
    if late:
        if after != ["SMP_L_STATE"]:
            res.append("%s: after valid the stores are %s (want only SMP_L_STATE)" % (label, after))
    elif after:
        res.append("%s: stores after valid: %s" % (label, after))
    for k in ([v] + ([v + 1] if late and len(fields) > v + 1 else [])):
        n_here = st_[k][0]
        n_prev = st_[k - 1][0] if k > 0 else -1
        if not any(e[1] == "dsb sy" for e in ii[n_prev + 1:n_here]):
            res.append("%s: no dsb sy before the store of %s" % (label, fields[k]))
    if not ii or ii[-1][1] != "b smp_halt":
        res.append("%s: does not end in b smp_halt" % label)
    return res


for tag in VAR:
    st = VAR[tag].get("st") or []
    for a, b, lbl, pre_, late in (("smp_fault_el2", "smp_fault_el1", "el2", "SMP_E_", False),
                                  ("smp_fault_el1", "smp_fault_el1_late", "el1 early", "SMP_E_", False),
                                  ("smp_fault_el1_late", "smp_core0_fault", "el1 late", "SMP_L_", True)):
        rg = region(st, a, b)
        bad += ["%s: %s" % (tag, x) for x in (slot_path(rg, lbl, pre_, late) if rg is not None else ["no region %s" % a])]
rule("R21", not bad, "in each fault slot valid is stored last (late: then state <- FAULT), after every fault word, each behind a dsb sy" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R22
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    j, k = lab_idx(st, "smp_joined"), lab_idx(st, "smp_idle")
    seg = st[j + 1:k]
    ii = insns(seg)
    w = [n for n, e in enumerate(ii) if re.fullmatch(r"str (\w+), \[x26, #SMP_L_STATE\]", e[1])]
    if len(w) != 1:
        bad.append("%s: %d JOINED stores" % (tag, len(w))); continue
    n = w[0]
    reg = re.fullmatch(r"str (\w+), .*", ii[n][1]).group(1)
    if ii[n - 1][1] != "mov %s, #SMP_ST_JOINED" % reg or ii[n - 2][1] != "dsb sy":
        bad.append("%s: JOINED store preceded by %s, not dsb sy; mov #SMP_ST_JOINED" % (tag, [ii[n - 2][1], ii[n - 1][1]]))
    if any(memop(e) and memop(e)[0] == "st" for e in ii[n + 1:]):
        bad.append("%s: a store follows JOINED before smp_idle" % tag)
rule("R22", not bad, "the JOINED store follows dsb sy (then its mov) and no store follows it before smp_idle" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R23
RC = re.sub(r"(?m)#.*$", "", read(os.path.join(ROOT, "CMakeLists.txt")))
bad = []
if not re.search(r"add_test\(NAME smp_release_check COMMAND bash \$\{CMAKE_SOURCE_DIR\}/tests/check_smp_release\.sh\)", RC):
    bad.append("no add_test smp_release_check")
if not re.search(r"add_test\(NAME smp_release_unit COMMAND bash \$\{CMAKE_SOURCE_DIR\}/releases/R0535_Secondary_Release/tests/host/run_unit_tests\.sh\)", RC):
    bad.append("no add_test smp_release_unit")
vb = re.search(r"add_custom_target\(verify\b(.*?)\n\)", RC, re.S)
vt = vb.group(1) if vb else ""
for s in ("COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_release.sh", "COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0535_Secondary_Release/tests/host/run_unit_tests.sh"):
    if s not in vt:
        bad.append("verify does not run %s" % s.split("/")[-1])
rule("R23", not bad, "ctest registers smp_release_check and smp_release_unit; the verify target runs both" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R24
bad = []
G = read(os.path.join(ROOT, "tests/check_pmu_confinement.sh"))
gl = G.splitlines()
al = re.findall(r'(?m)^ALLOWED="([^"]*)"', G)
if al != ["src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S src/hal/rpi4/smp_layout.h src/hal/rpi4/smp_rpi4.h src/hal/rpi4/smp_rpi4.c"]:
    bad.append("ALLOWED is %s" % al)
hdr = " ".join(gl[1:6])
if "smp_entry.S" not in hdr or not re.search(r"am_pmu_rpi4\.c, in boot\.S or in smp_entry\.S", hdr):
    bad.append("the header (lines 2-4) does not name smp_entry.S beside am_pmu_rpi4.c and boot.S")
pm = re.findall(r'echo "  \[PASS\] ([^"]*)"', G)
if pm != ["every PMU register access is in am_pmu_rpi4.c, boot.S or smp_entry.S"]:
    bad.append("the PASS message is %s" % pm)
runmsg = ""
if "R24run" in SKIPRUN:
    skip("R24 (run)", "SMP_SKIP_RUN=R24run (the mutation runner)")
else:
    r = run(["bash", os.path.join(ROOT, "tests/check_pmu_confinement.sh")])
    if r.returncode != 0:
        bad.append("tests/check_pmu_confinement.sh fails on the tree: " + " | ".join(l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l))
    else:
        runmsg = "; the guard passes on the tree"
rule("R24", not bad, "ALLOWED is the six files (A-Q1 and \"guardia: a\"); the header and the PASS message name smp_entry.S" + runmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R25
bad = []
S = read(os.path.join(ROOT, "tools/check_rpi4_driver_syntax.sh"))
inv = [re.sub(r"\s+", " ", x) for x in re.findall(r"(?m)^\$CC \$FLAGS(?:[^\n]*\\\n)*[^\n]*$", S)]
want = [(r"-DAMINDS_SMP=1", r"main\.c", r"AMINDS_KICKSTART"), (r"-DAMINDS_KICKSTART=1 -DAMINDS_SMP=1", r"main\.c", None),
        (r"-DAMINDS_SMP=1", r"smp_rpi4\.c", None)]
for a, f, notw in want:
    if not any(re.search(a, x) and re.search(f + r'"?$', x) and not (notw and re.search(notw, x)) for x in inv):
        bad.append("no pass '%s ... %s'" % (a, f.replace("\\", "")))
runmsg = ""
if "R25run" in SKIPRUN:
    skip("R25 (run)", "SMP_SKIP_RUN=R25run (the mutation runner)")
else:
    r = run(["sh", os.path.join(ROOT, "tools/check_rpi4_driver_syntax.sh")])
    if r.returncode != 0:
        bad.append("tools/check_rpi4_driver_syntax.sh fails: " + (r.stderr.strip().splitlines() or [""])[-1][:200])
    else:
        runmsg = "; the script passes"
rule("R25", not bad, "the three passes (main.c with AMINDS_SMP; with AMINDS_KICKSTART and AMINDS_SMP; smp_rpi4.c)" + runmsg if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R26
bad = []
BS = [re.sub(r"\s+", " ", x.strip()) for x in strip_comments(read(os.path.join(SRC, "boot.S"))).splitlines() if x.strip()]
src = {}
for i, l in enumerate(BS):
    if l == "msr sctlr_el1, x0" and i and re.fullmatch(r"ldr x0, =(\S+)", BS[i - 1]):
        src["SMP_SCTLR_EL1_INIT"] = int(re.fullmatch(r"ldr x0, =(\S+)", BS[i - 1]).group(1), 0)
    if l == "msr spsr_el2, x0" and i and re.fullmatch(r"mov x0, #(\S+)", BS[i - 1]):
        src["SMP_SPSR_EL1H"] = int(re.fullmatch(r"mov x0, #(\S+)", BS[i - 1]).group(1), 0)
MM = strip_comments(read(os.path.join(SRC, "mmu.c")))
bits = [re.search(r"#define\s+SCTLR_%s\s+\(\(uint64_t\)1\s*<<\s*(\d+)\)" % b, MM) for b in "MCI"]
if all(bits):
    src["SMP_SCTLR_MCI"] = sum(1 << int(b.group(1)) for b in bits)
LD = strip_comments(read(os.path.join(SRC, "link.ld")))
m = re.search(r"\.\s*=\s*\.\s*\+\s*(0x[0-9a-fA-F]+|\d+)\s*;[^;]*?_stack_top\s*=", LD, re.S)
if m:
    src["SMP_STACK_SIZE"] = int(m.group(1), 0)
for k in ("SMP_SCTLR_EL1_INIT", "SMP_SPSR_EL1H", "SMP_SCTLR_MCI", "SMP_STACK_SIZE"):
    if k not in src:
        bad.append("could not parse %s's source" % k)
    elif LAY.get(k) != src[k]:
        bad.append("%s = %s in smp_layout.h, its source says 0x%x" % (k, hex(LAY[k]) if k in LAY else None, src[k]))
lit = [x for x in ("0x30d0", "0x3c5", "0x1005", "16384") if re.search(r"(?<![0-9A-Za-z_])%s(?![0-9])" % re.escape(x), CS_S, re.I)]
if lit:
    bad.append("smp_entry.S contains the literal(s) %s" % lit)
for k in ("SMP_SCTLR_EL1_INIT", "SMP_SPSR_EL1H", "SMP_SCTLR_MCI", "SMP_STACK_SIZE"):
    if not re.search(r"\b%s\b" % k, CS_S):
        bad.append("smp_entry.S does not use %s" % k)
rule("R26", not bad, "the four copies equal boot.S (0x%X, 0x%X), mmu.c (0x%X) and link.ld (%d); smp_entry.S uses the macros, no literal"
     % (src.get("SMP_SCTLR_EL1_INIT", 0), src.get("SMP_SPSR_EL1H", 0), src.get("SMP_SCTLR_MCI", 0), src.get("SMP_STACK_SIZE", 0)) if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R27
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    e1 = region(st, "smp_fault_el1", "smp_fault_el1_late")
    l1 = region(st, "smp_fault_el1_late", "smp_core0_fault")
    e2 = region(st, "smp_fault_el2", "smp_fault_el1")
    if e1 is None or l1 is None or e2 is None:
        bad.append("%s: fault regions missing" % tag); continue
    i1 = insns(e1)
    ms = [n for n, e in enumerate(i1) if e[1] == "mrs x7, sctlr_el1"]
    tb = [n for n, e in enumerate(i1) if mnem(e) in ("tbnz", "tbz")]
    if len(ms) != 1 or len(tb) != 1 or tb[0] != ms[0] + 1 or i1[tb[0]][1] != "tbnz x7, #2, smp_fault_el1_late":
        bad.append("%s: smp_fault_el1 lacks one 'mrs x7, sctlr_el1' followed by one 'tbnz x7, #2, smp_fault_el1_late'" % tag)
    for e in i1:
        mo = memop(e)
        if mo and mo[0] == "st" and not (mo[1] == "x1" and mo[2].startswith("#SMP_E_F_")):
            bad.append("%s: early store '%s'" % (tag, e[1]))
    if any("SMP_LATE_OFF" in e[1] for e in i1):
        bad.append("%s: the early path names SMP_LATE_OFF" % tag)
    il = insns(l1)
    if not il or il[0][1] != "add x1, x1, #SMP_LATE_OFF":
        bad.append("%s: smp_fault_el1_late does not begin add x1, x1, #SMP_LATE_OFF" % tag)
    for e in il:
        mo = memop(e)
        if mo and mo[0] == "st" and not (mo[1] == "x1" and mo[2].startswith("#SMP_L_")):
            bad.append("%s: late store '%s'" % (tag, e[1]))
    for e in insns(e2):
        mo = memop(e)
        if mo and mo[0] == "st" and not mo[2].startswith("#SMP_E_F_"):
            bad.append("%s: EL2 handler store '%s'" % (tag, e[1]))
rule("R27", not bad, "smp_fault_el1 selects early/late by one mrs x7, sctlr_el1 + tbnz x7, #2; early stores SMP_E_F_*, late SMP_L_* after +SMP_LATE_OFF; EL2 stores SMP_E_F_*" if not bad else "; ".join(bad[:4]))

# ---------------------------------------------------------------- R28
bad = []
for tag in VAR:
    st = VAR[tag].get("st") or []
    rg = region(st, "smp_core0_fault", "smp_core0_fault_end")
    ii = [e[1] for e in insns(rg or [])]
    first_esr = next((n for n, x in enumerate(ii) if x.startswith("mrs") and x.endswith("esr_el1")), len(ii))
    g = ii[:6]
    ok = len(g) == 6 and g[0] == "adrp x5, g_smp_c0_faulted" and g[1] == "add x5, x5, :lo12:g_smp_c0_faulted"
    if ok:
        m1 = re.fullmatch(r"ldr (x\d+), \[x5\]", g[2])
        ok = bool(m1) and g[3] == "cbnz %s, smp_halt" % m1.group(1) and re.fullmatch(r"mov (x\d+), #1", g[4]) is not None \
            and g[5] == "str %s, [x5]" % re.fullmatch(r"mov (x\d+), #1", g[4]).group(1) and first_esr >= 6
    if not ok:
        bad.append("%s: smp_core0_fault begins %s" % (tag, g))
if len(re.findall(r"(?m)^\s*uint64_t\s+g_smp_c0_faulted\s*;", C)) != 1:
    bad.append("g_smp_c0_faulted is not defined once in smp_rpi4.c")
rule("R28", not bad, "smp_core0_fault begins with the one-shot guard (adrp/add, ldr, cbnz smp_halt, mov #1, str) before reading esr_el1; the flag is defined once" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- R29
# Francesco 2026-10-09 ("guardia: a"): tests/check_pmu_confinement.sh allows smp_layout.h, smp_rpi4.h and smp_rpi4.c
# because they name mdcr_el2 only as a field and an output token. This rule keeps the confinement: in those three
# files no mrs or msr instruction (inline asm text included) may name a PMU register - the guard's own pattern.
bad = []
G29 = read(os.path.join(ROOT, "tests/check_pmu_confinement.sh"))
pm29 = re.findall(r"(?m)^PAT='([^']*)'", G29)
if len(pm29) != 1:
    bad.append("the guard's PAT line not found once")
else:
    rx = re.compile(r"\b(?:mrs|msr)\b[^;\n]*?\b(?:%s)\b" % pm29[0], re.I)
    for f in ("smp_layout.h", "smp_rpi4.h", "smp_rpi4.c"):
        hits = rx.findall(strip_comments(read(os.path.join(SRC, f))))
        if hits:
            bad.append("%s: %d mrs/msr of a PMU register" % (f, len(hits)))
rule("R29", not bad, "no mrs/msr of a PMU register in smp_layout.h, smp_rpi4.h or smp_rpi4.c (the guard's PAT)" if not bad else "; ".join(bad))

shutil.rmtree(tmpd, ignore_errors=True)
fails = sum(1 for r in results if not r)
print("%d rule(s) checked, %d failed" % (len(results), fails))
sys.exit(1 if fails else 0)
PYEOF
