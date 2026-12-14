#!/usr/bin/env bash
# R0536 (SMP Substrate; ADR-0075, RATIFIED 2026-10-10; specs/barrier_instrument.md 5.2) - THE STRUCTURAL CHECK of the barrier instrument.
#
# WHY SOURCE-LEVEL PLUS OBJECT-LEVEL RULES. The invariants J1-J10 (spec 1) are about what the code MAY do: a worker calls nothing, stores only
# into its own acknowledgement cell and its own late record line, waits by an acquiring load, reads its payload only right after the acquire
# from the buffer of the sequence's parity (O8), and acknowledges last by Store-Release; core 0 publishes payload first and sequence last, has
# one SEV in one function nobody may inline or clone, and does no read-modify-write; the hook names no machine object; every difference from
# the base is inside an `#ifdef AMINDS_SMP_BARRIER` block. A host test cannot run the worker on the A72, so these rules read the source
# (comments stripped; the assembly preprocessed, its gas macros expanded) and the OBJECTS: smp_bar.c is compiled -fno-lto exactly so that its
# object holds machine code; the worker is assembly and is read as assembled. Object rules look for mnemonics, base registers and the symbol
# they sit in - never for "this load follows that one" in compiled C the optimiser may reorder (spec 5.2 preamble).
#
# Rules (one [PASS]/[FAIL] line each; an object part that cannot run prints a separate [SKIP] line, never a silent pass; Gate 4 accepts no SKIP):
#   B1 includes                 B2 the worker's instruction set      B3 the worker's stores and their two base registers
#   B4 the waiting disciplines  B5 the acknowledgement is last       B6 core 0's publish order and the one SEV
#   B7 no read-modify-write     B8 PMU confinement                   B9 the hook's two sites in guest.c
#   B10 main.c's three blocks   B11 OFF equivalence by text          B12 the untouched set and the model
#   B13 the option and refusals B14 storage geometry                 B15 ties of constants and text
#   B16 console texts = grammar B17 no protected names               B18 the K-BAR smp_idle (R4/R9/R14 over that variant)
#   B19 where the worker reads its payload: x9 pinned (revision 3) and x8 pinned (R-BAR-X8COPY, Gate 3)
#
# Usage:  bash tests/check_smp_barrier.sh
# Environment:
#   BAR_ROOT            the tree to check (default: the repository this script lives in); the mutation runner points it at a scratch copy
#   BAR_GIT             a git repository holding the base commit, for B11/B12 (default: BAR_ROOT)
#   SMP_BUILD_DIR       a real K-BAR build directory (AMINDS_SMP + AMINDS_SMP_BARRIER): the object rules then read ITS smp_bar.c.obj,
#                       smp_bar_worker.S.obj, smp_entry.S.obj and aminds_rpi4_boot.elf. Without it the cross toolchain compiles the units
#                       itself with the project's flags (B14 then reads an object compiled with -fdata-sections, and its ELF half is SKIPPED).
#   BAR_KSMP_BUILD_DIR  a real K-SMP build directory, for B14's "none of the four in a K-SMP ELF" (SKIPPED, stated, without it)
#   BAR_SKIP_RUN        comma-separated execution parts not to run (the mutation runner, for speed): B8run (the PMU guard), B13fire (the
#                       scratch configures). Each skip is printed.
#   RPI4_TOOLCHAIN_BIN  the Arm toolchain's bin directory
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export BAR_ROOT="${BAR_ROOT:-$(cd "${HERE}/.." && pwd)}"
export BAR_GIT="${BAR_GIT:-${BAR_ROOT}}"
export SMP_BUILD_DIR="${SMP_BUILD_DIR:-}"
export BAR_KSMP_BUILD_DIR="${BAR_KSMP_BUILD_DIR:-}"
export BAR_SKIP_RUN="${BAR_SKIP_RUN:-}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import ast, hashlib, os, re, shutil, subprocess, sys, tempfile
from collections import Counter

ROOT = os.environ["BAR_ROOT"]
GITR = os.environ["BAR_GIT"]
sys.dont_write_bytecode = True                      # R0542 (ADR-0081 D16): the shared pre-R0542 view, without a __pycache__ in tests/
sys.path.insert(0, os.path.join(ROOT, "tests"))
import r0542_frozen_view as _R0542
BDIR = os.environ.get("SMP_BUILD_DIR", "")
KSMP = os.environ.get("BAR_KSMP_BUILD_DIR", "")
SKIPRUN = set(t for t in os.environ.get("BAR_SKIP_RUN", "").split(",") if t)
TCB = os.environ["RPI4_TOOLCHAIN_BIN"]
SRC = os.path.join(ROOT, "src/hal/rpi4")
REL = os.path.join(ROOT, "releases/R0536_Barrier_Instrument")
HOSTD = os.path.join(REL, "tests/host")
ROM = os.environ.get("AMINDS_KICKSTART_ROM", "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom")
GCC = os.path.join(TCB, "aarch64-none-elf-gcc")
OBJDUMP = os.path.join(TCB, "aarch64-none-elf-objdump")
READELF = os.path.join(TCB, "aarch64-none-elf-readelf")
NM = os.path.join(TCB, "aarch64-none-elf-nm")
HAVE_CROSS = all(os.path.exists(p) for p in (GCC, OBJDUMP, READELF, NM))
CC = os.environ.get("CC", "cc")
NEWF = ["smp_bar.h", "smp_bar_worker.S", "smp_bar.c"]
EDITED = ["src/hal/rpi4/smp_entry.S", "src/hal/rpi4/smp_rpi4.c", "src/hal/rpi4/smp_rpi4.h", "src/hal/rpi4/am_pmu_rpi4.c",
          "src/hal/rpi4/am_pmu_rpi4.h", "src/hal/rpi4/guest.c", "src/hal/rpi4/main.c", "src/hal/rpi4/CMakeLists.txt"]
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


def strip_comments(s):
    """Remove /* */ and // comments, leaving string literals intact (C and the .S files, which use /* */ only). R0535's helper."""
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
    """Top-level C function bodies: {name: body} by brace matching at depth 0 (R0534's helper, R0535's attribute fix)."""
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
                if sig.endswith(")") and "=" not in sig:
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


def block_after(text, pos):
    """The text inside the brace block that opens at the first '{' at or after pos (brace counted, strings skipped)."""
    i = text.find("{", pos)
    if i < 0:
        return None, -1, -1
    d, j = 0, i
    while j < len(text):
        c = text[j]
        if c == '"':
            k = j + 1
            while k < len(text) and text[k] != '"':
                k += 2 if text[k] == "\\" else 1
            j = k + 1; continue
        if c == "{":
            d += 1
        elif c == "}":
            d -= 1
            if d == 0:
                return text[i + 1:j], i + 1, j
        j += 1
    return None, -1, -1


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def cond_stack(text, pos):
    """The preprocessor conditionals open at offset pos, outermost first (each the directive line, '#else of' prefixed in an else branch)."""
    st = []
    for l in text[:pos].split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if not m:
            continue
        kw = m.group(1)
        if kw in ("if", "ifdef", "ifndef"):
            st.append(norm("#" + kw + m.group(2)))
        elif kw in ("else", "elif") and st:
            st[-1] = "#else of " + st[-1].replace("#else of ", "")
        elif kw == "endif" and st:
            st.pop()
    return st


BARIF = "#ifdef AMINDS_SMP_BARRIER"


def gated_blocks(text):
    """[(start_offset, end_offset, depth)] of every '#ifdef AMINDS_SMP_BARRIER' ... matching '#endif' (offsets of the two directive lines)."""
    res, st, off = [], [], 0
    for l in text.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|endif)\b(.*)$", l)
        if m:
            kw = m.group(1)
            if kw in ("if", "ifdef", "ifndef"):
                st.append((off, norm("#" + kw + m.group(2)) == BARIF, len(st)))
            elif st:
                s0, isbar, dep = st.pop()
                if isbar:
                    res.append((s0, off + len(l), dep))
        off += len(l) + 1
    return res


def strip_gated(raw):
    """Delete every '#ifdef AMINDS_SMP_BARRIER' block, keeping its '#else' branch (without the directives) - B11 (b)."""
    out, st = [], []
    for line in raw.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", line)
        skip_now = any(b and not e for b, e in st)
        if m:
            kw = m.group(1)
            if kw in ("if", "ifdef", "ifndef"):
                isbar = kw == "ifdef" and m.group(2).split()[:1] == ["AMINDS_SMP_BARRIER"]
                st.append([isbar, False])
                if not (isbar or skip_now):
                    out.append(line)
                continue
            if kw in ("else", "elif"):
                if st and st[-1][0]:
                    st[-1][1] = True
                    continue
                if not skip_now:
                    out.append(line)
                continue
            if kw == "endif":
                top = st.pop() if st else [False, False]
                if top[0]:
                    continue
                if not any(b and not e for b, e in st):
                    out.append(line)
                continue
        if not skip_now:
            out.append(line)
    return "\n".join(out)


def unflip(rel):
    """R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"; specs/smp_flip.md 5.4): <rel> as it was before the flip - the file with R0539's PINNED declared hunks
    reverse-applied (releases/R0539_SMP_Flip/tests/host/declared/; the pin is R0539's own T-DECL). A path; the file itself when it has no
    declared hunk; None when the hunks do not reverse-apply (the file was edited outside them). The rules that call it were written
    against the pre-flip files and are unchanged except where marked R0539."""
    # [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16: the file is first taken in its PRE-R0542 VIEW
    # (tests/r0542_frozen_view.py - the AM_CORES* conditionals resolved OFF, R0542's comment annotations deleted, or R0542's pinned declared
    # patch reverse-applied), so B11's and B12's pins hold with the option OFF ("the pin holds with the option OFF; with it ON the file's diff
    # is exactly that branch", SPEC 3.4); None when that view cannot be made.]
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


def git_show(path):
    r = subprocess.run(["git", "-C", GITR, "show", "%s:%s" % (BASE, path)], capture_output=True)
    return r.stdout if r.returncode == 0 else None


def layout_values(path, prefix):
    vals = {}
    for m in re.finditer(r"(?m)^\s*#\s*define\s+(%s\w+)\s+(0[xX][0-9a-fA-F]+|\d+)u?\b" % prefix, strip_comments(read(path))):
        vals[m.group(1)] = int(m.group(2), 0)
    return vals


LAY = layout_values(os.path.join(SRC, "smp_layout.h"), "SMP_")
BV = layout_values(os.path.join(SRC, "smp_bar.h"), "BAR_")
BASE = read(os.path.join(HOSTD, "base_commit.txt")).strip()

# ---------------------------------------------------------------- assembly: preprocessed (symbolic and numeric), gas macros expanded


def cpp_asm(fname, defs, symbolic, blank=("smp_layout.h",)):
    if symbolic:
        d = tempfile.mkdtemp(prefix="r0536_cpp.")
        try:
            shutil.copy(os.path.join(SRC, fname), d)
            for b in blank:
                open(os.path.join(d, b), "w").close()
            r = run([CC, "-E", "-P", "-x", "assembler-with-cpp"] + defs + [os.path.join(d, fname)])
        finally:
            shutil.rmtree(d, ignore_errors=True)
    else:
        r = run([CC, "-E", "-P", "-x", "assembler-with-cpp", "-I", SRC] + defs + [os.path.join(SRC, fname)])
    return r.stdout if r.returncode == 0 else None


def gas_expand(text):
    """Expand the file's own .macro/.endm into ('label', name) | ('ins', 'mnemonic operands') | ('dir', ...) entries (R0535's helper)."""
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
            for bl in mbody:
                for p, a in zip(params, args):
                    bl = bl.replace("\\" + p, a)
                emit(bl, depth + 1)
            return
        if name.startswith("."):
            out.append(("dir", re.sub(r"\s+", " ", l)))
            return
        ops_ = re.sub(r"\s+", " ", tok[1]).strip() if len(tok) > 1 else ""
        ops_ = re.sub(r"\s*,\s*", ", ", ops_)
        out.append(("ins", (name.lower() + " " + ops_).strip()))

    for l in body:
        if l.startswith("#"):
            continue
        emit(l)
    return out


def mnem(e):
    return e[1].split(" ", 1)[0]


def ops(e):
    return e[1].split(" ", 1)[1] if " " in e[1] else ""


def lab_idx(st, name):
    for i, e in enumerate(st):
        if e == ("label", name):
            return i
    return -1


def insns(seq):
    return [e for e in seq if e[0] == "ins"]


def memop_txt(mn, opstr):
    """(kind, base, offset_text) of a load/store; kind 'st'|'ld'|None (any mnemonic beginning ld/st is a memory access)."""
    if not (mn.startswith("ld") or mn.startswith("st")):
        return None
    mm = re.search(r"\[(\w+)(?:,\s*([^\]]*))?\]", opstr)
    if not mm:
        return None
    return ("st" if mn.startswith("st") else "ld", mm.group(1), (mm.group(2) or "").strip())


# ---------------------------------------------------------------- objects (real build, or compiled here)
tmpd = tempfile.mkdtemp(prefix="r0536_obj.")
OBJ = {"c": None, "w": None, "e": None, "geo": None}
ELF = None
OBJ_WHY = ""
OBJ_FAIL = {}          # unit -> compile error text (a FAIL of the rules that need it, never a SKIP)
CFLAGS = [GCC, "-c", "-O3", "-mcpu=cortex-a72", "-fno-lto", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only", "-std=gnu17",
          "-I", SRC, "-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1"]
AFLAGS = [GCC, "-c", "-mcpu=cortex-a72", "-mgeneral-regs-only", "-x", "assembler-with-cpp", "-I", SRC, "-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1"]


def compile_here():
    for key, cmd in (("c", CFLAGS + ["-o", os.path.join(tmpd, "smp_bar.c.obj"), os.path.join(SRC, "smp_bar.c")]),
                     ("w", AFLAGS + ["-o", os.path.join(tmpd, "smp_bar_worker.S.obj"), os.path.join(SRC, "smp_bar_worker.S")]),
                     ("e", AFLAGS + ["-o", os.path.join(tmpd, "smp_entry.S.obj"), os.path.join(SRC, "smp_entry.S")])):
        r = run(cmd)
        if r.returncode == 0:
            OBJ[key] = cmd[cmd.index("-o") + 1]
        else:
            OBJ_FAIL[key] = r.stderr.strip()[:300]


if BDIR:
    d = os.path.join(BDIR, "CMakeFiles/aminds_rpi4_boot.dir")
    paths = {"c": os.path.join(d, "smp_bar.c.obj"), "w": os.path.join(d, "smp_bar_worker.S.obj"), "e": os.path.join(d, "smp_entry.S.obj")}
    ELF = os.path.join(BDIR, "aminds_rpi4_boot.elf")
    missing = [p for p in list(paths.values()) + [ELF] if not os.path.exists(p)]
    if missing or not HAVE_CROSS:
        OBJ_WHY = "SMP_BUILD_DIR=%s lacks %s or there is no cross toolchain" % (BDIR, missing)
        ELF = None
    else:
        OBJ.update(paths)
    OBJ_SRC = "the real K-BAR build %s" % BDIR
elif HAVE_CROSS:
    compile_here()
    OBJ_SRC = "objects compiled here with the project's flags (no SMP_BUILD_DIR: no linked ELF)"
else:
    OBJ_WHY = "no cross toolchain at %s" % TCB
    OBJ_SRC = "none"
if HAVE_CROSS and not OBJ_WHY:   # B14's object half: each storage symbol in its own section, so the section alignment is the symbol's
    g = os.path.join(tmpd, "smp_bar.geo.obj")
    r = run(CFLAGS + ["-fdata-sections", "-o", g, os.path.join(SRC, "smp_bar.c")])
    if r.returncode == 0:
        OBJ["geo"] = g
    else:
        OBJ_FAIL["geo"] = r.stderr.strip()[:300]
print("=== R0536 barrier instrument: structural check (%s) ===" % ROOT)
print("  object source: %s" % (OBJ_SRC if not OBJ_WHY else OBJ_WHY))


def disasm(path):
    """[(addr, mnemonic, operands, symbol, [(reloc_type, reloc_sym)])] from objdump -dr; operands normalised to 'a, b, [c, #d]'."""
    out = run([OBJDUMP, "-dr", path]).stdout
    res, sym = [], None
    for l in out.splitlines():
        m = re.match(r"^[0-9a-f]+ <([^>]+)>:$", l)
        if m:
            sym = m.group(1); continue
        m = re.match(r"^\s+([0-9a-f]+):\s+(R_AARCH64_\w+)\s+(\S+)", l)
        if m and res:
            res[-1][4].append((m.group(2), m.group(3))); continue
        m = re.match(r"^\s*([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$", l)
        if m:
            o = m.group(3).split("//")[0].strip()
            o = re.sub(r"\s*,\s*", ", ", o)
            res.append([int(m.group(1), 16), m.group(2), o, sym, []])
    return res


def labels_of(path):
    """{symbol: address} for every symbol objdump prints a header for (functions and local labels of the assembly)."""
    out = run([OBJDUMP, "-dr", path]).stdout
    return {m.group(2): int(m.group(1), 16) for m in re.finditer(r"(?m)^([0-9a-f]+) <([^>]+)>:$", out)}


def txt(i):
    return (i[1] + " " + i[2]).strip()


def regs(opstr):
    """Registers named in an operand string, w normalised to x."""
    return ["x" + r for r in re.findall(r"(?<![\w.])[xw](\d+)\b", re.sub(r"<[^>]*>", "", opstr))]


NODEST = {"cmp", "cmn", "tst", "ccmp", "ccmn", "b", "bl", "blr", "br", "ret", "cbz", "cbnz", "tbz", "tbnz", "nop", "isb", "dmb", "dsb",
          "wfe", "wfi", "sev", "sevl", "msr", "prfm", "hint", "yield", "eret", "svc", "hvc", "smc"}


def written(mn, opstr):
    """Registers an instruction writes: first operand of data processing and loads (both of a pair), status of a store-exclusive, a writeback base."""
    rr = regs(opstr.split("[")[0]) if "[" in opstr else regs(opstr)
    w = []
    if mn in NODEST or mn.startswith("b."):
        return w
    if mn.startswith("st"):
        if mn in ("stxr", "stlxr", "stxp", "stlxp", "stxrb", "stxrh", "stlxrb", "stlxrh") and rr:
            w.append(rr[0])
    elif mn.startswith("ld"):
        if rr:
            w.append(rr[0])
        if mn in ("ldp", "ldnp", "ldpsw", "ldxp", "ldaxp") and len(rr) > 1:
            w.append(rr[1])
    elif rr:
        w.append(rr[0])
    m = re.search(r"\[(\w+)[^\]]*\]\s*(!|,\s*#)", opstr)
    if m and (mn.startswith("ld") or mn.startswith("st")):
        w.append("x" + m.group(1)[1:] if m.group(1)[0] in "xw" else m.group(1))
    return w


W = disasm(OBJ["w"]) if OBJ["w"] else []
WL = labels_of(OBJ["w"]) if OBJ["w"] else {}
CO = disasm(OBJ["c"]) if OBJ["c"] else []


def need(rname, key):
    """True if the object `key` exists; otherwise prints a FAIL (it does not compile) or a SKIP (no toolchain) and returns False."""
    if OBJ.get(key):
        return True
    if key in OBJ_FAIL:
        return False
    skip(rname + " (object)", OBJ_WHY or "no object")
    return False


def objfail(key):
    return ["%s does not compile/assemble with the project's flags: %s" % ({"c": "smp_bar.c", "w": "smp_bar_worker.S", "e": "smp_entry.S",
            "geo": "smp_bar.c (-fdata-sections)"}[key], OBJ_FAIL[key])] if key in OBJ_FAIL else []


SB_C_RAW = read(os.path.join(SRC, "smp_bar.c"))
SB_C = strip_comments(SB_C_RAW)
SB_CF = functions(SB_C)
SB_H = strip_comments(read(os.path.join(SRC, "smp_bar.h")))
SB_S = strip_comments(read(os.path.join(SRC, "smp_bar_worker.S")))
GUEST = strip_comments(read(os.path.join(SRC, "guest.c")))
MAIN = strip_comments(read(os.path.join(SRC, "main.c")))
# [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16, D10.5: B8 reads
# am_pmu_rpi4.c and .h in their PRE-R0542 VIEW (tests/r0542_frozen_view.py's off_view, the AM_CORES* conditionals resolved OFF). R0542
# Part B's K image needs core 0's field-end read, the same function under AM_CORES_SWITCH (SPEC 6.4: "cy = am_pmu_rpi4_cycles_sync()"),
# defined a second time beside the worker pair; the two options are refused together (ADR-0081 D6.2 (2)), so an image has one. With the
# option OFF the pin holds exactly as written: defined once, alone under #ifdef AMINDS_SMP_BARRIER.]
PMU_C = strip_comments(_R0542.off_view(read(os.path.join(SRC, "am_pmu_rpi4.c"))))
PMU_H = strip_comments(_R0542.off_view(read(os.path.join(SRC, "am_pmu_rpi4.h"))))
CM = read(os.path.join(SRC, "CMakeLists.txt"))
CMC = re.sub(r"(?m)#.*$", "", CM)
inc = lambda t: [m.group(1) for m in re.finditer(r'#\s*include\s*[<"]([^>"]+)[>"]', t)]

# ---------------------------------------------------------------- B1
bad = []
want_c = ["am_pmu_rpi4.h", "smp_bar.h", "smp_layout.h", "smp_rpi4.h", "stddef.h", "stdint.h", "uart0.h"]
if sorted(inc(SB_C)) != want_c:
    bad.append("smp_bar.c includes %s" % inc(SB_C))
k = SB_H.find("#ifndef __ASSEMBLER__")
if k < 0:
    bad.append("smp_bar.h has no '#ifndef __ASSEMBLER__' part")
else:
    if inc(SB_H[:k]) != ["smp_layout.h"]:
        bad.append("smp_bar.h includes %s before its C part" % inc(SB_H[:k]))
    if sorted(inc(SB_H[k:])) != ["stddef.h", "stdint.h"]:
        bad.append("smp_bar.h's C part includes %s" % inc(SB_H[k:]))
if sorted(inc(SB_S)) != ["smp_bar.h", "smp_layout.h"]:
    bad.append("smp_bar_worker.S includes %s" % inc(SB_S))
for f, t in (("smp_bar.c", SB_C), ("smp_bar.h", SB_H), ("smp_bar_worker.S", SB_S)):
    if "aminds/" in t:
        bad.append("'aminds/' occurs in %s" % f)
rule("B1", not bad, "smp_bar.c includes exactly <stdint.h> <stddef.h> \"uart0.h\" \"smp_layout.h\" \"smp_rpi4.h\" \"am_pmu_rpi4.h\" \"smp_bar.h\"; "
     "smp_bar.h smp_layout.h, then <stdint.h> <stddef.h> under #ifndef __ASSEMBLER__; the worker smp_layout.h and smp_bar.h; no aminds/ header" if not bad else "; ".join(bad))

# ---------------------------------------------------------------- B2
bad = objfail("w")
FORB_W = re.compile(r"^(bl|blr|ret|br|svc|hvc|smc|eret|sev|sevl|dc|ic|tlbi|msr|stxr\w*|stlxr\w*|stxp|stlxp|ldxr\w*|ldxp|ldaxp|ldadd\w*|ldclr\w*|"
                    r"ldeor\w*|ldset\w*|ldsmax\w*|ldsmin\w*|ldumax\w*|ldumin\w*|stadd\w*|stclr\w*|steor\w*|stset\w*|cas\w*|swp\w*)$")
if need("B2", "w"):
    for i in W:
        if FORB_W.match(i[1]):
            bad.append("'%s' at 0x%x" % (txt(i), i[0]))
        if i[1] == "mrs" and not i[2].endswith(", cntpct_el0"):
            bad.append("'%s' (mrs only of cntpct_el0)" % txt(i))
rule("B2", not bad, "smp_bar_worker.S.obj: %d instructions; no call, return, svc/hvc/smc, sev/sevl, cache or TLB maintenance, exclusive store or "
     "atomic; mrs only of cntpct_el0; no msr" % len(W) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B3
bad = objfail("w")
if need("B3", "w") and W:
    for i in W:
        mo = memop_txt(i[1], i[2])
        if mo and mo[0] == "st" and mo[1] not in ("x10", "x26"):
            bad.append("'%s' stores through %s" % (txt(i), mo[1]))
        if i[1].startswith("stlr") and (not mo or mo[1] != "x10"):
            bad.append("'%s' is a Store-Release not through x10" % txt(i))
    w10 = [i for i in W if "x10" in written(i[1], i[2])]
    w26 = [i for i in W if "x26" in written(i[1], i[2])]
    pro = W[3:6]
    want = [("adrp", "x10", "g_bar_ack"), ("add", "x10, x10, #0x0", "g_bar_ack"), ("add", "x10, x10, x22, lsl #%d" % BV["BAR_CELL_SHIFT"], None)]
    okpro = len(pro) == 3 and all(p[3] == "smp_bar_worker" for p in pro) and pro[0][1] == "adrp" and pro[0][2].startswith("x10,") and \
        ("R_AARCH64_ADR_PREL_PG_HI21", "g_bar_ack") in pro[0][4] and pro[1][1] == "add" and pro[1][2] == "x10, x10, #0x0" and \
        ("R_AARCH64_ADD_ABS_LO12_NC", "g_bar_ack") in pro[1][4] and pro[2][1] == "add" and pro[2][2] == want[2][1]
    if [i[0] for i in w10] != [p[0] for p in pro] or not okpro:
        bad.append("x10 is written by %s (want exactly the prologue's adrp/add :lo12:g_bar_ack/add x22, lsl #%d)" %
                   ([txt(i) for i in w10], BV["BAR_CELL_SHIFT"]))
    if w26:
        bad.append("x26 is written by %s (want none)" % [txt(i) for i in w26])
    nst = sum(1 for i in W if (memop_txt(i[1], i[2]) or ("",))[0] == "st")
rule("B3", not bad, "every store has base x10 (its acknowledgement cell) or x26 (its late record line), every stlr x10; x10 written only by the "
     "prologue's three instructions, x26 never%s" % ("" if not W else " (%d stores)" % nst) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B4
bad = objfail("w")
if need("B4", "w") and W:
    T = [txt(i) for i in W]
    addr = [i[0] for i in W]
    wakes = LAY.get("SMP_L_WAKES", -1)
    lx = [n for n, t in enumerate(T) if W[n][1] == "ldaxr"]
    if len(lx) != 1:
        bad.append("%d ldaxr (want 1)" % len(lx))
    else:
        n = lx[0]
        if not (n + 3 < len(T) and W[n + 1][1] == "cmp" and W[n + 2][1] == "b.ne" and T[n + 3] == "wfe"):
            bad.append("the ldaxr is not followed by cmp, b.ne, wfe")
    wf = [n for n, t in enumerate(T) if t == "wfe"]
    if len(wf) != 2:
        bad.append("%d wfe (want 2)" % len(wf))
    for n in wf:
        seq = T[n + 1:n + 4]
        if seq != ["ldr x0, [x26, #%d]" % wakes, "add x0, x0, #0x1", "str x0, [x26, #%d]" % wakes] or n + 4 >= len(W) or W[n + 4][1] != "b" \
                or n < 3 or not W[n + 4][2].startswith("%x " % W[n - 3][0]):
            bad.append("the wfe at 0x%x is not followed by the wake count and a branch back to its load" % W[n][0])
    if sum(1 for i in W if i[1] == "ldar") != 2:
        bad.append("%d ldar (want 2)" % sum(1 for i in W if i[1] == "ldar"))
    if sum(1 for t in T if t == "dmb ish") != 2:
        bad.append("%d 'dmb ish' (want 2)" % sum(1 for t in T if t == "dmb ish"))
    got = WL.get("bw_got")
    if got is None:
        bad.append("no bw_got label")
    else:
        gi = addr.index(got) if got in addr else -1
        if gi <= 0 or W[gi - 1][1] != "b":
            bad.append("bw_got can be entered by falling through")
        tob = [n for n, i in enumerate(W) if (i[1] == "b" or i[1].startswith("b.")) and i[2].startswith("%x <bw_got>" % got)]
        if len(tob) != 4:
            bad.append("%d branches to bw_got (want 4, one per discipline)" % len(tob))
        ACQ = ("ldaxr x1, [x9]", "ldar x1, [x9]")
        for n in tob:
            if W[n][1] == "b.ne":
                if not (n >= 2 and T[n - 1] == "cmp x1, x27" and T[n - 2] in ACQ):
                    bad.append("the branch to bw_got at 0x%x does not follow 'cmp x1, x27' after an acquiring load" % W[n][0])
            elif W[n][1] == "b":
                j, dm = n - 1, False
                if T[j] == "dmb ish":
                    dm, j = True, j - 1
                ok = j >= 2 and W[j][1] == "b.eq" and T[j - 1] == "cmp x1, x27" and W[j][2].startswith("%x " % W[j - 2][0]) and \
                    (T[j - 2] in ACQ or (T[j - 2] == "ldr x1, [x9]" and dm))
                if not ok:
                    bad.append("the branch to bw_got at 0x%x is not reached from an acquiring load (or ldr then dmb ish)" % W[n][0])
            else:
                bad.append("'%s' branches to bw_got" % T[n])
rule("B4", not bad, "one ldaxr (cmp, b.ne, wfe); two wfe each followed by the wake count and a branch back; two ldar; two dmb ish; the four "
     "branches to bw_got follow 'cmp x1, x27' after ldaxr/ldar, or ldr with dmb ish on the taken path" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B5
bad = objfail("w")
if need("B5", "w") and W:
    T = [txt(i) for i in W]
    a_ack, a_dmb, a_loop = WL.get("bw_ack"), WL.get("bw_ack_dmb"), WL.get("bw_loop")
    if None in (a_ack, a_dmb, a_loop):
        bad.append("labels bw_ack/bw_ack_dmb/bw_loop missing")
    else:
        R = [(n, i) for n, i in enumerate(W) if i[0] >= a_ack]
        sts = [(n, i) for n, i in R if (memop_txt(i[1], i[2]) or ("",))[0] == "st"]
        fin = [(n, i) for n, i in sts if i[2] == "x0, [x10]"]
        rel = [(n, i) for n, i in fin if i[1] == "stlr"]
        pln = [(n, i) for n, i in fin if i[1] == "str"]
        isloop = lambda n: n + 1 < len(W) and W[n + 1][1] == "b" and W[n + 1][2].startswith("%x <bw_loop>" % a_loop)
        if len(fin) != 2 or len(rel) != 1 or len(pln) != 1:
            bad.append("the packed word's stores are %s (want one 'stlr x0, [x10]' and one 'str x0, [x10]')" % [T[n] for n, _ in fin])
        else:
            ns, nd = rel[0][0], pln[0][0]
            if not isloop(ns):
                bad.append("'stlr x0, [x10]' is not followed by 'b bw_loop'")
            if not (isloop(nd) and T[nd - 1] == "dmb ish" and W[nd - 1][0] == a_dmb):
                bad.append("'str x0, [x10]' is not 'bw_ack_dmb: dmb ish; str; b bw_loop'")
            br = [n for n, i in R if i[1] == "b.eq" and i[2].startswith("%x <bw_ack_dmb>" % a_dmb)]
            if len(br) != 1 or br[0] > ns:
                bad.append("no single 'b.eq bw_ack_dmb' before the stlr")
            for n, i in sts:
                if (n, i) in fin:
                    continue
                if not br or n > br[0]:
                    bad.append("'%s' at 0x%x is not before the discipline branch (it does not precede the packed word on both paths)" % (T[n], i[0]))
rule("B5", not bad, "in bw_ack the packed word is 'stlr x0, [x10]' or 'dmb ish; str x0, [x10]', each followed by 'b bw_loop'; every other store "
     "precedes the branch between them" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B6
bad = []
pb = SB_CF.get("bar_publish")
if pb is None:
    bad.append("no bar_publish")
else:
    P = norm(pb)
    if "const uintptr_t pb = c + BAR_C_PAY + ((uintptr_t)(seq & 1u) << BAR_C_PAY_SH);" not in P:
        bad.append("pb is not c + BAR_C_PAY + ((uintptr_t)(seq & 1u) << BAR_C_PAY_SH)")
    k_if = P.find("if (mode == BAR_MODE_DMB)")
    pos = [P.find(s) for s in ("bar_str(pb + BAR_P_CMD, cmd);", "bar_str(pb + BAR_P_A0, a0);", "bar_str(pb + BAR_P_TPUB, bar_cnt());")]
    if min(pos) < 0 or k_if < 0 or max(pos) > k_if:
        bad.append("the three payload stores (pb + BAR_P_CMD/A0/TPUB) do not all precede the discipline's sequence store")
    if k_if >= 0:
        b1, s1, e1 = block_after(P, k_if)
        rest = P[e1 + 1:].strip() if b1 is not None else ""
        m2 = re.match(r"else if \(mode == BAR_MODE_SEV\)", rest)
        b2, s2, e2 = block_after(rest, 0) if m2 else (None, 0, 0)
        rest2 = rest[e2 + 1:].strip() if b2 is not None else ""
        b3, s3, e3 = block_after(rest2, 0) if rest2.startswith("else") else (None, 0, 0)
        if b1 is None or norm(b1) != "bar_dmb_ish(); bar_str(c + BAR_C_SEQ, seq);":
            bad.append("the DMB branch is %r, not 'bar_dmb_ish(); bar_str(c + BAR_C_SEQ, seq);'" % (b1 and norm(b1)))
        if b2 is None or norm(b2) != "bar_sev_publish(c, seq);":
            bad.append("the SEV branch is %r, not 'bar_sev_publish(c, seq);'" % (b2 and norm(b2)))
        if b3 is None or norm(b3) != "bar_stlr(c + BAR_C_SEQ, seq);" or rest2[e3 + 1:].strip():
            bad.append("the default branch is %r, not 'bar_stlr(c + BAR_C_SEQ, seq);'" % (b3 and norm(b3)))
    stores = re.findall(r"\b(bar_str|bar_stlr|bar_sev_publish)\s*\(", P)
    if Counter(stores) != Counter({"bar_str": 4, "bar_stlr": 1, "bar_sev_publish": 1}):
        bad.append("bar_publish's store calls are %s" % dict(Counter(stores)))
if not re.search(r"static\s+__attribute__\s*\(\(\s*noinline\s*,\s*noclone\s*\)\)\s+void\s+bar_sev_publish\s*\(", SB_C):
    bad.append("bar_sev_publish is not declared static __attribute__((noinline, noclone)) void")
sp = SB_CF.get("bar_sev_publish")
if sp is None or norm(sp) != "bar_stlr(ctl + BAR_C_SEQ, seq); bar_dsb_ish(); bar_sev_insn();":
    bad.append("bar_sev_publish's body is %r" % (sp and norm(sp)))
if len(re.findall(r"\bbar_sev_insn\s*\(\s*\)\s*;", SB_C)) != 1:
    bad.append("bar_sev_insn() is called %d times (want once, in bar_sev_publish)" % len(re.findall(r"\bbar_sev_insn\s*\(\s*\)\s*;", SB_C)))
objmsg = ""
bad += objfail("c")
if need("B6", "c"):
    sev = [i for i in CO if i[1] == "sev"]
    syms = sorted(set(i[3] for i in CO if i[3] and i[3].startswith("bar_sev_publish")))
    if len(sev) != 1 or sev[0][3] != "bar_sev_publish":
        bad.append("object: sev in %s (want exactly one, in bar_sev_publish)" % [i[3] for i in sev])
    else:
        fn = [i for i in CO if i[3] == "bar_sev_publish"]
        k_ = fn.index(sev[0])
        kd = [n for n in range(k_) if txt(fn[n]) == "dsb ish"]
        ks = [n for n in range(kd[-1]) if fn[n][1] == "stlr"] if kd else []
        if not kd or not ks:
            bad.append("object: in bar_sev_publish the sev is not preceded by stlr then dsb ish")
    if syms != ["bar_sev_publish"]:
        bad.append("object: bar_sev_publish symbols %s (want exactly one, no clone)" % syms)
    objmsg = "; object: one sev, in bar_sev_publish, after stlr and dsb ish; one bar_sev_publish symbol"
rule("B6", not bad, "bar_publish stores CMD, A0, TPUB into buffer seq mod 2 before the sequence (STLR; DMB ISH + STR; bar_sev_publish); "
     "bar_sev_publish is noinline, noclone: STLR, DSB ISH, SEV" + objmsg if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B7
bad = objfail("c")
FORB_C = re.compile(r"^(ldxr\w*|ldaxr\w*|ldxp|ldaxp|stxr\w*|stlxr\w*|stxp|stlxp|ldadd\w*|ldclr\w*|ldeor\w*|ldset\w*|cas\w*|swp\w*)$")
if need("B7", "c"):
    for i in CO:
        if FORB_C.match(i[1]):
            bad.append("object: '%s' in %s" % (txt(i), i[3]))
    und = sorted(l.split()[-1] for l in run([NM, "-u", OBJ["c"]]).stdout.splitlines() if l.strip())
    if und != ["am_pmu_rpi4_cycles_sync", "smp_rpi4_usable_mask", "uart0_puts", "uart0_tx_flush"]:
        bad.append("object: undefined symbols %s" % und)
rule("B7", not bad, "smp_bar.c.obj: no exclusive or atomic instruction; undefined symbols exactly am_pmu_rpi4_cycles_sync, smp_rpi4_usable_mask, "
     "uart0_puts, uart0_tx_flush (no __aarch64_* outline atomic)" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B8
bad = []
G8 = read(os.path.join(ROOT, "tests/check_pmu_confinement.sh"))
pat = re.findall(r"(?m)^PAT='([^']*)'", G8)
if len(pat) != 1:
    bad.append("the guard's PAT line not found once")
else:
    rx = re.compile(pat[0], re.I)
    for f in NEWF:
        t = re.sub(r"/\*.*?\*/", "", re.sub(r"//.*", "", read(os.path.join(SRC, f))), flags=re.S)   # the guard's own stripping
        if rx.search(t):
            bad.append("%s names a PMU register (%s)" % (f, rx.search(t).group(0)))
m = re.search(r"uint64_t\s+am_pmu_rpi4_cycles_sync\s*\(\s*void\s*\)\s*\{", PMU_C)
if not m or len(re.findall(r"\bam_pmu_rpi4_cycles_sync\s*\(", PMU_C)) != 1:
    bad.append("am_pmu_rpi4_cycles_sync is not defined once in am_pmu_rpi4.c")
else:
    cs = cond_stack(PMU_C, m.start())
    if cs != [BARIF]:
        bad.append("am_pmu_rpi4_cycles_sync is defined under %s, not alone under #ifdef AMINDS_SMP_BARRIER" % cs)
    body, _, _ = block_after(PMU_C, m.end() - 1)
    am = re.findall(r'__asm__\s+volatile\s*\(\s*"([^"]*)"', body or "")
    seq = [x.strip() for x in am[0].replace("\\t", "").split("\\n")] if len(am) == 1 else []
    if seq != ["isb", "mrs %0, pmccntr_el0", "isb"]:
        bad.append("its asm is %s, not isb; mrs %%0, pmccntr_el0; isb in one statement" % seq)
mh = re.search(r"uint64_t\s+am_pmu_rpi4_cycles_sync\s*\(\s*void\s*\)\s*;", PMU_H)
if not mh or cond_stack(PMU_H, mh.start())[-1:] != [BARIF]:
    bad.append("am_pmu_rpi4_cycles_sync is not declared in am_pmu_rpi4.h under #ifdef AMINDS_SMP_BARRIER")
runmsg = ""
if "B8run" in SKIPRUN:
    skip("B8 (run)", "BAR_SKIP_RUN=B8run (the mutation runner)")
else:
    r = run(["bash", os.path.join(ROOT, "tests/check_pmu_confinement.sh")])
    if r.returncode != 0:
        bad.append("tests/check_pmu_confinement.sh fails: " + " | ".join(l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l))
    else:
        runmsg = "; the guard passes, its allow-list unchanged"
rule("B8", not bad, "the three new files name no register of the guard's PAT; am_pmu_rpi4_cycles_sync is defined and declared only under "
     "#ifdef AMINDS_SMP_BARRIER, its asm isb; mrs pmccntr_el0; isb" + runmsg if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B9
bad = []
GF = functions(GUEST)
ks = GF.get("guest_run_kickstart")
calls = [m.start() for m in re.finditer(r"\bsmp_bar_boundary\s*\(", GUEST)]
if len(calls) != 1:
    bad.append("smp_bar_boundary( occurs %d times in guest.c (want 1)" % len(calls))
elif ks is None:
    bad.append("no guest_run_kickstart")
else:
    kb = GUEST.find(ks)
    c0 = calls[0]
    if not (kb <= c0 < kb + len(ks)):
        bad.append("the hook is not inside guest_run_kickstart")
    if not re.match(r"smp_bar_boundary\(\s*watch\.serial\s*,\s*\(b & AM_LINE_WATCH_FIELD\)\s*!=\s*0u\s*\)\s*;", GUEST[c0:]):
        bad.append("the hook's arguments are not exactly 'watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u': %r" % GUEST[c0:c0 + 80])
    if cond_stack(GUEST, c0)[-1:] != [BARIF]:
        bad.append("the hook is not directly under #ifdef AMINDS_SMP_BARRIER (%s)" % cond_stack(GUEST, c0))
    lw = [m.start() for m in re.finditer(r"if\s*\(\s*b\s*&\s*AM_LINE_WATCH_LINE\s*\)", ks)]
    blk = block_after(ks, lw[0]) if len(lw) == 1 else (None, -1, -1)
    if blk[0] is None:
        bad.append("no single 'if (b & AM_LINE_WATCH_LINE)' block in guest_run_kickstart")
    else:
        bt, bs, be = blk
        cc = c0 - kb
        if not (bs <= cc < be):
            bad.append("the hook is not inside the AM_LINE_WATCH_LINE block")
        else:
            pp = bt.find("am_pmu_rpi4_poll();")
            bh = bt.find("#ifdef AMINDS_BOARD_HASH")
            if pp < 0 or bh < 0 or not (pp < cc - bs < bh):
                bad.append("the hook is not after am_pmu_rpi4_poll(); and before the AMINDS_BOARD_HASH block")
pa = [m.start() for m in re.finditer(r"\bsmp_bar_part_a\s*\(\s*pmu_ok\s*\)\s*;", GUEST)]
if len(re.findall(r"\bsmp_bar_part_a\s*\(", GUEST)) != 1 or len(pa) != 1:
    bad.append("smp_bar_part_a(pmu_ok); is not called exactly once")
elif ks is not None:
    kb = GUEST.find(ks)
    pb_ = GUEST.find("pmu_ok = am_pmu_rpi4_begin();", kb)
    mi = GUEST.find("am_machine_init(m)", kb)
    if not (kb <= pb_ < pa[0] < mi < kb + len(ks)):
        bad.append("smp_bar_part_a(pmu_ok) is not after 'pmu_ok = am_pmu_rpi4_begin();' and before am_machine_init(m) in guest_run_kickstart")
    if cond_stack(GUEST, pa[0])[-1:] != [BARIF]:
        bad.append("smp_bar_part_a is not directly under #ifdef AMINDS_SMP_BARRIER")
ii = [m.start() for m in re.finditer(r'#\s*include\s*"smp_bar\.h"', GUEST)]
if len(ii) != 1 or cond_stack(GUEST, ii[0]) != [BARIF]:
    bad.append("the include of smp_bar.h is not once, alone under #ifdef AMINDS_SMP_BARRIER")
names = Counter(re.findall(r"\bsmp_bar_\w+", GUEST))
if set(names) != {"smp_bar_part_a", "smp_bar_boundary"}:
    bad.append("smp_bar_ names in guest.c: %s" % dict(names))
rule("B9", not bad, "guest.c: smp_bar_boundary(watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u) once, in guest_run_kickstart's AM_LINE_WATCH_LINE "
     "block after am_pmu_rpi4_poll() and before the board-hash block; smp_bar_part_a(pmu_ok) once, after am_pmu_rpi4_begin() and before "
     "am_machine_init(m); the include once; all under #ifdef AMINDS_SMP_BARRIER" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B10
bad = []
GB = gated_blocks(MAIN)
items = {"include": r'#\s*include\s*"smp_bar\.h"', "ring": r"\bsmp_bar_register_ring\s*\(", "status": r"\bsmp_bar_status_field\s*\("}
where = {}
for key, rx in items.items():
    hits = [m.start() for m in re.finditer(rx, MAIN)]
    if len(hits) != 1:
        bad.append("%s occurs %d times in main.c (want 1)" % (key, len(hits))); continue
    blk = [b for b in GB if b[0] < hits[0] < b[1]]
    if len(blk) != 1:
        bad.append("%s is not inside an #ifdef AMINDS_SMP_BARRIER block" % key); continue
    # "not nested in any other #ifdef": its enclosing conditionals are exactly those of the R0535 block it sits beside (none for the
    # include and the ring; main.c's own #ifdef AMINDS_KICKSTART, where ks_on_status lives, for the status field) - so never inside an
    # #ifdef AMINDS_SMP block or another barrier block. (A literal "no enclosing #ifdef at all" fails spec 2.5's own main.c hunk.)
    sib = {"include": r'#\s*include\s*"smp_rpi4\.h"', "ring": r"\bsmp_rpi4_release_all\s*\(\s*\)\s*;", "status": r"\bsmp_rpi4_status_field\s*\(\s*\)\s*;"}[key]
    sm = re.search(sib, MAIN)
    mine = cond_stack(MAIN, blk[0][0])
    theirs = cond_stack(MAIN, sm.start())[:-1] if sm else None
    if sm is None or mine != theirs or any("AMINDS_SMP" in c for c in mine):
        bad.append("the %s block is nested in %s (want those of its R0535 sibling: %s)" % (key, mine, theirs))
    where[key] = (hits[0], blk[0])
if len(set(v[1] for v in where.values())) != len(where):
    bad.append("two of the three items share a block")
MF = functions(MAIN)
km, ko = MF.get("kernel_main", ""), MF.get("ks_on_status", "")
if not (0 <= km.find("smp_rpi4_release_all();") < km.find("smp_bar_register_ring(")):
    bad.append("smp_bar_register_ring does not follow smp_rpi4_release_all(); in kernel_main")
if not (0 <= ko.find("smp_rpi4_status_field();") < ko.find("smp_bar_status_field();")):
    bad.append("smp_bar_status_field(); does not follow smp_rpi4_status_field(); in ks_on_status")
RING = MAIN[where["ring"][1][0]:where["ring"][1][1]] if "ring" in where else ""
for f in ("serial", "n", "n_words", "e", "words"):
    if not re.search(r"offsetof\(am_den_record_t,\s*%s\)" % f, RING):
        bad.append("the ring initializer does not name offsetof(am_den_record_t, %s)" % f)
for f in ("pa", "pa_n", "pa_digest"):
    if re.search(r"\b%s\b" % f, RING):
        bad.append("the ring block names %s" % f)
rule("B10", not bad, "main.c: the include, the ring registration (after smp_rpi4_release_all() in kernel_main) and smp_bar_status_field() (after "
     "smp_rpi4_status_field() in ks_on_status) once each, each alone in its own #ifdef AMINDS_SMP_BARRIER block, nested only as its R0535 sibling is; the ring names serial, n, "
     "n_words, e, words and no Paula word" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B11


def diff_lines(base_bytes, path):
    """(removed, added) line lists of `git diff --no-index -U0` between the base content and the file now, with the added lines' numbers."""
    bf = os.path.join(tmpd, "b11.base")
    open(bf, "wb").write(base_bytes)
    r = run(["git", "diff", "--no-index", "-U0", "--no-color", bf, path])
    rem, add, ln = [], [], 0
    for l in r.stdout.splitlines():
        m = re.match(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@", l)
        if m:
            ln = int(m.group(1)); continue
        if l.startswith("+++") or l.startswith("---"):
            continue
        if l.startswith("-"):
            rem.append(l[1:])
        elif l.startswith("+"):
            add.append((ln, l[1:])); ln += 1
    return rem, add


bad = []
for p in EDITED:
    bb = git_show(p)
    if bb is None:
        bad.append("%s: no base content at %s" % (p, BASE[:8])); continue
    pu = unflip(p)          # R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the file as it was before the flip's declared hunks
    if pu is None:
        bad.append("%s: R0539's declared hunks do not reverse-apply" % p); continue
    rem, add = diff_lines(bb, pu)
    if rem:
        bad.append("(a) %s: %d removed line(s), e.g. %r" % (p, len(rem), rem[0][:60]))
    if p.endswith("CMakeLists.txt"):
        L_ = read(pu).split("\n")
        rng, st = [], []
        for n, l in enumerate(L_, 1):
            s = re.sub(r"#.*$", "", l).strip()
            if re.match(r"if\s*\(", s):
                st.append((n, "AMINDS_SMP_BARRIER" in s))
            elif re.match(r"endif\s*\(", s) and st:
                a_, isb = st.pop()
                if isb:
                    rng.append((a_, n))
        for n, l in add:
            s = l.strip()
            if not s or s.startswith("#") or s.startswith("option(AMINDS_SMP_BARRIER ") or s.startswith('message(STATUS "R0536 ') or \
                    any(a_ <= n <= b_ for a_, b_ in rng):
                continue
            bad.append("(c) CMakeLists.txt line %d added outside the option's blocks: %r" % (n, s[:70]))
    else:
        now = read(pu)
        if strip_gated(now) != bb.decode("utf-8", errors="replace"):
            bad.append("(b) %s with its #ifdef AMINDS_SMP_BARRIER blocks deleted is not the base file" % p)
allowed = set("src/hal/rpi4/" + f for f in NEWF) | set(EDITED) | {"tools/check_rpi4_driver_syntax.sh"}
hits = []
for top in ("src", "include", "reference", "tools", "CMakeLists.txt"):
    pth = os.path.join(ROOT, top)
    files = [pth] if os.path.isfile(pth) else [os.path.join(dp, f) for dp, dn, fn in os.walk(pth) for f in fn] if os.path.isdir(pth) else []
    for f in files:
        rel = os.path.relpath(f, ROOT)
        if rel in allowed:
            continue
        try:
            if b"AMINDS_SMP_BARRIER" in open(f, "rb").read():
                hits.append(rel)
        except OSError:
            pass
if hits:
    bad.append("(d) AMINDS_SMP_BARRIER outside the closed list: %s" % sorted(hits)[:5])
rule("B11", not bad, "the eight edited files have no removed line; the seven C/header/assembly files minus their #ifdef AMINDS_SMP_BARRIER blocks "
     "are the base files byte for byte (base %s); every added CMake line is a comment, a blank, the option, its status message or inside an "
     "if(... AMINDS_SMP_BARRIER ...) block; AMINDS_SMP_BARRIER occurs under src, include, reference, tools only in those files, the three new "
     "ones and the syntax script" % BASE[:8] if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B12
R0554_CONFIG_PATCH_SHA256 = "7f1abe4bab18b61f0c5bcdf7572f704da9f444527b613946d5bff1dee2399529"   # R0554 (ADR-0058 A4): the declared config.txt hunk
# [Amended by ADR-0049 Amendment A1 (R0587), RATIFIED by Francesco 2026-12-13 ("a: ratifico (Recommended)"); AMENDED BY NAME at R0587 Gate 3, 2026-12-13 (specs/spec.md AB-3.1): annotation only, no code change here.
#  config.txt now carries R0587's header sentence and arm_boost=1; unflip() below reads it through tests/r0542_frozen_view.py, whose TWENTY-SIXTH layer reverse-applies R0587's declared patch first
#  (releases/R0587_ARM_Boost/tests/host/declared, pinned there by sha256), so the base comparison and R0554's hunk below see the file as before. T-AB2 (check_layer_r0587.sh) shows B12 failing without the layer.]
bad = []
for f in ("boot.S", "mmu.c", "mmu.h", "link.ld", "uart0.c", "uart0.h", "config.txt", "smp_layout.h", "substrate_probe.c", "substrate_probe.h"):
    p = "src/hal/rpi4/" + f
    bb = git_show(p)
    pu = unflip(p)          # R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): boot.S without the flip's declared hunks
    # [Amended by ADR-0058 Amendment A4 (R0554), RATIFIED by Francesco 2026-11-08 ("0554 A4: ratifico; R3 a."), A4.5 item 2: config.txt's
    # HDMI mode (CEA 31, 1080p50) and scaling_kernel=8 are R0554's declared hunk, pinned by sha256 below; it is reverse-applied, strictly
    # (patch -F 0), to unflip's output (config.txt has no R0539 hunk, so that is R0542's pre-view), so every other byte is still held to
    # the base and a later edit fails here until it is declared. Was: config.txt compared with the base as unflip returns it.]
    if f == "config.txt" and pu is not None:
        pf554 = os.path.join(ROOT, "releases/R0554_Sharp_Presentation/tests/host/declared/src__hal__rpi4__config.txt.patch")
        if not os.path.exists(pf554) or hashlib.sha256(open(pf554, "rb").read()).hexdigest() != R0554_CONFIG_PATCH_SHA256:
            bad.append("R0554's declared config.txt hunk is missing or differs from its pin")
            pu = None
        else:
            fd, out554 = tempfile.mkstemp(prefix="r0554_config.")
            os.close(fd)
            r554 = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out554, pu, pf554], capture_output=True, text=True)
            pu = out554 if r554.returncode == 0 else None
    now = open(pu, "rb").read() if pu and os.path.exists(pu) else None
    if bb != now:
        bad.append("%s differs from the base" % p)
# R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; specs/denise_core1_host.md 8.2):
# tests/check_component_observation.sh is amended by R0541 (the configuration view and row (7c)); it is pinned here by the sha256 of its
# amended text instead of the base's bytes - a later edit fails B12 until the pin is reviewed and changed here.
# [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D16 and Amends row 26 (A-Q2 (a)): row (7c) is extended to all of row (17)'s
# rules in the cores view with exactly ADR-0081 D17.4's declared list; the pin is moved to R0542's text. Was R0541's
# 6a2cec97ef2c1a45d266c8afc713ebcf9586facbe0724d6c798f2134cb96f1a6.]
# [Amended by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), D11 and SPEC 3.2 row 3 (S3 = sì): row (7d) and the C configuration view are added to the file; the pin
# is moved to R0543's text (the R0541 and R0542 history above is kept). Was R0542's 0a7f852124c469a80ea223f3cf59444669a2c7080b74e98b1c4000e3beb2b0eb.]
# [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.1 and SPEC 12.3: views 0, 1 and C resolve AM_CORES_FLIP* as
# undefined and row (7d) reads a fourth view F; the pin is moved to R0546's text (the history above is kept). Was R0543's 300a0d0550fec965d0e8a3e5279da6dd4a95d6b040d90e6df1c5898c26866503.]
# [Amended by ADR-0084 (R0546), D16.1 (Gate 3 part B, the cut at the marker): R17's reader list names ks_cut's two log words in the F view and R16 (g) (i)
# pins fb_on_frame's body; the pin moves with the file (the history above is kept). Was R0546 part A's 0c713c99813b4240d1021b0d0fddcb4343f76a75e102c58ce5adfe4abb44fcc3.]
# [Amended by R0546 Gate 5, the freeze (ADR-0084 D16.1): row (7d)'s note that the F view is now the shipped image's; the pin moves with the file
# (the history above is kept). Was R0546 part B's 38ddaed73ec3493849ed0d627fb0ca60edb2cbbe8999fcf5a64b601daf2def6d.]
# [Amended by ADR-0058 A3 (R0550), RATIFIED by Francesco 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"), specs/presented_area.md 3: row (17) R17 (e) (2)-(3) read the presented
# rectangle's copy range and index through the HAL header's helpers; the pin moves with the file (the history above is kept). Was R0546's 19e248cef60e885ada95024aa3b153e7ea9a4fdbde8e523161aaea76be3e943b.]
# [Amended by ADR-0085 (R0555), RATIFIED by Francesco 2026-11-09 ("R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"), Amends row 10: rows (17) R14 (a), R16 (a) and R17 read the
# drain behind Denise (the cores views' am_bus_present twice each, the log's new words and their writers, the exporter's counters line); the pin
# moves with the file (the history above is kept). Was R0550's 4431bb6ffbaddbb1f2c14cb9ad69e49018fa0230d2597317322285bc4a2d199d.]
# [Amended by ADR-0085 A2 (R0558), RATIFIED by Francesco 2026-11-14 ("R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"), A2.1: row (7c)'s declared list gains the K stage's one new read,
# bus.den_cores in the class-change bracket (K only); the pin moves with the file (the history above is kept). Was R0555's e4b36b37f50c8a0e7b0f70b71f8a44f5e8d7505c65326045e3c0932b39b58fe4.]
# [Amended by ADR-0066 Amendment A2 (R0562 proposal A), RATIFIED by Francesco 2026-11-15 ("R0562 A: ratifico"), Decision 5: R12's writer list gains am_den_record_seal and R15 (f) pins the reader set of
# the two record digests (Denise's and the popped copy's paula_digest) by function and count. The pin moves with the file (the history above is kept). Was R0558's a04a07e542062d9ab78f8637f64ad50d9fdb05e9662757789717648103262be2.]
# [Amended by ADR-0086 and its Amendment A1 (R0564), RATIFIED by Francesco 2026-11-17 and 2026-11-18 ("a: ratifico (Recommended)"), spec revision 3 10.3: the groups %GROUP_PORT and
# %GROUP_DRV, R3's g_disk_menu, row (13)'s clauses (p)-(r), the new row (18) (the menu unit) and R16 (g) (iii) (the Kickstart sink's writers). The pin moves with the file (the history above is kept). Was R0562 A's 664100ea04e10e62f7fc214b84fcb55f671ea8884dec5b395a1cecdc92a0534d.]
# [Amended by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"), D8.2 / spec 10.2: row (14) R9 admits the
# XD exporter's DF1-DF3 insert (apply_unit_event, under AM_EXT_DRIVES: its own spare xspare->bytes, in the insert block's order). The pin moves
# with the file (the history above is kept). Was d2ecd3a888dcf2e7f56768c3b3ad55b38838dfff18d3e93da56e5ec82699b605.]
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"), D11 / spec 11.3: every row reads the
# AM_EXT_DRIVES default view (rows (1)-(18) unchanged) and row (19) the XD view (the disk unit's `unit`, the DF1-DF3 sites, the new
# [driver] words). The pin moves with the file (the history above is kept). Was dd899a3d6f713bd003687867f4267768847d35c9e7326a05ede2d6b4b95a784a.]
# [Amended by ADR-0086 A3 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"), spec 13.1: row (20), the XD view of the menu unit and its driver. The pin moves with the file (the history above is kept). Was f3bd4c52a2ffb458a44cb8250dc13b1de07ec0b12402527bd44a0a31d9c246b7.]
# [Amended by ADR-0058 A5 (R0579), RATIFIED by Francesco 2026-12-04 ("a: ratifico (Recommended)"), spec visible_area.txt 4 (R-WINDOW-COUPLING): row (17) R17 (e) (2)-(3) read the
# copy range's lines through am_fb_rpi4_copy_lines(&g_fb) and the sinks' colour[ forms "x + first" (the head) and "x" (the tail), the guards replaced by the tail/head dispatch. The pin moves
# with the file (the history above is kept); found by R0579 Gate 3's ctest. The file is shared with R0578 (non-adjacent hunks): re-pinned at R0579's rebase onto R0578. Was 0d25636ecc3cc4ebf4cabacbd3daccafbb0abcb2922e3146a38e7681c50f71f5.]
# [Amended by ADR-0086 A7 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"), spec usb_two_players.txt revision 4, TP-3.8 (c)-(d): row (21), the two-players view of the menu unit (sw2_wire, its
# writes in the filter, its reads in dm_open and dm_close), and $TP_ON with tp_view (row (21) only; every other row reads what it read). The pin moves with the file (the history above is kept; R2-5 (a), M45). Was 0d25636ecc3cc4ebf4cabacbd3daccafbb0abcb2922e3146a38e7681c50f71f5.]
# [R0579's merge of main, 2026-12-04 (R0578 frozen and merged, 992bc2e0): the file carries both amendments (R0579's row (17) R17 and R0578's row (21)); the pin is the merged file's.
# Was 620feba3f3100ee5a77699b0543ba28e417ab8bd7940b9f064ddaffeb9be5bde (R0578's) and b5704887af20713bff67333f1a84f8b3846be80d6f3b6ea0329b453846bed6f6 (R0579's branch).]
# [Amended by ADR-0058 A6 (R0581), RATIFIED by Francesco 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), spec full_height.txt 4 (FH-2.3, FH-5.1): row (17)
# R17 (e) (2) reads the window's first line through am_fb_rpi4_copy_first_line(&g_fb) (29 on the tall frame, 44 on the 512 frames), (3) the guard reads the frame's first line and line
# count (am_fb_rpi4_first_line, am_fb_rpi4_lines) and lets the tall frame draw line 312's head with no tail. The pin moves with the file (the history above is kept); found by R0581
# Gate 3's development verify pass. Was 0848d3e4318ce7ee6473a920dd767fa04052a040d6eca74f792f41f26da6fd09.]
# [Amended by ADR-0022 A1 (R0561), RATIFIED by Francesco 2026-11-15 ("R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"), D4 and D5 O8: row (17) R19 (3)'s list of memcpy callers
# gains src/machine/am_chipset.c (am_chipset_cia_exact's copy of the stored CIA); the pin moves with the file (the history above is kept). On R0561's branch it was
# 81368e50... over R0558's a04a07e5...; at R0561's rebase onto main (2026-12-07, releases/R0561_Lazy_CIA/docs/rebase_record.txt) the amendment is re-applied to
# the merged file. Was 8374d3f062a71f0dd3cfdbe0b6a848d436220ccbed4167fcc75772d5878ab5f0.]
R0541_CCO_PIN = "f482543e1c7ea328933e9d3267e178b326ea01cf0a4b01f100d644b8077e7d16"
_cco = os.path.join(ROOT, "tests/check_component_observation.sh")
if not os.path.exists(_cco) or hashlib.sha256(open(_cco, "rb").read()).hexdigest() != R0541_CCO_PIN:
    bad.append("tests/check_component_observation.sh is not R0541's pinned text (sha256 %s...)" % R0541_CCO_PIN[:16])
for p in ("tests/check_smp_release.sh", "tests/check_pmu_confinement.sh"):
    bb = git_show(p)
    pu = unflip(p)          # R0539 (ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): check_smp_release.sh without R8's, R10's and R18's amendments
    now = open(pu, "rb").read() if pu and os.path.exists(pu) else None
    if bb != now:
        bad.append("%s differs from the base" % p)
lt = run(["git", "-C", GITR, "ls-tree", "-r", BASE, "--", "src/machine", "include/aminds", "reference"]).stdout.splitlines()
baseblobs = {l.split("\t", 1)[1]: l.split()[2] for l in lt if "\t" in l}
# R0541 (ADR-0080 D2.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; amended where it lives because a ratified
# rule changed src/machine): the cores schedule's files are the exceptions to "src/machine, include/aminds, reference equal the base" - every
# line they gained is under AM_CORES, which no board image defines; their OFF preprocessing is pinned to the post-deletion text by
# releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh (CS7, in verify) and the images by its offbuild_identity.sh.
R0541_EXC = ("include/aminds/am_bus.h", "include/aminds/am_cores.h", "include/aminds/am_denise.h", "include/aminds/am_machine.h",
             "include/aminds/am_status.h", "src/machine/am_bus.c", "src/machine/am_cores.c", "src/machine/am_denise.c", "src/machine/am_machine.c",
             # [R0555 / ADR-0085 D2.2, D4.1 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): am_present.h (the log's 1,024 rows and new words) and
             # am_memory.c (the CLXDAT read's sync) change; both are held by CS7 with R0555's declared hunks, like R0541's set. Amended where it lives.]
             "include/aminds/am_present.h", "src/machine/am_memory.c")
baseblobs = {k: v for k, v in baseblobs.items() if k not in R0541_EXC}
# R0549 (ADR-0036 Amendment A3, decisions of Francesco 2026-11-01: "R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì"; amended where it lives
# because a ratified Reference correction changed src/machine and reference): blt_tick's claim in both trees, by the base-plus-patch procedure
# in reference/ (a third correction, its manifest and README row) and comments in the header. These six files are taken out of the base
# comparison and PINNED by the sha256 of their R0549 text instead - a later edit fails B12 until the pin is reviewed and changed here.
# [R0551 / ADR-0037 Amendment A1 (RATIFIED by Francesco 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì"); amended where it lives because a
# ratified Reference correction changed reference/ again: the fourth correction's files join this table - the Reference's am_chipset.c (its
# R0549 pin moved to R0551's text, the previous value recorded on its line), its am_chipset.h, the manifest and the README (moved likewise) and
# the new patch. src/machine/am_denise.c and include/aminds/am_denise.h are R0541's exceptions above, held by CS7 with R0551's declared hunks.]
# [R0556 / ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2 (RATIFIED by Francesco 2026-11-08, "R0556: R1 a, R2 a, R3 a, R4 a, R5 a,
# R6 a»"); amended where it lives because a ratified Reference correction changed src/machine and reference again: the machine's am_chipset.c,
# the Reference's am_chipset.c, the manifest and the README move to R0556's text (each previous value recorded on its line) and the fifth
# patch joins the table. src/machine/am_denise.c is R0541's exception above, held by CS7 with R0556's declared hunks.]
# [R0557 / ADR-0028 Amendment A1 (RATIFIED by Francesco 2026-11-10, "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b"); amended where it lives because
# a ratified Reference correction changed src/machine and reference again: the machine's am_chipset.c, the Reference's am_chipset.c, the manifest
# and the README move to R0557's text (each previous value recorded on its line) and the sixth patch joins the table. src/machine/am_chipset.c's
# OFF-visible part is held by CS7 with R0557's declared hunk.]
# [R0559 / ADR-0041 Amendment A1 (RATIFIED by Francesco 2026-11-15, "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"); amended where it
# lives because a ratified amendment changed src/machine again (not a Reference correction: reference/ is untouched): the machine's am_chipset.c
# and am_chipset.h move to R0559's text (each previous value recorded on its line); their OFF-visible parts, and am_machine.c's (R0541's
# exception above), are held by CS7 with R0559's declared hunks.]
# [R0559's rework P1, 2026-11-15 (after the board visit of 2026-11-15, Francesco's "Q1 a"): the horizon pass's early exit in aud_tick moves
# am_chipset.c's pin once more (previous value on its line); its OFF-visible part is held by CS7 with R0559's declared hunk, re-cut with P1.]
# [R0559's rework F1, 2026-11-15 (after the research boot of research-t10b d610df52, Francesco's "Q1 a"): aud_attach's guard re-spelled so the board
# compiler no longer splits aud_tick's channel loop moves am_chipset.c's pin once more (previous value on its line); its OFF-visible part is held
# by CS7 with R0559's declared hunk, re-cut with F1.]
# [R0564 / ADR-0086 and its Amendment A1 (RATIFIED by Francesco 2026-11-17 and 2026-11-18, "a: ratifico (Recommended)"); amended where it lives because a ratified
# decision changed include/aminds (not src/machine, not reference/): the packet contract's host type (am_packet.h: AM_PKT_HOST, its bound and AM_PKT_HOST_MENU),
# the bridge's fourth sink and its two counters (am_input_bridge.h) and the port's two new functions (am_input_port.h) join this table, pinned by the sha256 of
# their R0564 text - a later edit fails B12 until the pin is reviewed and changed here. src/machine includes none of the three; reference/ keeps its own copies, unchanged.]
# [R0563 / ADR-0023 Amendment A2 (RATIFIED by Francesco 2026-11-18, "ratifico, tutte a (Recommended)"); amended where it lives because a ratified
# Reference correction changed src/machine and reference again: the machine's am_chipset.c and am_chipset.h, the Reference's am_chipset.c and
# am_chipset.h, the manifest and the README move to R0563's text (each previous value recorded on its line); the Reference's am_bus.c, am_bus.h,
# am_machine.c and am_machine.h and the seventh patch join the table. The machine's am_bus.c, am_bus.h, am_machine.c and am_machine.h are
# R0541's exceptions above; every OFF-visible change of the six machine files is held by CS7 with R0563's declared hunks.]
# [R0563 on main after R0564 (2026-11-21, R0563 Gate 3 on ADR-0023 Amendment A3): R0564 froze first, so its three header rows come first and
# R0563's rows follow; the files are disjoint. The method is the stack's (stack-r0563-r0564, 85780abe), the order reversed. Every pin was
# re-derived from the merged tree's bytes before A3's change.]
# [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21): A3 changes the new machine's am_chipset.c and am_chipset.h again
# (the Reference does not change, his Q2 a); their two pins move, each previous value on its line. The Reference's pins are unchanged.]
# [R0565 (ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 / ADR-0025 A1, RATIFIED by Francesco 2026-11-22);
# amended where it lives because the eighth Reference correction, made in the machine too, changed src/machine, include/aminds and reference:
# every changed file outside R0541's exceptions has its pin moved (the previous value on its line) or added; the eighth patch joins the
# table. Every OFF-visible change of the machine's files is held by CS7 with R0565's declared hunks.]
# [R0565 Gate 4 (ADR-0026 A3 addendum D-A3.1 (A3.2), RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)"): the new machine's
# am_chipset.c only (D's clause in an equivalent text, with its reason comment; the Reference unchanged): its pin moves, the previous value
# on its line; R0565's declared am_chipset.c hunk is re-cut for CS7.]
# [R0570 (ADR-0091, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"); amended where it lives because a ratified decision changed
# src/machine and include/aminds (not reference/): every change is under #ifdef AM_EXT_DRIVES, which no board image defines; am_chipset.c,
# am_chipset.h and am_memory.c have their pins moved (the previous value on each line) and am_drive.c and am_drive.h join the table (first
# changed by R0570); their OFF-visible text, and that of R0541's exceptions R0570 also edits (am_bus.c, am_bus.h, am_machine.c,
# am_machine.h), is held by CS7 with no declared hunk (they preprocess, AM_EXT_DRIVES undefined, to the base's text).]
# [R0580 (ADR-0037 A3, ADR-0038 A1, ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/right_edge.txt RE-10.2,
#  revision 5 m-7): amended where it lives because the ninth Reference correction changed reference/: the Reference's am_chipset.c and
#  am_chipset.h, the manifest and the README have their pins moved (the previous value on each line) and the ninth patch joins the table. The
#  machine's change is in am_denise.c and am_denise.h, R0541's exceptions above, held by CS7 with R0580's declared hunks; the machine's
#  am_chipset.h is not touched (the constant lives in am_denise.h).]
# [R0561 / ADR-0022 Amendment A1 (RATIFIED by Francesco 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"); amended where it lives because a
# ratified amendment changed src/machine and include/aminds again (not a Reference correction: reference/ is untouched): the machine's
# am_chipset.c, am_chipset.h, am_cia.c, am_cia.h and am_memory.c move to R0561's text (each previous value recorded on its line); their
# OFF-visible parts, and am_machine.c's (R0541's exception above), are held by CS7 with R0561's declared hunks. Rebased onto main 2026-12-07
# (releases/R0561_Lazy_CIA/docs/rebase_record.txt): am_cia.c, am_cia.h (R0565) and am_memory.c (R0570) had joined the table meanwhile, so
# their lines move instead of being added.]
# [R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; Amends row 25): amended where it lives because a ratified decision changed
#  src/machine (not include/aminds, not reference/): am_paula.c (the tap moved into pa_tap_scalar, the kernel's call) and five new files - the two .S kernels, their two
#  layout headers and am_pa_coef.h - join the table, "first changed by R0583", pinned by the sha256 of their R0583 text. am_paula.c's and am_pa_coef.h's OFF-visible
#  text is held by CS7 with R0583's declared hunks; the .S and the layout headers are reached only where AM_SIMD_NEON is defined (check_r0583_structure.py, T-LAYOUT).
#  am_denise.c is R0541's exception above, held by CS7 with R0583's declared hunk.]
# [R0586 (ADR-0035 Amendment A1, CC-51, RATIFIED by Francesco 2026-12-12, "a: ratifico (Recommended)"; JSR as WinUAE, his "a: passo a WinUAE
#  (Recommended)"): amended where it lives because the twelfth Reference correction, made in the machine too, changed src/machine, include/aminds
#  and reference: am_cpu.h and am_cpu.c in both trees, the manifest and the README have their pins moved (the previous value on each line) and the
#  twelfth patch joins the table. The machine's am_machine.c (the three members hashed in line_barrier's group 2) is R0541's exception above,
#  held by CS7 with R0586's declared hunk.]
R0549_PINS = {
    "src/machine/am_chipset.c": "7a5ac859bdb5fdecdf587f12d061854f6e4ab2721248dd409f98d083c70162b2",   # R0585 Gate 3 (ADR-0027 A2, CC-50): the eleventh correction (was 12906153...); R0561 Gate 3 rebased onto main 2026-12-07 (ADR-0022 A1: the two fields, the payment, the horizon, the entries, the tick's skip, the drive's pins on the exact copy with R0570's PB4-PB6) (was 149e16bf...); R0570 Gate 3 (ADR-0091, behind AM_EXT_DRIVES: PB4-PB6 in am_chipset_disk_drive_pins, the sense value as the bus composes it; the OFF-visible text held by CS7) (was 53277fbf...); R0565 Gate 4: ADR-0026 A3 addendum D-A3.1 (A3.2), D's clause in its equivalent form, machine only (was b3224207...); R0565 Gate 3: the eighth correction (was 1e4b9b61...); R0563 Gate 3 on ADR-0023 A3's addendum D-A3.8 (derive_ipl keeps main's text; comments) (was R0563 Gate 3 on A3's 7474e9cc... (the sentinel, the clock read at the write, the attach), R0563 Gate 3's e4f2120b..., R0559 rework F1's f6d3fc1b..., R0559 rework P1's 35bf48e6..., R0559 Gate 3's a5f84b2f..., R0557 Gate 3's 7743b495..., R0556 Gate 3's 296634be..., R0549 Gate 5's 481004e0..., before it 18cbd3d4...)
    "include/aminds/am_chipset.h": "53ec45c4a522967e43f3c2fe3ec00adffe46845ebaf9cfbfd2d87c19789d9a28",   # R0561 Gate 3 rebased onto main 2026-12-07 (ADR-0022 A1: the two fields, the cap, the three entries) (was 6c93cfc3...); R0570 Gate 3 (ADR-0091, behind AM_EXT_DRIVES: the pins contract's XD sentence (a comment); the OFF-visible text held by CS7) (was 65a2f319...); R0565 Gate 3: the eighth correction (was 4a8ad55d...); R0563 Gate 3 on ADR-0023 A3 (ipl_clock_src, ipl_poll_cck gone, the attach declared) (was R0563 Gate 3's c410d704..., R0559 Gate 3's e4cb5b30..., R0549 Gate 5's 2ba456fa..., before it 3b152acc...)
    "reference/src/machine/am_chipset.c": "66f7e2af2a5b772bcd68b73f98166a8f26b346e736b6615e431bcd4962e9771c",   # R0585 Gate 3 (ADR-0027 A2, CC-50): the eleventh correction (was 18b12cb1...); R0580 Gate 3: the ninth correction (was cff4be8d...); R0565 Gate 3: the eighth correction (was 38b7ca86...); R0563 Gate 3: the seventh correction (was R0557's c20e1b16..., R0556's 33a401ec..., R0551's fcbe9d9c..., R0549's 1c691ebc...)
    "reference/MANIFEST.sha256": "a746886d073eff75eccc137e613117e9b44b02f1f7c35820df75f17f2e9a8433",   # R0591 Gate 3 (the thirteenth correction: the patch row, sha 46c1d353) (was 797c0b0c...); R0586 Gate 3's return after the sitting (record 30: the funnel always_inline, the failed-step restore; patch e4e8c8fc) (was 86fef8c1...); R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was b5c9eca1...); R0585 Gate 3 (ADR-0027 A2, CC-50): the eleventh correction (was 7cc38ba5...); R0584 Gate 3 hit-path recovery (record 11b: the cold fold, resolve_cycle's loop the base's own text; the patch is c4af0891) (was 257092f0...); R0584 Gate 3: the tenth correction (was e9ba192e...); R0580 Gate 3: the ninth correction (was 792e7e91...); R0565 Gate 3: the eighth correction (was f5dc9598...); R0563 Gate 3: the seventh correction (was R0557's 01d8831e..., R0556's df5cc79a..., R0551's cd1b809b..., R0549's bd4ae119...)
    "reference/README.md": "8f17f2e6bc4ec36fdac8d8c0318066e7de0164a75b53005e4a9c0ef5cf15c148",   # R0591 Gate 3 (the thirteenth correction: the patch row, sha 46c1d353) (was 1b05bb23...); R0586 Gate 3's return after the sitting (record 30: the row's sha e4e8c8fc) (was 1ae5e757...); R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was 42641dbf...); R0585 Gate 3 (ADR-0027 A2, CC-50): the eleventh correction (was aabf30e4...); R0584 Gate 3 hit-path recovery (record 11b: the cold fold, resolve_cycle's loop the base's own text; the patch is c4af0891) (was 34c99c33...); R0584 Gate 3: the tenth correction (was 78236ba6...); R0580 Gate 3: the ninth correction (was 8b3c936e...); R0565 Gate 3: the eighth correction (was f9c25d98...); R0563 Gate 3: the seventh correction (was R0557's 06ff0285..., R0556's f035648a..., R0551's 654594d7..., R0549's 1691887f...)
    "reference/corrections/R0549_blitter_idle.patch": "960cbd5d7949f80d2cf7819f7dbcf563167cd3658123cd4fe707e565624d3586",
    "reference/include/aminds/am_chipset.h": "933edf4a60f0b42808eac12f49501b061302c7727b7548775c0e8b79f61ba5b9",   # R0580 Gate 3: the ninth correction (was 975f4d83...); R0565 Gate 3: the eighth correction (was 8990be3e...); R0563 Gate 3 (ADR-0023 A2) (was R0551 Gate 3's 29a22d32..., new in R0551)
    "reference/corrections/R0551_scroll_delayed_load.patch": "f827ead56927485bcefeefd70441ca4132d8ad75035d78c4420c1c4e5d08debb",   # R0551 Gate 3 (ADR-0037 A1): new in R0551
    "reference/corrections/R0556_spooky_pictures.patch": "7f06f2bcbb67183424bf877afab53fd5aa4b6b2fc264541ff6344e9ba1cbdfa9",   # R0556 Gate 3 (ADR-0036 A4, ADR-0026/0037 A2): new in R0556
    "reference/corrections/R0557_sprite_control_line.patch": "e58ffb3a45cf45228ff6d7f863f30fb082cfdd7027ee9b3805cd545e9ab5f90d",   # R0557 Gate 3 (ADR-0028 A1): new in R0557
    "reference/corrections/R0584_games_campaign_corrections.patch": "c4af08916e5e2d42bc9be9adba67c8cac431ec543ab991d2610be8815add217c",   # R0584 Gate 3 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED 2026-12-10): the tenth correction, new in R0584
    "reference/corrections/R0585_copper_skip_halt.patch": "000e7d4a0b5324cd457093055d9b52599b97b6e276e10ea92daecba8367dbd53",   # R0585 Gate 3 (ADR-0027 A2, CC-50, RATIFIED 2026-12-10): the eleventh correction, new in R0585
    "reference/corrections/R0591_custom_mirror.patch": "46c1d3539289d2821388dda0ca5cd57be450814d09ab2dd605a529365fe4af31",   # R0591 Gate 3 (ADR-0016 A3, CC-52, RATIFIED 2026-12-14): the thirteenth correction, new in R0591
    "reference/corrections/R0586_cpu_prefetch_queue.patch": "e4e8c8fcd47665412adbfa6c8021dc712889ab2f63200b59609262e5c3697a16",   # R0586 Gate 3's return after the sitting (record 30) (was d0f313c0...); R0586 Gate 3 (ADR-0035 A1, CC-51, RATIFIED 2026-12-12): the twelfth correction, new in R0586
    "reference/include/aminds/am_pointing_model.h": "b7fb836f958eafcce84f446c03c553efc605ccfeb5b8c7f30e386a41548a9ece",   # R0584 Gate 3 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED 2026-12-10): the tenth correction, new in R0584
    "reference/src/machine/am_drive.c": "50d8401db09210a57eb35b942635f5a6d3db926b87496b4f2c46392faac07b7c",   # R0584 Gate 3 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED 2026-12-10): the tenth correction, new in R0584
    "reference/src/machine/am_pointing_model.c": "6dd206aa4006462a6b9beae64fa873b1a6451346f510bc558af080a9ab7c2e53",   # R0584 Gate 3 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED 2026-12-10): the tenth correction, new in R0584
    "include/aminds/am_packet.h": "308b5e82d9ac8cd77592542ad6e5ca65c27b61894d71ce42655dfb04aa1ad19f",   # R0578 Gate 3 (ADR-0034 A3, RATIFIED 2026-12-03; spec TP-4.7, TP-3.8 (c)): AM_PKT_SW_P2 and AM_PKT_DEV_P2 with their comment, no code (T-FW); the OFF-visible text held by CS7 and T-ID (e) (was R0564's b4a4a87d...); R0564 Gate 3 (ADR-0086 D1): the host type, its bound, AM_PKT_HOST_MENU (was the base's blob)
    "include/aminds/am_input_bridge.h": "661ff4506fce0f7b482ed54c1ddf1a095738558a5f434b6bc8a64955adc2974d",   # R0564 Gate 3 (ADR-0086 D1.4): on_host, host, host_reserved (was the base's blob)
    "include/aminds/am_input_port.h": "498b7b0fb5ad1c031765bf595df3c7a942194c3e7049622220071ae39eaff85b",   # R0578 Gate 3 (ADR-0068 A3, RATIFIED 2026-12-03; spec TP-6.2, TP-3.8 (c)): dev_pending[3] and am_input_dev_class behind AM_CORES_USB_PAD2; the OFF-visible text held by CS7 and T-ID (e) (was R0564's 0c7e3185...); R0564 Gate 3 (ADR-0086 D2): release_held, key_down (was the base's blob)
    "reference/corrections/R0563_register_write_latency.patch": "6411b260a8b6c8cb825f1acb2d286aafc1be359076085d6aad5eca7ed77bbbf8",   # R0563 Gate 3 (ADR-0023 A2): new in R0563
    "reference/src/machine/am_bus.c": "9d78e28d8bc180ae2fb7262d5bca1b7fac5afec0cde902c9fba375099f2ff1fc",   # R0565 Gate 3: the eighth correction (was 9670a268...); R0563 Gate 3 (ADR-0023 A2): first changed by R0563
    "reference/include/aminds/am_bus.h": "b36d09b64dfb71d41f0c55853687e0f0a56d25b71bfec8e59cd74a492a93d1a2",   # R0565 Gate 3: the eighth correction (was de6b0ddc...); R0563 Gate 3 (ADR-0023 A2): first changed by R0563
    "reference/src/machine/am_machine.c": "38144895291f79035d6961fad8c162988344a610b8ddcb6bb31a769127e6d57f",   # R0565 Gate 3: the eighth correction (was 56efabdf...); R0563 Gate 3 (ADR-0023 A2): first changed by R0563
    "reference/include/aminds/am_machine.h": "95802df0ae9b0c6fb9f5f7af1edacda5bb81750e4bdee46ee86b7004f01e16b1",   # R0563 Gate 3 (ADR-0023 A2): first changed by R0563
    "include/aminds/am_cia.h": "9d568fb50e50f1d2c6bf89b61e4119988df7a4d720a5c682999dafd51e0e8721",   # R0561 Gate 3 rebased onto main 2026-12-07 (ADR-0022 A1: the two helpers' declarations) (was eff645e9...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "include/aminds/am_cpu.h": "67458395a87b5df256124485c9bd57bfc9379377d37a9cbfbc3137da7952b733",   # R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was 673b1010...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "include/aminds/am_memory.h": "9898ef3bac4ce75ca3543323d5416fec20184e8c39b5b5d319430bb7929c075e",   # R0584 Gate 3: the tenth correction (was b645f558...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "include/aminds/am_pointing_model.h": "d7a6f16069c9287925f74bccd82d2b6f7236e814ee4386da3d4e293b5ea230af",   # R0578 Gate 3 (ADR-0034 A3, ADR-0069 A2, RATIFIED 2026-12-03; spec TP-5, TP-3.8 (c)): sw2, p2 and the owner states behind AM_CORES_USB_PAD2, comments; the OFF-visible text held by CS7 and T-ID (e) (was R0565's 663a9330...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "include/aminds/am_timing.h": "dc6eadcf1d7846846592dc7436c727f708d00f38ef53f83227a6234988bda358",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/corrections/R0565_games_corrections.patch": "c4b45fe897af9955323fcd03e03308c4bf22bc30145e213f99c441f7c2feb7cf",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/include/aminds/am_cia.h": "eff645e945fa42e6384dbb6576fd9752fad529e91d924118dd68c03214361237",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/include/aminds/am_cpu.h": "67458395a87b5df256124485c9bd57bfc9379377d37a9cbfbc3137da7952b733",   # R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was 673b1010...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/include/aminds/am_memory.h": "263d8faea16ab3eff887876b8be7a22e65393d4122c56651abd70026d9430221",   # R0584 Gate 3: the tenth correction (was 16e2b080...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/include/aminds/am_timing.h": "dc6eadcf1d7846846592dc7436c727f708d00f38ef53f83227a6234988bda358",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/src/machine/am_cia.c": "f333f636517be466d7f602af8203057ac89623d27946603150e428ab149f04bf",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/src/machine/am_cpu.c": "1e844a76b02e873def321f63b63ba66123dbb999bbf5a9c1399e4bc762961b14",   # R0586 Gate 3's return after the sitting (record 30) (was 752ec57d...); R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was 8edeeeda...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/src/machine/am_memory.c": "10c4862f632d15fd81bfccc1abc80e97c97949fde9ad3b3b6d5515560d6004db",   # R0591 Gate 3 (the thirteenth correction, ADR-0016 A3: the custom-register mirror over $DF0000-$DFFFFF, the table row and the gate; held by CS7 with R0591's declared hunk; comments annotated) (was 592490d1...); R0584 Gate 3 hit-path recovery (record 11b: the cold fold, resolve_cycle's loop the base's own text; the patch is c4af0891) (was 0ada98ff...); R0584 Gate 3: the tenth correction (was 9871d162...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "reference/src/machine/am_timing.c": "2e706d8ef9a8f18c892644a30b887cfe957e1f181994df9de4006b44fc72cc2a",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "src/machine/am_cia.c": "a674ad9164e96d08dee95fcc0be82053d1914dda7ebfea80e4324192841e5d5a",   # R0561 Gate 3 rebased onto main 2026-12-07 (ADR-0022 A1: am_cia_advance, am_cia_horizon; the horizon's output-mode condition, R0565's A2) (was dc9b4aa0... at the rebase's first pin) (was f333f636...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "src/machine/am_cpu.c": "1e844a76b02e873def321f63b63ba66123dbb999bbf5a9c1399e4bc762961b14",   # R0586 Gate 3's return after the sitting (record 30) (was 752ec57d...); R0586 Gate 3 (ADR-0035 A1, CC-51): the twelfth correction, the held words (was 8edeeeda...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "src/machine/am_memory.c": "beca2ee3855b7af2c73ab2bac808c404b10c8da578f5574cb758ae897c8ee5cf",   # R0591 Gate 3 (the thirteenth correction, ADR-0016 A3: the custom-register mirror over $DF0000-$DFFFFF, the table row and the gate; held by CS7 with R0591's declared hunk; comments annotated) (was 64de970f...); R0586 Gate 3's return after the sitting (record 30: the queue peeks' even-address storage fast paths, machine tree only; held by CS7 with R0586's declared hunk) (was fbcccefb...); R0584 Gate 3 hit-path recovery (record 11b: the cold fold, resolve_cycle's loop the base's own text; the patch is c4af0891) (was ca4864b8...); R0584 Gate 3: the tenth correction (was 7325e1c2...); R0561 Gate 3 rebased onto main 2026-12-07 (ADR-0022 A1: cia_for_cycle's index, the two entries, R0570's CRA clause on the index) (was cb4c922a...); R0570 Gate 3 (ADR-0091, behind AM_EXT_DRIVES: site A's pbon_sel3 count, its comment amended where it lives; the OFF-visible text held by CS7) (was 0476e910...); R0565 Gate 3 (the eighth correction): first changed by R0565
    "src/machine/am_timing.c": "2e706d8ef9a8f18c892644a30b887cfe957e1f181994df9de4006b44fc72cc2a",   # R0565 Gate 3 (the eighth correction): first changed by R0565
    "src/machine/am_drive.c": "d2be2fdc26f2a74ce8f406728b39bd41f5a9920866a459f79b8a75b6fb324b17",   # R0584 Gate 3: the tenth correction (was cfe45ae3...); R0572 Gate 3 (ADR-0091 A1.1, behind AM_EXT_DRIVES: am_drive_light, the light's read; the OFF-visible text held by CS7) (was 92f86abc...)
   # (the line above is R0570's; this is the current pin)   # R0570 Gate 3 (ADR-0091 D4, D5.2, D6.3, behind AM_EXT_DRIVES; the OFF-visible text held by CS7): first changed by R0570 (was the base's blob)
    "include/aminds/am_drive.h": "09c2c7a6b347ca39472f065e6aebf1d1f96792093b06459fb0277f09a5c4edbe",   # R0572 Gate 3 (ADR-0091 A1.1, behind AM_EXT_DRIVES: the declaration of am_drive_light; the OFF-visible text held by CS7) (was b6d3f885...)
   # (the line above is R0570's; this is the current pin)   # R0570 Gate 3 (ADR-0091 D4, D6.3, behind AM_EXT_DRIVES; the OFF-visible text held by CS7): first changed by R0570 (was the base's blob)
    "include/aminds/am_disk_io.h": "8564dab25c680b57cb357d399c33a50cab8f8b62dd1a9e35f61fea5ccd816953",   # R0571 Gate 3 (ADR-0092 D5.1, behind AM_EXT_DRIVES: the `unit` member [machine], am_disk_io_init_unit; the OFF view is the base's, xd_off_view.py) (was the base's blob)
    "include/aminds/am_input_record.h": "b3fb83904d1f8f857ae853d18d75b9a76edc024c5fbcb71005f77c75123bff6c",   # R0571 Gate 3 (ADR-0092 D8.3, behind AM_EXT_DRIVES: am_inrec_bm_format_unit; the OFF view is the base's) (was the base's blob)
    "src/machine/am_pointing_model.c": "ca80021e767b33b2ffc63f72a8be5d147d79c0d1d60f9244df4963d7a2ce2ee6",   # R0578 Gate 3 (ADR-0034 A3, ADR-0069 A2, RATIFIED 2026-12-03; spec TP-5, TP-3.8 (c)): player 2's post, the release field, the hash fold, behind AM_CORES_USB_PAD2; the OFF-visible text held by CS7 and T-ID (e): first changed by R0578 (was the base's blob)
    "include/aminds/am_xd_config.h": "7dc37dd91f5aab02b2396a319275b795a37673a4d9461728ee2c190463d77ffd",   # R0571 Gate 3 (ADR-0092 D2.3): the parser of /aminds/drives.txt, a new portable HAL header (no base blob)
    "reference/corrections/R0580_right_edge.patch": "1cbafd8853f6266689b74e2b5c2171ac0144471a0c39ce37067acb6e627d715f",   # R0580 Gate 3 (ADR-0037 A3, the ninth correction): new in R0580
    "src/machine/am_paula.c": "125eb25aebb666b996b43fae9460a82cc7470ea834895e5708b00ab4ff1264c8",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): the coefficients moved to am_pa_coef.h, the TAP branch moved verbatim into pa_tap_scalar, the kernel's call under AM_SIMD_NEON; the OFF-visible text held by CS7 with R0583's declared hunk: first changed by R0583 (was the base's blob)
    "src/machine/am_den_neon.S": "623bd0731b5a2fa72531cd49a1c50ce7324cf9e105b399f6040682e8ad3689f8",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): the sprite kernel (new); assembled only where AM_SIMD_NEON is defined; T-OBJ (check_r0583_structure.py N1-N3): first changed by R0583 (was no base blob)
    "src/machine/am_pa_neon.S": "ce3b17a355930ac436ccbe804dc9f7b4d42038fc09e1c53cedfed50bd8694e09",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): the tap kernel (new); assembled only where AM_SIMD_NEON is defined; T-OBJ (check_r0583_structure.py N1-N3): first changed by R0583 (was no base blob)
    "src/machine/am_den_neon_layout.h": "f2603286eba4fb5e01c79615a7a3022982dae8ae07881ffcf873da15707ca2e1",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): the sprite kernel's layout contract (new), included only under AM_SIMD_NEON; T-LAYOUT: first changed by R0583 (was no base blob)
    "src/machine/am_pa_neon_layout.h": "0eaa3ce3077420e81dbe3ea8feb6b9759521e657524bc9a2c8e79e420194801a",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): the tap kernel's layout contract (new), included only under AM_SIMD_NEON; T-LAYOUT: first changed by R0583 (was no base blob)
    "src/machine/am_pa_coef.h": "678ef76cbb3ea32e6353ed58dfa3d5bed86f3eadcee3b5e46cc0813f19bc8d1f",   # R0583 Gate 3 (ADR-0094, RATIFIED 2026-12-08; Amends row 25): R0498's filter numbers moved unchanged (new), included by am_paula.c; held by CS7 with R0583's new-file declared hunk and by check_r0583_structure.py N6: first changed by R0583 (was no base blob)
}
for _p, _h in sorted(R0549_PINS.items()):
    _f = os.path.join(ROOT, _p)
    if not os.path.exists(_f) or hashlib.sha256(open(_f, "rb").read()).hexdigest() != _h:
        bad.append("%s is not R0549's pinned text (sha256 %s...)" % (_p, _h[:16]))
baseblobs = {k: v for k, v in baseblobs.items() if k not in R0549_PINS}
nowfiles = []
for top in ("src/machine", "include/aminds", "reference"):
    for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
        nowfiles += [os.path.relpath(os.path.join(dp, f), ROOT) for f in fn if os.path.relpath(os.path.join(dp, f), ROOT) not in R0541_EXC
                     and os.path.relpath(os.path.join(dp, f), ROOT) not in R0549_PINS]   # R0549: pinned above
if not nowfiles:
    bad.append("src/machine, include/aminds and reference are absent from the tree checked")
else:
    hob = run(["git", "hash-object", "--no-filters"] + [os.path.join(ROOT, f) for f in nowfiles]).stdout.split()
    nowblobs = dict(zip(nowfiles, hob))
    if nowblobs != baseblobs:
        dif = sorted(set(k for k in set(nowblobs) | set(baseblobs) if nowblobs.get(k) != baseblobs.get(k)))
        bad.append("src/machine, include/aminds, reference differ from the base: %s" % dif[:4])
rule("B12", not bad, "boot.S, mmu.c, mmu.h, link.ld, uart0.*, config.txt (less R0554's declared hunk, pinned by sha256), smp_layout.h, substrate_probe.* and R0535's/R0460's/the observation "
     "checks equal the base; src/machine, include/aminds, reference equal the base (%d files) except R0541's nine (AM_CORES only, pinned by its CS7) and R0549's, R0551's, R0556's, R0557's, R0559's and R0563's (pinned by sha256)" % len(baseblobs) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B13
bad = []
if not re.search(r'option\(\s*AMINDS_SMP_BARRIER\s+"[^"]*"\s+OFF\s*\)', CMC):
    bad.append("AMINDS_SMP_BARRIER is not an option defaulting OFF")
fat = lambda cond, text: re.search(r"if\s*\(\s*%s\s*\)\s*message\s*\(\s*FATAL_ERROR\s+\"%s" % (cond, re.escape(text)), CMC, re.S)
REF = [("without AMINDS_SMP", r"AMINDS_SMP_BARRIER\s+AND\s+NOT\s+AMINDS_SMP", "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_SMP=ON"),
       ("with the fault test", r"AMINDS_SMP_BARRIER\s+AND\s+AMINDS_SMP_FAULT_TEST", "R0536: AMINDS_SMP_BARRIER=ON with AMINDS_SMP_FAULT_TEST=ON is refused"),
       ("without the ROM", r"AMINDS_SMP_BARRIER\s+AND\s+NOT\s+AMINDS_KICKSTART_ROM", "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_KICKSTART_ROM")]
for nm_, cond, text in REF:
    if not fat(cond, text):
        bad.append("no refusal %s" % nm_)
kr = fat(REF[2][1], REF[2][2])
hb = CMC.find('message(STATUS "R0522 board hash image:')
if kr and (hb < 0 or kr.start() < hb):
    bad.append("the Kickstart refusal is not after the ROM handling (the R0522 board-hash block)")
sfp = re.findall(r"set_source_files_properties\s*\(([^)]*)\)", CMC)
if not any(re.search(r"\bsmp_bar\.c\b", s) and "-fno-lto" in s for s in sfp):
    bad.append("smp_bar.c does not carry -fno-lto")
CL = CMC.split("\n")
rng, st = [], []
for n, l in enumerate(CL):
    s = l.strip()
    if re.match(r"if\s*\(", s):
        st.append((n, "AMINDS_SMP_BARRIER" in s))
    elif re.match(r"endif\s*\(", s) and st:
        a_, isb = st.pop()
        if isb:
            rng.append((a_, n))
for n, l in enumerate(CL):
    if re.search(r"\bsmp_bar(?:_worker)?\.(?:c|S)\b", l) and not any(a_ < n < b_ for a_, b_ in rng):
        bad.append("CMake line %d names a barrier source outside if(AMINDS_SMP_BARRIER): %r" % (n + 1, l.strip()[:60]))
    if re.search(r"\badd_compile_definitions\s*\(\s*AMINDS_SMP_BARRIER", l) and not any(a_ < n < b_ for a_, b_ in rng):
        bad.append("AMINDS_SMP_BARRIER=1 is defined outside if(AMINDS_SMP_BARRIER)")
a_ = CMC.find('string(APPEND _img_cfg " smp-bar=on")')
fz = CMC.find("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
if a_ < 0 or fz < 0 or a_ > fz or not any(x < CMC[:a_].count("\n") < y for x, y in rng):
    bad.append("' smp-bar=on' is not appended to _img_cfg inside if(AMINDS_SMP_BARRIER), above the freeze")
fire = ""
if "B13fire" in SKIPRUN:
    skip("B13 (fire)", "BAR_SKIP_RUN=B13fire (the mutation runner; the unmutated run and M39/M42 run it)")
elif not HAVE_CROSS:
    skip("B13 (fire)", "no cross toolchain: the refusals are not configured")
elif not os.path.exists(ROM):
    skip("B13 (fire)", "the Kickstart ROM %s is not present (three of the four configures need it)" % ROM)
else:
    tc = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
    combos = [("without AMINDS_SMP", ["-DAMINDS_SMP=OFF", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM], REF[0][2]),     # R0539 (ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): SMP defaults ON, so OFF is explicit
              ("without the ROM", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON"], REF[2][2]),
              ("with the fault test", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_FAULT_TEST=ON", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM], REF[1][2]),
              ("with the board hash (R0535's refusal)", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=" + ROM],
               "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON")]
    fired = []
    for nm_, args, msg in combos:
        d = tempfile.mkdtemp(prefix="r0536_b13.")   # outside every work tree: the ROM placement rule allows it; removed at once
        try:
            r = run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=b13"] + args)
        finally:
            shutil.rmtree(d, ignore_errors=True)
        out = re.sub(r"\s+", " ", r.stdout + r.stderr)
        if r.returncode == 0 or msg not in out:
            bad.append("configure %s: rc %d, refusal message %s" % (nm_, r.returncode, "present" if msg in out else "absent"))
        else:
            fired.append(nm_)
    fire = "; scratch configures refused: %s" % ", ".join(fired)
rule("B13", not bad, "AMINDS_SMP_BARRIER defaults OFF; the three refusals exist (the Kickstart one after the ROM handling); -fno-lto on smp_bar.c; "
     "the sources and the definition only inside if(AMINDS_SMP_BARRIER); ' smp-bar=on' above the freeze" + fire if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B14
bad = []
WANT14 = {"g_bar_ctl": 384, "g_bar_dat": 384, "g_bar_ack": 384, "g_bar_ring": 128}
msg14 = []
if ELF:
    got = {}
    for l in run([NM, "-S", ELF]).stdout.splitlines():
        p = l.split()
        if len(p) == 4 and p[3] in WANT14:
            got[p[3]] = (int(p[0], 16), int(p[1], 16), p[2])
    for s, size in WANT14.items():
        if s not in got or got[s][1] != size or got[s][0] % 128 or got[s][2] not in ("B", "b"):
            bad.append("ELF: %s is %s, want %d bytes, 128-aligned, in .bss" % (s, got.get(s), size))
    msg14.append("ELF: " + ", ".join("%s %d B at 0x%x" % (s, got[s][1], got[s][0]) for s in WANT14 if s in got))
elif not OBJ.get("geo") and "geo" not in OBJ_FAIL:
    skip("B14 (object)", OBJ_WHY or "no object")
if OBJ.get("geo"):
    sec = run([READELF, "-S", "-W", OBJ["geo"]]).stdout
    secs = {}
    for m in re.finditer(r"\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+\S+\s+\S+\s+(\S+)\s+\S+\s+\S*\s*\S+\s+\S+\s+(\d+)\s*$", sec, re.M):
        secs[int(m.group(1))] = (m.group(2), m.group(3), int(m.group(5)))
    got = {}
    for l in run([READELF, "-s", "-W", OBJ["geo"]]).stdout.splitlines():
        p = l.split()
        if len(p) >= 8 and p[7] in WANT14 and p[6].isdigit():
            got[p[7]] = (int(p[1], 16), int(p[2]), secs.get(int(p[6]), ("?", "?", 0)))
    for s, size in WANT14.items():
        g = got.get(s)
        if not g or g[1] != size or g[0] % 128 or g[2][2] < 128 or g[2][1] != "NOBITS":
            bad.append("object: %s is %s (want %d bytes in a NOBITS section aligned >= 128 at a multiple of 128)" % (s, g, size))
    msg14.append("object (-fdata-sections): sizes 384/384/384/128, each section NOBITS and 128-aligned")
bad += objfail("geo")
if KSMP:
    ke = os.path.join(KSMP, "aminds_rpi4_boot.elf")
    if not os.path.exists(ke) or not HAVE_CROSS:
        bad.append("BAR_KSMP_BUILD_DIR=%s has no ELF" % KSMP)
    else:
        present = [l.split()[-1] for l in run([NM, ke]).stdout.splitlines() if l.split() and l.split()[-1] in WANT14]
        if present:
            bad.append("the K-SMP ELF holds %s" % present)
        msg14.append("none of the four in the K-SMP ELF %s" % KSMP)
else:
    skip("B14 (K-SMP ELF)", "BAR_KSMP_BUILD_DIR not set: 'none of the four in a K-SMP ELF' not checked")
rule("B14", not bad, "g_bar_ctl, g_bar_dat, g_bar_ack 384 bytes, g_bar_ring 128, all 128-aligned in .bss; " + "; ".join(msg14) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B15
bad = []
dv = layout_values(os.path.join(SRC, "smp_bar.c"), "BAR_")
en = re.search(r"enum\s*\{\s*BAR_CLS_A\s*=\s*0\s*,\s*BAR_CLS_B\s*=\s*1\s*,\s*BAR_CLS_K1\s*=\s*2\s*,\s*BAR_CLS_K3\s*=\s*3\s*,", SB_C)
mac = {m.group(1): m.group(2) for m in re.finditer(r"(?m)^\s*#\s*define\s+(A_|B_|K1|K3)\s+(BAR_CLS_\w+)\s*$", SB_C)}
CLSV = {"BAR_CLS_A": 0, "BAR_CLS_B": 1, "BAR_CLS_K1": 2, "BAR_CLS_K3": 3}
ms = re.search(r"static\s+const\s+uint8_t\s+k_sched\[BAR_PERIOD\]\s*=\s*\{([^}]*)\}", SB_C)
mt = re.search(r'static\s+const\s+char\s+k_sched_txt\[BAR_PERIOD \+ 1\]\s*=\s*"([^"]*)"', SB_C)
if not en or set(mac) != {"A_", "B_", "K1", "K3"}:
    bad.append("the class enum or the A_/B_/K1/K3 macros are not as listed")
if not ms or not mt:
    bad.append("k_sched or k_sched_txt not found")
else:
    toks = [t.strip() for t in ms.group(1).split(",") if t.strip()]
    sched = [CLSV.get(mac.get(t, ""), -1) for t in toks]
    txt_ = [{"A": 0, "B": 1, "1": 2, "3": 3}.get(c, -1) for c in mt.group(1)]
    P_ = dv.get("BAR_PERIOD")
    if sched != txt_:
        bad.append("k_sched and k_sched_txt disagree")
    if P_ != 32 or len(sched) != 32:
        bad.append("BAR_PERIOD %s, table length %d (want 32)" % (P_, len(sched)))
    else:
        for c in range(4):
            pos = [i for i, x in enumerate(sched) if x == c]
            if len(pos) != 8 or sorted(i % 8 for i in pos) != list(range(8)):
                bad.append("class %d at %s (want 8 times, once at each index modulo 8)" % (c, pos))
        pairs = Counter((sched[i - 1], sched[i]) for i in range(32))
        if any(pairs.get((a, b), 0) != 2 for a in range(4) for b in range(4)):
            bad.append("the ordered pairs are not each twice: %s" % dict(pairs))
if dv.get("BAR_TAINT") is None or dv.get("BAR_TAINT") != dv.get("BAR_PERIOD"):
    bad.append("BAR_TAINT %s != BAR_PERIOD %s" % (dv.get("BAR_TAINT"), dv.get("BAR_PERIOD")))
sa = lambda t: set(norm(m.group(1)) for m in re.finditer(r"_Static_assert\s*\((.*?),\s*\"", t, re.S))
WANT_H = {"(1 << BAR_CELL_SHIFT) == BAR_CELL_SIZE",
          "BAR_A_WT_SH - BAR_A_XD_SH == 12 && BAR_A_NL_SH - BAR_A_WT_SH == 12 && BAR_A_MISS_SH - BAR_A_NL_SH == 7",
          "BAR_A_FIELD12 == (1 << 12) - 1 && BAR_A_NL_MAX == (1 << 7) - 1",
          "BAR_C_PAY >= 64 && BAR_C_PAY + (2 << BAR_C_PAY_SH) <= 128 && BAR_A_CHK >= 64 && BAR_A_CHK + 8 <= 128",
          "BAR_P_CMD < BAR_P_TPUB && BAR_P_TPUB < BAR_P_A0 && BAR_P_A0 + 8 <= (1 << BAR_C_PAY_SH)",
          "sizeof(smp_bar_cell_t) == BAR_CELL_SIZE", "sizeof(smp_bar_ring_t) == BAR_CELL_SIZE"}
if not WANT_H <= sa(SB_H):
    bad.append("smp_bar.h lacks _Static_assert(s): %s" % sorted(WANT_H - sa(SB_H))[:2])
if not re.search(r"#\s*define\s+BAR_CHK_R\(f,\s*o\)\s+_Static_assert\(offsetof\(smp_bar_ring_t,\s*f\)\s*==\s*\(o\),\s*#f\)", SB_H):
    bad.append("BAR_CHK_R is not the offsetof _Static_assert")
RING_M = [("base0", "BAR_R_BASE0"), ("base1", "BAR_R_BASE1"), ("off_serial", "BAR_R_OFF_SER"), ("off_n", "BAR_R_OFF_N"), ("off_nwords", "BAR_R_OFF_NW"),
          ("off_e", "BAR_R_OFF_E"), ("esize", "BAR_R_ESIZE"), ("off_words", "BAR_R_OFF_W"), ("wsize", "BAR_R_WSIZE"), ("cap_e", "BAR_R_CAP_E"),
          ("cap_w", "BAR_R_CAP_W"), ("off_tail", "BAR_R_OFF_TAIL"), ("rec_size", "BAR_R_REC_SIZE")]
for f, mm in RING_M:
    if not re.search(r"BAR_CHK_R\(%s,\s*%s\)\s*;" % (f, mm), SB_H):
        bad.append("no BAR_CHK_R(%s, %s)" % (f, mm))
if "sizeof k_sched_txt == BAR_PERIOD + 1u && BAR_TB <= BAR_HB" not in sa(SB_C):
    bad.append("smp_bar.c lacks its _Static_assert on the schedule text and the histogram sizes")
for d_ in ("BAR_TMO_A_DIV", "BAR_TMO_B_DIV"):
    nd = len(re.findall(r"(?m)^\s*#\s*define\s+%s\b" % d_, SB_C)) + len(re.findall(r"#\s*define\s+%s\b" % d_, SB_H + SB_S))
    if nd != 1:
        bad.append("%s is defined %d times (want once)" % (d_, nd))
# no numeric offset into a cell in the worker: symbolic preprocessing (smp_layout.h and smp_bar.h blanked), gas macros expanded
wsym = cpp_asm("smp_bar_worker.S", ["-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1"], True, ("smp_layout.h", "smp_bar.h"))
if wsym is None:
    bad.append("smp_bar_worker.S does not preprocess with %s" % CC)
else:
    numeric = lambda s: re.search(r"(?<![A-Za-z_])\d", s.replace(":lo12:", "")) is not None
    for e in insns(gas_expand(wsym)):
        mo = memop_txt(mnem(e), ops(e))
        if mo and mo[1] in ("x8", "x9", "x10", "x13", "x26") and mo[2] and numeric(mo[2]):
            bad.append("'%s': a numeric offset into a cell" % e[1])
        if mo and mo[1] == "x11" and not (mnem(e) == "ldp" and mo[2] in ("", "#16", "#32", "#48")):
            bad.append("'%s': the data cell is read only as the listing's four ldp of eight words" % e[1])
        if not mo and set(regs(ops(e))[1:]) & {"x9", "x10", "x11", "x13"} and "#" in ops(e) and numeric(ops(e).split("#", 1)[1]):
            bad.append("'%s': a numeric offset from a cell base" % e[1])
rb = MAIN[where["ring"][1][0]:where["ring"][1][1]] if "ring" in where else ""
WANT_M = {"sizeof g_machine.den_rec / sizeof g_machine.den_rec[0] == 2u", "sizeof g_machine.den_rec[0].serial == 8u",
          "sizeof g_machine.den_rec[0].n == 2u && sizeof g_machine.den_rec[0].n_words == 2u"}
if not WANT_M <= sa(rb):
    bad.append("main.c's ring block lacks %s" % sorted(WANT_M - sa(rb)))
bad += objfail("w")
if need("B15 (widths)", "w") and W:
    T = Counter(txt(i) for i in W)
    if T.get("ldrh w0, [x14, x0]", 0) != 2 or T.get("ldr x3, [x14, x16]", 0) != 2:
        bad.append("the worker object has %d 'ldrh w0, [x14, x0]' and %d 'ldr x3, [x14, x16]' (want 2 and 2)" %
                   (T.get("ldrh w0, [x14, x0]", 0), T.get("ldr x3, [x14, x16]", 0)))
rule("B15", not bad, "k_sched = k_sched_txt = AAABABA1BBB11A1A3113B33B133A31B3, period 32, each class once per residue mod 8, each ordered pair "
     "twice; BAR_TAINT == BAR_PERIOD; the _Static_asserts present (smp_bar.h, smp_bar.c, main.c's four facts); no numeric cell offset in the "
     "worker; each timeout divisor once; two ldrh w0, [x14, x0] and two ldr x3, [x14, x16]" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B16
bad = []
GR = read(os.path.join(HOSTD, "check_log_grammar.sh"))
mtok = re.search(r"(?ms)^TOKENS = (\[.*?\n\])", GR)
TOK = None
if not mtok:
    bad.append("check_log_grammar.sh has no TOKENS table")
else:
    try:
        TOK = set(ast.literal_eval(mtok.group(1)))
    except Exception as ex:
        bad.append("the TOKENS table does not parse: %s" % ex)
lits = []
if TOK is not None:
    for m in re.finditer(r"\b(uart0_puts|bar_put_kv|bar_put_cls|bar_put_tri|bar_a_variant)\s*\(", SB_C):
        if re.match(r"\s*(?:const|unsigned|int|char|void)\b", SB_C[m.end():]):
            continue                                      # a definition's parameter list
        d_, j = 1, m.end()
        while j < len(SB_C) and d_:
            d_ += {"(": 1, ")": -1}.get(SB_C[j], 0)
            if SB_C[j] == '"':
                k_ = j + 1
                while SB_C[k_] != '"':
                    k_ += 2 if SB_C[k_] == "\\" else 1
                lits.append(SB_C[j + 1:k_].encode().decode("unicode_escape"))
                j = k_
            j += 1
    for L in lits:
        if L not in TOK:
            bad.append("the literal %r is not in the grammar's token table" % L)
rule("B16", not bad, "every one of the %d string literals smp_bar.c passes to uart0_puts, bar_put_kv, bar_put_cls, bar_put_tri or bar_a_variant is "
     "in check_log_grammar.sh's token table" % len(lits) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B17
bad = []
PROT = ["pa", "pa_n", "pa_digest", "den_serial", "den_recs", "den_open", "bus", "fields_closed"]
for f, t in (("smp_bar.c", SB_C), ("smp_bar.h", SB_H), ("smp_bar_worker.S", SB_S), ("main.c's ring block", rb)):
    for w_ in PROT:
        if re.search(r"\b%s\b" % w_, t):
            bad.append("%s names %s" % (f, w_))
rule("B17", not bad, "the three new files and main.c's ring block name none of %s" % " ".join(PROT) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B18
bad = []
esym = cpp_asm("smp_entry.S", ["-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1"], True)
enum_ = cpp_asm("smp_entry.S", ["-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1"], False)
if esym is None or enum_ is None:
    bad.append("smp_entry.S does not preprocess with -DAMINDS_SMP_BARRIER=1")
else:
    st = gas_expand(esym)
    k = lab_idx(st, "smp_idle")
    if k < 0:
        bad.append("(a) no smp_idle")
    else:
        body = []
        for e in st[k + 1:]:
            if e[0] == "label":
                break
            if e[0] == "ins":
                body.append(e[1])
        if body != ["b smp_bar_worker"]:
            bad.append("(a) smp_idle's body is %s, not exactly 'b smp_bar_worker'" % body)
    labels = {e[1] for e in st if e[0] == "label"}
    nums = {l for l in labels if l.isdigit()}
    a, b = lab_idx(st, "smp_core0_fault"), lab_idx(st, "smp_core0_fault_end")
    cl = [(i, e) for i, e in enumerate(st) if e[0] == "ins" and mnem(e) in ("bl", "blr", "br")]
    if len(cl) != 1 or cl[0][1][1] != "bl smp_core0_fatal" or not (a < cl[0][0] < b):
        bad.append("(b) calls %s (want one 'bl smp_core0_fatal' inside smp_core0_fault..._end)" % [e[1] for _, e in cl])
    ext = []
    for i, e in enumerate(st):
        if e[0] != "ins":
            continue
        mn = mnem(e)
        if mn == "b" or mn.startswith("b.") or mn in ("cbz", "cbnz", "tbz", "tbnz"):
            t = ops(e).split(",")[-1].strip()
            mm = re.fullmatch(r"(\d+)[fb]", t)
            if not ((mm and mm.group(1) in nums) or t in labels):
                ext.append((i, e[1]))
    first = next((i for i in range(k + 1, len(st)) if st[i][0] == "ins"), -1) if k >= 0 else -1
    if [x[1] for x in ext] != ["b smp_bar_worker"] or ext[0][0] != first:
        bad.append("(b) branches outside the file: %s (want exactly 'b smp_bar_worker', the instruction of smp_idle)" % [x[1] for x in ext])
    j = lab_idx(st, "smp_joined")
    end = next((i for i, e in enumerate(st) if e[0] == "ins" and e[1] == "b smp_bar_worker"), -1)
    if j < 0 or end < j:
        bad.append("(c) smp_joined or the branch missing")
    else:
        for e in insns(st[j + 1:end + 1]):
            mo = memop_txt(mnem(e), ops(e))
            if mo and mo[1] not in ("x26", "sp"):
                bad.append("(c) after the join '%s' (want base x26 or sp)" % e[1])
    if any(mnem(e) in ("wfi", "sev", "sevl") for e in insns(st)):
        bad.append("(d) a wfi, sev or sevl in the K-BAR variant")
objmsg = ""
bad += objfail("e")
if need("B18", "e"):
    E = disasm(OBJ["e"])
    defined = set(l.split()[-1] for l in run([NM, OBJ["e"]]).stdout.splitlines() if len(l.split()) == 3 and l.split()[1] != "U")
    rel = [(r_[0], r_[1]) for i in E for r_ in i[4] if r_[0] in ("R_AARCH64_CALL26", "R_AARCH64_JUMP26", "R_AARCH64_CONDBR19", "R_AARCH64_TSTBR14")
           and not r_[1].startswith(".") and r_[1].split("+")[0] not in defined]
    if sorted(rel) != [("R_AARCH64_CALL26", "smp_core0_fatal"), ("R_AARCH64_JUMP26", "smp_bar_worker")]:
        bad.append("(e) object: external branch relocations %s" % rel)
    if any(i[1] in ("blr", "br") for i in E):
        bad.append("(e) object: blr/br present")
    EL = labels_of(OBJ["e"])
    si = EL.get("smp_idle")
    after = sorted(v for k_, v in EL.items() if si is not None and v > si)
    ins_si = [i for i in E if i[0] == si] if si is not None else []
    if si is None or not after or after[0] - si != 4 or len(ins_si) < 1 or ins_si[0][1] != "b" or ("R_AARCH64_JUMP26", "smp_bar_worker") not in ins_si[0][4]:
        bad.append("(e) object: smp_idle is not one 'b' relocated to smp_bar_worker")
    objmsg = "; (e) object: external relocations exactly CALL26 smp_core0_fatal and JUMP26 smp_bar_worker, no blr/br, smp_idle one relocated b"
rule("B18", not bad, "smp_entry.S with -DAMINDS_SMP_BARRIER=1: (a) smp_idle is exactly 'b smp_bar_worker'; (b) one call, bl smp_core0_fatal, and every "
     "branch target a label of the file but that one; (c) after smp_joined every access x26 or sp; (d) no wfi/sev/sevl" + objmsg if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- B19
bad = objfail("w")
x8n = 0
if need("B19", "w") and W:
    T = [txt(i) for i in W]
    got = WL.get("bw_got")
    gi = [n for n, i in enumerate(W) if i[0] == got]
    pay, psh = BV["BAR_C_PAY"], BV["BAR_C_PAY_SH"]
    want6 = ["mov x27, x1", "isb", "mrs x12, cntpct_el0", "and x2, x1, #0x1", "add x8, x9, #0x%x" % pay, "add x8, x8, x2, lsl #%d" % psh]
    if not gi or T[gi[0]:gi[0] + 6] != want6:
        bad.append("bw_got opens with %s, not %s" % (T[gi[0]:gi[0] + 6] if gi else None, want6))
    else:
        g0 = gi[0] + 6
        fb = next(n for n in range(g0, len(W)) if W[n][1] == "b" or W[n][1].startswith("b.") or W[n][1] in ("cbz", "cbnz", "tbz", "tbnz"))
        l8 = [T[n] for n in range(g0, fb) if (memop_txt(W[n][1], W[n][2]) or ("", ""))[:2] == ("ld", "x8")]
        exp = ["[x8]" if BV["BAR_P_CMD"] == 0 else "[x8, #%d]" % BV["BAR_P_CMD"], "[x8, #%d]" % BV["BAR_P_TPUB"], "[x8, #%d]" % BV["BAR_P_A0"]]
        if sorted(t.split(", ", 1)[1] for t in l8) != sorted(exp) or any(not t.startswith("ldr x") for t in l8):
            bad.append("bw_got's loads through x8 before its first branch are %s (want ldr from %s)" % (l8, exp))
    all8 = [T[n] for n, i in enumerate(W) if (memop_txt(i[1], i[2]) or ("", ""))[:2] == ("ld", "x8")]
    if len(all8) != 3:
        bad.append("%d loads through x8 in the object (want the three of bw_got)" % len(all8))
    l9 = [(W[n][1], W[n][2]) for n, i in enumerate(W) if (memop_txt(i[1], i[2]) or ("", ""))[:2] == ("ld", "x9")]
    if sorted(m_ for m_, _ in l9) != ["ldar", "ldar", "ldaxr", "ldr"] or any(not o.endswith(", [x9]") for _, o in l9):
        bad.append("the loads through x9 are %s (want ldaxr, ldar, ldar, ldr, each [x9])" % ["%s %s" % x for x in l9])
    n9 = [n for n, i in enumerate(W) if "x9" in regs(i[2])]
    pro = W[0:3]
    okpro = len(pro) == 3 and all(p[3] == "smp_bar_worker" for p in pro) and pro[0][1] == "adrp" and pro[0][2].startswith("x9,") and \
        ("R_AARCH64_ADR_PREL_PG_HI21", "g_bar_ctl") in pro[0][4] and pro[1][1] == "add" and pro[1][2] == "x9, x9, #0x0" and \
        ("R_AARCH64_ADD_ABS_LO12_NC", "g_bar_ctl") in pro[1][4] and pro[2][1] == "add" and pro[2][2] == "x9, x9, x22, lsl #%d" % BV["BAR_CELL_SHIFT"]
    w9 = [n for n, i in enumerate(W) if "x9" in written(i[1], i[2])]
    n9_want = [0, 1, 2] + [n for n, i in enumerate(W) if (memop_txt(i[1], i[2]) or ("", ""))[:2] == ("ld", "x9")] + \
        [n for n, t in enumerate(T) if t == "add x8, x9, #0x%x" % pay]
    if not okpro or w9 != [0, 1, 2] or len(n9) != 8 or sorted(n9) != sorted(n9_want):
        bad.append("x9 is named by %d instructions %s (want 8: the prologue's three, its only writers, the four sequence loads and "
                   "'add x8, x9, #0x%x')" % (len(n9), [T[n] for n in n9 if n not in n9_want][:3], pay))
    # R-BAR-X8COPY (Gate 3): x8, the payload buffer's address, pinned like x9 - no copy of it can load the buffer after bw_got
    n8 = [n for n, i in enumerate(W) if "x8" in regs(i[2])]
    x8n = len(n8)
    ALLOW8 = Counter({"add x8, x9, #0x%x" % pay: 1, "add x8, x8, x2, lsl #%d" % psh: 1,
                      "ldr x24, [x8]" if BV["BAR_P_CMD"] == 0 else "ldr x24, [x8, #%d]" % BV["BAR_P_CMD"]: 1,
                      "ldr x21, [x8, #%d]" % BV["BAR_P_TPUB"]: 1, "ldr x25, [x8, #%d]" % BV["BAR_P_A0"]: 1,
                      "ldp x8, x15, [x4, #48]": 3, "eor x17, x17, x8": 3})
    if Counter(T[n] for n in n8) != ALLOW8:
        bad.append("x8 is named by %s (want exactly %s)" % (dict(Counter(T[n] for n in n8) - ALLOW8) or dict(ALLOW8 - Counter(T[n] for n in n8)),
                                                            "the two adds, the three payload loads, three 'ldp x8, x15, [x4, #48]' and three 'eor x17, x17, x8'"))
    for k_, n in enumerate(n8):
        if T[n] == "eor x17, x17, x8" and (k_ == 0 or T[n8[k_ - 1]] != "ldp x8, x15, [x4, #48]"):
            bad.append("'eor x17, x17, x8' at 0x%x reads x8 not reloaded by the stream's ldp" % W[n][0])
rule("B19", not bad, "bw_got: mov x27, x1; isb; mrs cntpct; and #1; add x8, x9, #0x%x; add lsl #%d; then the three payload loads [x8], [x8, #8], "
     "[x8, #16] before its first branch and no other load through x8; the only loads through x9 the four [x9] sequence loads; x9 named by exactly "
     "8 instructions (prologue the only writers); x8 named by exactly %d (R-BAR-X8COPY: the adds, the payload loads, the stream's ldp/eor pairs)"
     % (BV.get("BAR_C_PAY", 0), BV.get("BAR_C_PAY_SH", 0), x8n) if not bad else "; ".join(bad[:5]))

shutil.rmtree(tmpd, ignore_errors=True)
fails = sum(1 for r_ in results if not r_)
print("%d rule(s) checked, %d failed" % (len(results), fails))
sys.exit(1 if fails else 0)
PYEOF
