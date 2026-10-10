#!/usr/bin/env bash
# R0537 (SMP Substrate; ADR-0076, RATIFIED 2026-10-10; specs/line_profile.md 5.2) - THE STRUCTURAL CHECK of the line profile.
#
# WHY SOURCE-LEVEL PLUS OBJECT-LEVEL RULES. The invariants J1-J10 (spec 1) are about what the code MAY do: the model's footprint is one new
# header and seven added lines of am_bus.c (the named, expiring exception E-LPROF) that expand to nothing unless AM_LINE_PROFILE is defined;
# the four stamp functions take scalars only, so no model object can be written through them; the HAL unit names no machine type, no PMU
# register and calls nothing but the cycle read and the console; its begin stamps are the last thing a function does and its end stamps the
# first; the hooks into R0536's unit and into guest.c sit exactly where the counted rule and the drain are; every difference from the base is
# inside an `#ifdef AMINDS_LINE_PROFILE` block. A host test cannot see these, so these rules read the source (comments stripped) and the
# OBJECTS: smp_lprof.c is compiled -fno-lto so that its object holds machine code, and the linked ELF is read for who calls the stamps.
# Object rules look for mnemonics, symbols and the function that contains a call - never an instruction count or an address (spec 5.2).
#
# Rules (one [PASS]/[FAIL] line each; an object part that cannot run prints a separate [SKIP] line, never a silent pass; Gate 4 accepts no SKIP):
#   LP1  the model header            LP2  the sites in am_bus.c        LP3  nothing else in the model     LP4  the option and its confinement
#   LP5  OFF equivalence by text     LP6  the model's footprint        LP7  the HAL unit's closed world   LP8  the HAL unit's object
#   LP9  the stamp order             LP10 ties of constants            LP11 the hook sites                LP12 console texts = grammar
#   LP13 who calls the stamps (the linked ELF)
#
# Usage:  bash tests/check_line_profile.sh
# Environment:
#   LP_ROOT        the tree to check (default: the repository this script lives in); the mutation runner points it at a scratch copy
#   LP_GIT         a git repository holding the base commit, for LP5/LP6 (default: LP_ROOT)
#   LP_BUILD_DIR   a real K-LP build directory (AMINDS_SMP + AMINDS_SMP_BARRIER + AMINDS_LINE_PROFILE): LP8 then reads ITS smp_lprof.c.obj and
#                  LP13 its aminds_rpi4_boot.elf. Without it the cross toolchain compiles smp_lprof.c itself with the project's flags, and
#                  LP13 (which needs the linked, LTO-inlined ELF) prints a [SKIP].
#   LP_SKIP_RUN    comma-separated execution parts not to run (the mutation runner, for speed): LP4fire (the scratch configures).
#   RPI4_TOOLCHAIN_BIN  the Arm toolchain's bin directory
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LP_ROOT="${LP_ROOT:-$(cd "${HERE}/.." && pwd)}"
export LP_GIT="${LP_GIT:-${LP_ROOT}}"
export LP_BUILD_DIR="${LP_BUILD_DIR:-}"
export LP_SKIP_RUN="${LP_SKIP_RUN:-}"
export RPI4_TOOLCHAIN_BIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
exec python3 -I - <<'PYEOF'
import ast, os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["LP_ROOT"]
GITR = os.environ["LP_GIT"]
BDIR = os.environ.get("LP_BUILD_DIR", "")
SKIPRUN = set(t for t in os.environ.get("LP_SKIP_RUN", "").split(",") if t)
TCB = os.environ["RPI4_TOOLCHAIN_BIN"]
SRC = os.path.join(ROOT, "src/hal/rpi4")
REL = os.path.join(ROOT, "releases/R0537_Line_Profile")
HOSTD = os.path.join(REL, "tests/host")
ROM = os.environ.get("AMINDS_KICKSTART_ROM", "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom")
GCC = os.path.join(TCB, "aarch64-none-elf-gcc")
OBJDUMP = os.path.join(TCB, "aarch64-none-elf-objdump")
NM = os.path.join(TCB, "aarch64-none-elf-nm")
HAVE_CROSS = all(os.path.exists(p) for p in (GCC, OBJDUMP, NM))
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
    """Remove /* */ and // comments, leaving string literals intact (the helper of tests/check_smp_barrier.sh)."""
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
    """Top-level C function bodies: {name: body} by brace matching at depth 0 (the helper of tests/check_smp_barrier.sh)."""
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


def strip_block(raw, macro):
    """Delete every '#ifdef <macro>' ... matching '#endif' block (nested conditionals counted)."""
    out, st = [], []
    for line in raw.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", line)
        inside = any(st)
        if m:
            kw = m.group(1)
            if kw in ("if", "ifdef", "ifndef"):
                st.append(kw == "ifdef" and m.group(2).split()[:1] == [macro])
                if not (st[-1] or inside):
                    out.append(line)
                continue
            if kw == "endif":
                top = st.pop() if st else False
                if not top and not any(st):
                    out.append(line)
                continue
            if not inside:
                out.append(line)
            continue
        if not inside:
            out.append(line)
    return "\n".join(out)


BASE = read(os.path.join(HOSTD, "base_commit.txt")).strip()


def unflip(rel):
    """R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"; specs/smp_flip.md 5.4): <rel> as it was before the flip - the file with R0539's PINNED declared hunks
    reverse-applied (releases/R0539_SMP_Flip/tests/host/declared/; the pin is R0539's own T-DECL). A path; the file itself when it has no
    declared hunk; None when the hunks do not reverse-apply (the file was edited outside them). The rules that call it were written
    against the pre-flip files and are unchanged except where marked R0539."""
    p = os.path.join(ROOT, rel)
    pf = os.path.join(ROOT, "releases/R0539_SMP_Flip/tests/host/declared", rel.replace("/", "__") + ".patch")
    if not os.path.exists(pf):
        return p
    fd, out = tempfile.mkstemp(prefix="r0539_unflip.")
    os.close(fd)
    r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", out, p, pf], capture_output=True, text=True)
    return out if r.returncode == 0 else None


def git_show(path):
    r = subprocess.run(["git", "-C", GITR, "show", "%s:%s" % (BASE, path)], capture_output=True)
    return r.stdout if r.returncode == 0 else None


tmpd = tempfile.mkdtemp(prefix="r0537_chk.")


def diff_lines(base_bytes, path):
    """(removed, added) line lists of `git diff --no-index -U0` between the base content and the file now, with the added lines' numbers."""
    bf = os.path.join(tmpd, "base.%d" % len(os.listdir(tmpd)))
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


def inc(t):
    return [m.group(1) for m in re.finditer(r'#\s*include\s*[<"]([^>"]+)[>"]', t)]


print("=== R0537 line profile: structural check (%s) ===" % ROOT)
HDR_P = os.path.join(ROOT, "include/aminds/am_line_profile.h")
BUS_P = os.path.join(ROOT, "src/machine/am_bus.c")
HDR_RAW = read(HDR_P) if os.path.exists(HDR_P) else ""
HDR = strip_comments(HDR_RAW)
BUS_RAW = read(BUS_P)
BUS = strip_comments(BUS_RAW)
BUSF = functions(BUS)
LPC_RAW = read(os.path.join(SRC, "smp_lprof.c")) if os.path.exists(os.path.join(SRC, "smp_lprof.c")) else ""
LPC = strip_comments(LPC_RAW)
LPCF = functions(LPC)
LPH = strip_comments(read(os.path.join(SRC, "smp_lprof.h"))) if os.path.exists(os.path.join(SRC, "smp_lprof.h")) else ""
GUEST_RAW = read(os.path.join(SRC, "guest.c"))
GUEST = strip_comments(GUEST_RAW)
BARC_RAW = read(os.path.join(SRC, "smp_bar.c"))
BARC = strip_comments(BARC_RAW)
MAINC = strip_comments(read(os.path.join(SRC, "main.c")))
CM_P = os.path.join(SRC, "CMakeLists.txt")
CM = read(CM_P)
CMC = re.sub(r"(?m)#.*$", "", CM)

# ---------------------------------------------------------------- LP1
bad = []
MACROS_OFF = ["AM_LPROF_DEN_BEGIN()", "AM_LPROF_DEN_END(rec)", "AM_LPROF_PAULA_BEGIN()", "AM_LPROF_PAULA_END()"]
FUNCS = ["am_lprof_den_begin", "am_lprof_den_end", "am_lprof_span_begin", "am_lprof_span_end"]
if inc(HDR) != ["stdint.h"]:
    bad.append("the header includes %s, want exactly <stdint.h>" % inc(HDR))
lines_ = HDR.split("\n")
dirs = [(i, norm(l)) for i, l in enumerate(lines_) if re.match(r"\s*#\s*(ifdef|ifndef|if|else|elif|endif)\b", l)]
i_if = [i for i, d in dirs if d == "#ifdef AM_LINE_PROFILE"]
i_else = [i for i, d in dirs if d == "#else"]
if len(i_if) != 1 or len(i_else) != 1:
    bad.append("the header has %d '#ifdef AM_LINE_PROFILE' and %d '#else' (want one each)" % (len(i_if), len(i_else)))
else:
    # the #endif that closes the #ifdef: the next #endif at depth 0 after the #else
    depth, i_end = 0, None
    for i, d in dirs:
        if i <= i_if[0]:
            continue
        if d.startswith("#if"):
            depth += 1
        elif d == "#endif":
            if depth == 0:
                i_end = i; break
            depth -= 1
    if i_end is None or i_end < i_else[0]:
        bad.append("the '#ifdef AM_LINE_PROFILE' block has no closing #endif after its #else")
    else:
        on = "\n".join(lines_[i_if[0] + 1:i_else[0]])
        off = "\n".join(lines_[i_else[0] + 1:i_end])
        # the #else branch: exactly four #defines, each with an empty replacement
        defs = re.findall(r"(?m)^\s*#\s*define\s+(\w+(?:\([^)]*\))?)(.*)$", off)
        if sorted(d for d, r_ in defs) != sorted(MACROS_OFF):
            bad.append("the #else branch defines %s, want exactly %s" % ([d for d, r_ in defs], MACROS_OFF))
        for d, r_ in defs:
            if r_.strip():
                bad.append("in the #else branch %s has the replacement %r, want empty" % (d, r_.strip()))
        if re.sub(r"(?m)^\s*#\s*define\s+.*$", "", off).strip():
            bad.append("the #else branch holds more than the four #defines: %r" % re.sub(r"(?m)^\s*#\s*define\s+.*$", "", off).strip()[:60])
        # the #ifdef branch: exactly four prototypes, none with a pointer parameter, and the four macros whose expansions are those calls
        body = re.sub(r"(?m)^\s*#\s*define\b.*$", "", on)
        protos = [norm(x) for x in body.split(";") if norm(x)]
        names = []
        for p_ in protos:
            m = re.match(r"^void (am_lprof_\w+)\(([^)]*)\)$", p_)
            if not m:
                bad.append("a declaration that is not one of the four prototypes: %r" % p_[:70]); continue
            names.append(m.group(1))
            if "*" in m.group(2):
                bad.append("%s has a pointer parameter: (%s)" % (m.group(1), m.group(2)))
        if sorted(names) != sorted(FUNCS):
            bad.append("the #ifdef branch declares %s, want exactly %s" % (names, FUNCS))
        dm = {m.group(1): m.group(2).strip() for m in re.finditer(r"(?m)^\s*#\s*define\s+(AM_LPROF_\w+(?:\([^)]*\))?)\s+(.*)$", on)}
        want_exp = {"AM_LPROF_DEN_BEGIN()": "am_lprof_den_begin();", "AM_LPROF_PAULA_BEGIN()": "am_lprof_span_begin(AM_LPROF_SPAN_PAULA);",
                    "AM_LPROF_PAULA_END()": "am_lprof_span_end(AM_LPROF_SPAN_PAULA);"}
        for k, v in want_exp.items():
            if norm(dm.get(k, "")) != v:
                bad.append("the expansion of %s is %r, want %r" % (k, dm.get(k), v))
        de = dm.get("AM_LPROF_DEN_END(rec)", "")
        mem = re.findall(r"\(rec\)\s*->\s*(\w+)", de)
        if sorted(mem) != ["n", "n_words", "reset_only", "serial"] or de.count("->") != 4 or not norm(de).startswith("am_lprof_den_end("):
            bad.append("the expansion of AM_LPROF_DEN_END(rec) reads %s (%d '->'), want exactly reset_only, n, n_words, serial" % (sorted(mem), de.count("->")))
        if sorted(k for k in dm if k != "AM_LPROF_SPAN_PAULA") != sorted(MACROS_OFF):
            bad.append("the #ifdef branch defines the macros %s" % sorted(dm))
rule("LP1", not bad, "am_line_profile.h includes only <stdint.h>; one #ifdef AM_LINE_PROFILE ... #else ... #endif; the #else branch holds exactly the four empty "
     "macros; the #ifdef branch exactly the four prototypes (no '*' in any parameter list) and the four macros that expand to those calls; AM_LPROF_DEN_END "
     "reads (rec)->reset_only, ->n, ->n_words, ->serial and no other member" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP2
bad = []
for m_ in MACROS_OFF:
    if BUS.count(m_) != 1:
        bad.append("%s occurs %d times in am_bus.c (want 1)" % (m_, BUS.count(m_)))
if BUS.count('#include "aminds/am_line_profile.h"') != 1:
    bad.append("the include occurs %d times" % BUS.count('#include "aminds/am_line_profile.h"'))
bdp = norm(BUSF.get("bus_den_process", ""))
if not bdp:
    bad.append("bus_den_process does not exist")
else:
    if not re.match(r"^AM_LPROF_DEN_BEGIN\(\) if \(rec->reset_only\) am_denise_process_reset_only\(bus->denise, rec\); else \(void\)am_denise_replay\(bus->denise, rec\); "
                    r"AM_LPROF_DEN_END\(rec\) if \(bus->denise->ring_overflow\)", bdp):
        bad.append("bus_den_process does not begin 'AM_LPROF_DEN_BEGIN() if (rec->reset_only) ... else ...; AM_LPROF_DEN_END(rec) if (bus->denise->ring_overflow)' (it is: %r)" % bdp[:160])
bpt = norm(BUSF.get("bus_pa_through", ""))
if not bpt:
    bad.append("bus_pa_through does not exist")
else:
    if not re.search(r"AM_LPROF_PAULA_BEGIN\(\) st = am_paula_process\(", bpt):
        bad.append("AM_LPROF_PAULA_BEGIN() is not directly before 'st = am_paula_process(' in bus_pa_through")
    if not re.search(r"if \(deliver\) am_bus_deliver_samples\(bus\); AM_LPROF_PAULA_END\(\) if \(st != AM_OK \|\| p->cursor.serial == s\) return;", bpt):
        bad.append("AM_LPROF_PAULA_END() is not directly after 'if (deliver) am_bus_deliver_samples(bus);' and before 'if (st != AM_OK || p->cursor.serial == s) return;'")
for fn_, b_ in BUSF.items():
    if fn_ not in ("bus_den_process", "bus_pa_through") and re.search(r"AM_LPROF_", b_):
        bad.append("%s names an AM_LPROF_ macro" % fn_)
rule("LP2", not bad, "am_bus.c: the four invocations and the include occur once each; DEN_BEGIN is the first statement of bus_den_process, before the if/else, DEN_END(rec) "
     "after the else statement and before the one read of Denise's flag; PAULA_BEGIN directly before 'st = am_paula_process(', PAULA_END directly after "
     "'if (deliver) am_bus_deliver_samples(bus);' and before the return, both in bus_pa_through (no return inside a bracket)" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP3
bad = []
PATS = re.compile(r"AM_LPROF|am_lprof|AM_LINE_PROFILE")
for top, only in (("src/machine", "src/machine/am_bus.c"), ("include/aminds", "include/aminds/am_line_profile.h")):
    for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
        for f in fn:
            rel = os.path.relpath(os.path.join(dp, f), ROOT)
            if rel != only and PATS.search(read(os.path.join(dp, f))):
                bad.append("%s names AM_LPROF / am_lprof / AM_LINE_PROFILE (only %s may)" % (rel, only))
rule("LP3", not bad, "AM_LPROF, am_lprof and AM_LINE_PROFILE occur under src/machine only in am_bus.c and under include/aminds only in am_line_profile.h" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP4
bad = []
if not re.search(r'option\(\s*AMINDS_LINE_PROFILE\s+"[^"]*"\s+OFF\s*\)', CMC):
    bad.append("AMINDS_LINE_PROFILE is not an option defaulting OFF")
REF0 = "R0537: AMINDS_LINE_PROFILE=ON needs AMINDS_SMP_BARRIER=ON"
if not re.search(r"if\s*\(\s*AMINDS_LINE_PROFILE\s+AND\s+NOT\s+AMINDS_SMP_BARRIER\s*\)\s*message\s*\(\s*FATAL_ERROR\s+\"%s" % re.escape(REF0), CMC, re.S):
    bad.append("no refusal 'AMINDS_LINE_PROFILE AND NOT AMINDS_SMP_BARRIER'")
CL = CMC.split("\n")
rng, st = [], []
for n, l in enumerate(CL):
    s_ = l.strip()
    if re.match(r"if\s*\(", s_):
        st.append((n, bool(re.match(r"if\s*\(\s*AMINDS_LINE_PROFILE\s*\)", s_))))
    elif re.match(r"endif\s*\(", s_) and st:
        a_, isb = st.pop()
        if isb:
            rng.append((a_, n))
inb = lambda n: any(a_ < n < b_ for a_, b_ in rng)
for n, l in enumerate(CL):
    if re.search(r"\bsmp_lprof\.c\b", l) and not inb(n):
        bad.append("CMake line %d names smp_lprof.c outside if(AMINDS_LINE_PROFILE): %r" % (n + 1, l.strip()[:60]))
    if re.search(r"add_compile_(?:definitions|options)\s*\([^)]*\b(?:AMINDS_LINE_PROFILE|AM_LINE_PROFILE)\b|-DAMINDS_LINE_PROFILE|-DAM_LINE_PROFILE", l) and not inb(n):
        bad.append("CMake line %d defines the profile outside if(AMINDS_LINE_PROFILE): %r" % (n + 1, l.strip()[:60]))
sfp = re.findall(r"set_source_files_properties\s*\(([^)]*)\)", CMC)
if not any(re.search(r"\bsmp_lprof\.c\b", s_) and "-fno-lto" in s_ for s_ in sfp):
    bad.append("smp_lprof.c does not carry -fno-lto")
if not re.search(r"(?s)if\s*\(\s*AMINDS_LINE_PROFILE\s*\).{0,400}add_compile_definitions\s*\(\s*AMINDS_LINE_PROFILE=1\s+AM_LINE_PROFILE=1\s*\)", CMC):
    bad.append("add_compile_definitions(AMINDS_LINE_PROFILE=1 AM_LINE_PROFILE=1) is not in an if(AMINDS_LINE_PROFILE) block")
a_ = CMC.find('string(APPEND _img_cfg " line-profile=on")')
fz = CMC.find("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
if a_ < 0 or fz < 0 or a_ > fz or not inb(CMC[:a_].count("\n")):
    bad.append("' line-profile=on' is not appended to _img_cfg inside if(AMINDS_LINE_PROFILE), above the freeze")
# no other CMake file, nor the tests, nor the tools name the profile
for dp, dn, fn in os.walk(ROOT):
    dn[:] = [d for d in dn if not d.startswith("build") and d not in (".git", "releases", "reference", "third_party", "logs")]
    for f in fn:
        if f == "CMakeLists.txt" or f.endswith(".cmake"):
            p_ = os.path.join(dp, f)
            if os.path.abspath(p_) != os.path.abspath(CM_P):
                t_ = read(p_)
                if re.search(r"AMINDS_LINE_PROFILE|AM_LINE_PROFILE|smp_lprof", t_):
                    bad.append("%s names the line profile (only src/hal/rpi4/CMakeLists.txt may)" % os.path.relpath(p_, ROOT))
fire = ""
if "LP4fire" in SKIPRUN:
    skip("LP4 (fire)", "LP_SKIP_RUN=LP4fire (the mutation runner; the unmutated run and its refusal mutants run it)")
elif not HAVE_CROSS:
    skip("LP4 (fire)", "no cross toolchain: the refusals are not configured")
elif not os.path.exists(ROM):
    skip("LP4 (fire)", "the Kickstart ROM %s is not present (five of the six configures need it)" % ROM)
else:
    tc = os.path.join(ROOT, "tools/rpi4-baremetal.toolchain.cmake")
    LPON = ["-DAMINDS_LINE_PROFILE=ON"]
    combos = [("without AMINDS_SMP_BARRIER (R0537's own)", ["-DAMINDS_SMP=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON, REF0),
              ("without AMINDS_SMP", ["-DAMINDS_SMP=OFF", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON, "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_SMP=ON"),     # R0539 (ADR-0078, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): SMP defaults ON, so OFF is explicit
              ("without the ROM", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON"] + LPON, "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_KICKSTART_ROM"),
              ("with the fault test", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_FAULT_TEST=ON", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON,
               "R0536: AMINDS_SMP_BARRIER=ON with AMINDS_SMP_FAULT_TEST=ON is refused"),
              ("with the board hash", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_BOARD_HASH=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON,
               "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON"),
              ("with AMINDS_ENGINE_PROFILE", ["-DAMINDS_SMP=ON", "-DAMINDS_SMP_BARRIER=ON", "-DAMINDS_ENGINE_PROFILE=ON", "-DAMINDS_KICKSTART_ROM=" + ROM] + LPON,
               "AMINDS_ENGINE_PROFILE is ON: the Kickstart stage runs ")]
    fired = []
    for nm_, args, msg in combos:
        d = tempfile.mkdtemp(prefix="r0537_lp4.")   # outside every work tree: the ROM placement rule allows it; removed at once
        try:
            r = run(["cmake", "-B", d, "-S", SRC, "-DCMAKE_TOOLCHAIN_FILE=" + tc, "-DAMINDS_IMAGE_NAME=lp4"] + args)
        finally:
            shutil.rmtree(d, ignore_errors=True)
        out = re.sub(r"\s+", " ", r.stdout + r.stderr)
        if r.returncode == 0 or msg not in out:
            bad.append("configure %s: rc %d, refusal message %s" % (nm_, r.returncode, "present" if msg in out else "absent"))
        else:
            fired.append(nm_)
    fire = "; scratch configures refused: %s" % ", ".join(fired)
rule("LP4", not bad, "AMINDS_LINE_PROFILE defaults OFF; its refusal exists; the definitions, smp_lprof.c and ' line-profile=on' only inside if(AMINDS_LINE_PROFILE), "
     "smp_lprof.c with -fno-lto, no other CMake file names the profile" + fire if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP5
bad = []
bb = git_show("src/machine/am_bus.c")
BUS_CUR = read(BUS_P)
if bb is None:
    bad.append("no base content for am_bus.c at %s" % BASE[:8])
else:
    t_ = re.sub(r'/\* R0537 \(ADR-0076\)[^\n]*\n[^\n]*\*/\n#include "aminds/am_line_profile\.h"\n', "", BUS_CUR)
    t_ = "\n".join(l for l in t_.split("\n") if l.strip() not in MACROS_OFF)
    if t_ != bb.decode("utf-8", errors="replace"):
        bad.append("src/machine/am_bus.c without the include (and its two comment lines) and the four invocations is not the base file")
    rem, add = diff_lines(bb, BUS_P)
    if rem:
        bad.append("src/machine/am_bus.c has %d removed line(s), e.g. %r" % (len(rem), rem[0][:60]))
for p in ("src/hal/rpi4/guest.c", "src/hal/rpi4/smp_bar.c"):
    bb = git_show(p)
    if bb is None:
        bad.append("%s: no base content" % p); continue
    now = read(os.path.join(ROOT, p))
    if strip_block(now, "AMINDS_LINE_PROFILE") != bb.decode("utf-8", errors="replace"):
        bad.append("%s with its #ifdef AMINDS_LINE_PROFILE blocks deleted is not the base file" % p)
    rem, add = diff_lines(bb, os.path.join(ROOT, p))
    if rem:
        bad.append("%s has %d removed line(s), e.g. %r" % (p, len(rem), rem[0][:60]))
bb = git_show("src/hal/rpi4/CMakeLists.txt")
if bb is None:
    bad.append("no base content for the board CMakeLists.txt")
else:
    cmu = unflip("src/hal/rpi4/CMakeLists.txt")      # R0539 (ADR-0078 D7, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the file as it was before the flip's declared hunks
    if cmu is None:
        bad.append("src/hal/rpi4/CMakeLists.txt: R0539's declared hunks do not reverse-apply"); cmu = CM_P
    rem, add = diff_lines(bb, cmu)
    if rem:
        bad.append("src/hal/rpi4/CMakeLists.txt has %d removed line(s), e.g. %r" % (len(rem), rem[0][:60]))
    L_ = read(cmu).split("\n")
    rng5, st5 = [], []
    for n, l in enumerate(L_, 1):
        s_ = re.sub(r"#.*$", "", l).strip()
        if re.match(r"if\s*\(", s_):
            st5.append((n, "AMINDS_LINE_PROFILE" in s_))
        elif re.match(r"endif\s*\(", s_) and st5:
            a5, isb = st5.pop()
            if isb:
                rng5.append((a5, n))
    for n, l in add:
        s_ = l.strip()
        if not s_ or s_.startswith("#") or s_.startswith("option(AMINDS_LINE_PROFILE ") or s_.startswith('message(STATUS "R0537 ') or any(a5 <= n <= b5 for a5, b5 in rng5):
            continue
        bad.append("CMakeLists.txt line %d added outside the option's blocks: %r" % (n, s_[:70]))
rule("LP5", not bad, "am_bus.c minus the include with its two comment lines and the four invocations is the base file byte for byte; guest.c and smp_bar.c minus their "
     "#ifdef AMINDS_LINE_PROFILE blocks are the base files byte for byte (base %s); none of the three has a removed line; every added CMake line is a comment, a "
     "blank, the option, its status message or inside an if(... AMINDS_LINE_PROFILE ...) block" % BASE[:8] if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP6
bad = []
lt = run(["git", "-C", GITR, "ls-tree", "-r", BASE, "--", "src/machine", "include/aminds", "reference"]).stdout.splitlines()
baseblobs = {l.split("\t", 1)[1]: l.split()[2] for l in lt if "\t" in l}
nowfiles = []
for top in ("src/machine", "include/aminds", "reference"):
    for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
        nowfiles += [os.path.relpath(os.path.join(dp, f), ROOT) for f in fn]
if not nowfiles:
    bad.append("src/machine, include/aminds and reference are absent from the tree checked")
else:
    hob = run(["git", "hash-object", "--no-filters"] + [os.path.join(ROOT, f) for f in nowfiles]).stdout.split()
    nowblobs = dict(zip(nowfiles, hob))
    changed = sorted(k for k in set(nowblobs) | set(baseblobs) if nowblobs.get(k) != baseblobs.get(k))
    if changed != ["include/aminds/am_line_profile.h", "src/machine/am_bus.c"]:
        bad.append("the files under src/machine, include/aminds, reference that differ from the base are %s, want exactly include/aminds/am_line_profile.h and src/machine/am_bus.c" % changed)
bb = git_show("src/machine/am_bus.c")
if bb is not None:
    rem, add = diff_lines(bb, BUS_P)
    if rem or len(add) != 7:
        bad.append("am_bus.c: %d removed, %d added line(s) (want 0 and 7)" % (len(rem), len(add)))
    else:
        txt = [l.strip() for n, l in add]
        want7 = ['#include "aminds/am_line_profile.h"'] + MACROS_OFF
        if sorted(t for t in txt if not t.startswith("/*") and not t.startswith("*")) != sorted(want7) or sum(1 for t in txt if t.startswith("/*") or t.startswith("*")) != 2:
            bad.append("the seven added lines of am_bus.c are not the include, its two comment lines and the four invocations: %r" % [t[:40] for t in txt])
rule("LP6", not bad, "git diff against the base: the files under src/machine, include/aminds and reference that differ are exactly include/aminds/am_line_profile.h (new) and "
     "src/machine/am_bus.c; the diff of am_bus.c has exactly seven added lines and none removed - the include, its two comment lines and the four invocations" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP7
bad = []
if sorted(inc(LPC)) != sorted(["stdint.h", "stddef.h", "uart0.h", "am_pmu_rpi4.h", "smp_lprof.h"]):
    bad.append("smp_lprof.c includes %s" % inc(LPC))
if sorted(inc(LPH)) != sorted(["stdint.h", "aminds/am_line_profile.h", "aminds/am_display_sink.h"]):
    bad.append("smp_lprof.h includes %s" % inc(LPH))
PAT = None
for l in read(os.path.join(ROOT, "tests/check_pmu_confinement.sh")).splitlines():
    m = re.match(r"^PAT='([^']+)'", l)
    if m:
        PAT = re.compile(m.group(1), re.I)
if PAT is None:
    bad.append("tests/check_pmu_confinement.sh has no PAT")
PROT = ["pa", "pa_n", "pa_digest", "den_serial", "den_recs", "den_open", "bus", "fields_closed"]
for f, t in (("smp_lprof.c", LPC), ("smp_lprof.h", LPH)):
    if PAT is not None and PAT.search(t):
        bad.append("%s names the PMU register %r" % (f, PAT.search(t).group(0)))
    for w_ in PROT:
        if re.search(r"\b%s\b" % w_, t):
            bad.append("%s names %s" % (f, w_))
    if re.search(r"\bm\s*->", t):
        bad.append("%s names 'm->'" % f)
pmu_calls = set(re.findall(r"\bam_pmu_rpi4_(\w+)\s*\(", LPC))
if pmu_calls != {"cycles_sync"}:
    bad.append("smp_lprof.c calls the PMU functions %s, want only am_pmu_rpi4_cycles_sync" % sorted(pmu_calls))
rule("LP7", not bad, "smp_lprof.c includes exactly <stdint.h> <stddef.h> \"uart0.h\" \"am_pmu_rpi4.h\" \"smp_lprof.h\"; smp_lprof.h exactly <stdint.h> \"aminds/am_line_profile.h\" "
     "\"aminds/am_display_sink.h\"; neither names a register of the PMU guard's pattern, any of %s or 'm->'; am_pmu_rpi4_cycles_sync is the only PMU function called" % " ".join(PROT)
     if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP8, LP13: the objects
OBJC = os.path.join(tmpd, "smp_lprof.c.obj")
OBJ_WHY = ""
ELF = None
OBJ_FAIL = ""
if BDIR:
    d = os.path.join(BDIR, "CMakeFiles/aminds_rpi4_boot.dir")
    OBJC = os.path.join(d, "smp_lprof.c.obj")
    ELF = os.path.join(BDIR, "aminds_rpi4_boot.elf")
    fm = os.path.join(d, "flags.make")
    if not HAVE_CROSS or not os.path.exists(OBJC) or not os.path.exists(ELF) or not os.path.exists(fm):
        OBJ_WHY = "LP_BUILD_DIR=%s lacks smp_lprof.c.obj, the ELF or flags.make, or there is no cross toolchain" % BDIR
        OBJC, ELF = None, None
    elif "AMINDS_LINE_PROFILE" not in read(fm):
        OBJ_FAIL = "LP_BUILD_DIR=%s is not a K-LP build (its flags.make does not define AMINDS_LINE_PROFILE)" % BDIR
    OBJ_SRC = "the real K-LP build %s" % BDIR
elif HAVE_CROSS:
    r = run([GCC, "-c", "-O3", "-mcpu=cortex-a72", "-fno-lto", "-ffreestanding", "-fno-builtin", "-mgeneral-regs-only", "-std=gnu17", "-Wall", "-Wextra", "-Werror",
             "-I", SRC, "-I", os.path.join(ROOT, "include"), "-DAMINDS_SMP=1", "-DAMINDS_SMP_BARRIER=1", "-DAMINDS_LINE_PROFILE=1", "-DAM_LINE_PROFILE=1",
             "-o", OBJC, os.path.join(SRC, "smp_lprof.c")])
    if r.returncode != 0:
        OBJ_FAIL = "smp_lprof.c does not compile with the project's flags: %s" % r.stderr.strip()[:300]
    OBJ_SRC = "smp_lprof.c compiled here with the project's flags (no LP_BUILD_DIR: no linked ELF)"
else:
    OBJ_WHY = "no cross toolchain at %s" % TCB
    OBJ_SRC = "none"
print("  object source: %s" % (OBJ_SRC if not OBJ_WHY else OBJ_WHY))

bad = [OBJ_FAIL] if OBJ_FAIL else []
FORB = re.compile(r"^(ldxr\w*|ldaxr\w*|ldxp|ldaxp|stxr\w*|stlxr\w*|stxp|stlxp|ldadd\w*|ldclr\w*|ldeor\w*|ldset\w*|cas\w*|swp\w*|sev|sevl|wfe|wfi|svc|hvc|smc|msr|mrs)$")
msg8 = ""
if OBJ_WHY:
    skip("LP8 (object)", OBJ_WHY)
elif not OBJ_FAIL:
    out = run([OBJDUMP, "-dr", OBJC]).stdout
    seen = set()
    for l in out.splitlines():
        m = re.match(r"^\s*[0-9a-f]+:\s+[0-9a-f]{8}\s+(\S+)", l)
        if m and FORB.match(m.group(1)):
            bad.append("object: '%s'" % l.strip()[:60])
        if m:
            seen.add(m.group(1))
    und = sorted(l.split()[-1] for l in run([NM, "-u", OBJC]).stdout.splitlines() if l.strip())
    if und != ["am_pmu_rpi4_cycles_sync", "memset", "uart0_puts", "uart0_tx_flush"]:
        bad.append("object: undefined symbols %s" % und)
    bss = sorted(l.split()[-1] for l in run([NM, "--defined-only", OBJC]).stdout.splitlines() if len(l.split()) == 3 and l.split()[1] in "bB")
    if bss != sorted(["g_lp", "g_pend", "g_win", "g_lp_disp"]):
        bad.append("object: .bss symbols %s, want exactly g_lp g_pend g_win g_lp_disp" % bss)
    msg8 = "smp_lprof.c.obj: no exclusive or atomic instruction, no sev/wfe/wfi/svc/hvc/smc/msr/mrs; undefined symbols exactly am_pmu_rpi4_cycles_sync, memset, uart0_puts, uart0_tx_flush; .bss symbols exactly g_lp, g_pend, g_win, g_lp_disp"
if not OBJ_WHY:
    rule("LP8", not bad, msg8 if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP9
bad = []


def fbody(name):
    b_ = LPCF.get(name)
    if b_ is None:
        bad.append("smp_lprof.c has no function %s" % name)
        return ""
    return norm(b_)


b_ = fbody("am_lprof_den_begin")
if not b_.endswith("g_lp.tb = lp_cyc();"):
    bad.append("am_lprof_den_begin's last statement is not 'g_lp.tb = lp_cyc();'")
b_ = fbody("am_lprof_den_end")
if not b_.startswith("const uint64_t te = lp_cyc();"):
    bad.append("am_lprof_den_end's first statement is not 'const uint64_t te = lp_cyc();'")
b_ = fbody("am_lprof_span_begin")
if not b_.endswith("g_lp.t_span[kind] = lp_cyc();"):
    bad.append("am_lprof_span_begin's last statement is not 'g_lp.t_span[kind] = lp_cyc();'")
b_ = fbody("am_lprof_span_end")
if not b_.startswith("const uint64_t t = lp_cyc();"):
    bad.append("am_lprof_span_end's first statement is not 'const uint64_t t = lp_cyc();'")
callers = sorted(f for f, body in LPCF.items() if re.search(r"\blp_cyc\s*\(\s*\)", body))
want_c = sorted(["am_lprof_den_begin", "am_lprof_den_end", "am_lprof_span_begin", "am_lprof_span_end", "smp_lprof_calibrate"])
if callers != want_c:
    bad.append("lp_cyc() is called from %s, want exactly %s" % (callers, want_c))
for f, want_n in (("am_lprof_den_begin", 1), ("am_lprof_den_end", 1), ("am_lprof_span_begin", 1), ("am_lprof_span_end", 1)):
    if len(re.findall(r"\blp_cyc\s*\(\s*\)", LPCF.get(f, ""))) != want_n:
        bad.append("%s reads the counter %d times (want %d)" % (f, len(re.findall(r"\blp_cyc\s*\(\s*\)", LPCF.get(f, ""))), want_n))
rule("LP9", not bad, "am_lprof_den_begin's last statement is 'g_lp.tb = lp_cyc();', am_lprof_den_end's first 'const uint64_t te = lp_cyc();', am_lprof_span_begin's last "
     "'g_lp.t_span[kind] = lp_cyc();', am_lprof_span_end's first 'const uint64_t t = lp_cyc();'; lp_cyc() is called nowhere else but in those four and in "
     "smp_lprof_calibrate" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP10
bad = []
GR = read(os.path.join(HOSTD, "check_log_grammar.sh"))
defs = {m.group(1): int(m.group(2)) for m in re.finditer(r"(?m)^\s*#\s*define\s+(LP_\w+)\s+(\d+)u?\b", LPH)}
need = ["LP_SPAN_PAULA", "LP_NCLS", "LP_OFF_CLASSES", "LP_E_LO", "LP_E_SH", "LP_E_NB", "LP_M_SH", "LP_M_NB", "LP_NG"]
for k in need:
    if k not in defs:
        bad.append("smp_lprof.h does not define %s" % k)
sa = re.findall(r"_Static_assert\s*\(((?:[^;])*?),\s*\"", LPH)
sa = [norm(x) for x in sa]
if "LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA" not in sa:
    bad.append("smp_lprof.h has no _Static_assert of LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA")
if "((LP_E_NB << LP_E_SH) - LP_E_LO) == 16384u" not in sa:
    bad.append("smp_lprof.h has no _Static_assert of the e range ((LP_E_NB << LP_E_SH) - LP_E_LO) == 16384u")
if "(LP_M_NB << LP_M_SH) == 131072u" not in sa:
    bad.append("smp_lprof.h has no _Static_assert of the marginal range (LP_M_NB << LP_M_SH) == 131072u")
if all(k in defs for k in need):
    if ((defs["LP_E_NB"] << defs["LP_E_SH"]) - defs["LP_E_LO"]) != 16384:
        bad.append("the e range is %d, want 16384: (LP_E_NB << LP_E_SH) - LP_E_LO" % ((defs["LP_E_NB"] << defs["LP_E_SH"]) - defs["LP_E_LO"]))
    if (defs["LP_M_NB"] << defs["LP_M_SH"]) != 131072:
        bad.append("the marginal range is %d, want 131072" % (defs["LP_M_NB"] << defs["LP_M_SH"]))
    if defs["LP_NCLS"] != 4 or defs["LP_OFF_CLASSES"] != 2:
        bad.append("LP_NCLS = %d, LP_OFF_CLASSES = %d, want 4 and 2 (the schedule's classes A, B, 1, 3; A and B the OFF classes)" % (defs["LP_NCLS"], defs["LP_OFF_CLASSES"]))
    if defs["LP_SPAN_PAULA"] != 0:
        bad.append("LP_SPAN_PAULA = %d, want 0" % defs["LP_SPAN_PAULA"])
k_ = BARC.find("BAR_NCLS == LP_NCLS")
if k_ < 0 or "BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u" not in norm(BARC[k_:k_ + 200]):
    bad.append("smp_bar.c has no _Static_assert of 'BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u'")
elif cond_stack(BARC, k_) != ["#ifdef AMINDS_LINE_PROFILE"]:
    bad.append("smp_bar.c's class assertion is not inside a lone '#ifdef AMINDS_LINE_PROFILE' (%s)" % cond_stack(BARC, k_))
cal = LPCF.get("smp_lprof_calibrate", "")
k1 = cal.find('"\\n[LP] begin elo=-"')
k2 = cal.find('uart0_puts("\\n");', k1) if k1 >= 0 else -1
if k1 < 0 or k2 < 0:
    bad.append("smp_lprof_calibrate does not print the [LP] begin line")
else:
    seg = cal[k1:k2]
    for need_ in ("lp_put_dec(LP_E_LO)", 'lp_put_kv(" esh=", LP_E_SH)', 'lp_put_kv(" enb=", LP_E_NB)', 'lp_put_kv(" msh=", LP_M_SH)', 'lp_put_kv(" mnb=", LP_M_NB)',
                  'lp_put_kv(" groups=", LP_NG)'):
        if need_ not in seg:
            bad.append("the [LP] begin line lacks %s" % need_)
    leftover = re.sub(r"[A-Za-z_]\w*", "", re.sub(r'"(?:[^"\\]|\\.)*"', "", seg))
    if re.search(r"\d", leftover):
        bad.append("the [LP] begin line has a numeric literal: %r" % leftover.strip()[:40])
m2 = re.search(r"elo=-(\d+) esh=(\d+) enb=(\d+) msh=(\d+) mnb=(\d+) groups=(\d+)", GR)
if not m2:
    bad.append("check_log_grammar.sh has no L2 with elo/esh/enb/msh/mnb/groups")
elif all(k in defs for k in need):
    got_ = tuple(int(x) for x in m2.groups())
    want_ = (defs["LP_E_LO"], defs["LP_E_SH"], defs["LP_E_NB"], defs["LP_M_SH"], defs["LP_M_NB"], defs["LP_NG"])
    if got_ != want_:
        bad.append("the grammar's L2 carries %s, the macros are %s" % (got_, want_))
rule("LP10", not bad, "smp_lprof.h holds the _Static_asserts of LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA, the e range (== 16384) and the marginal range (== 131072), and their values hold; "
     "smp_bar.c holds, inside #ifdef AMINDS_LINE_PROFILE, the assertion of BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u; the [LP] begin line is "
     "built from LP_E_LO LP_E_SH LP_E_NB LP_M_SH LP_M_NB LP_NG with no numeric literal; the grammar's L2 carries the same numbers" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP11
bad = []
gk = norm(functions(GUEST).get("guest_run_kickstart", ""))
LPN = re.compile(r"\b(smp_lprof_\w+|am_lprof_\w+|LP_\w+)")
gnames = sorted(set(LPN.findall(GUEST)))
if gnames != sorted(["smp_lprof_wrap_display", "am_lprof_span_begin", "am_lprof_span_end", "LP_SPAN_DRAIN", "smp_lprof_after_status"]):
    bad.append("guest.c names %s" % gnames)
if MAINC and LPN.search(MAINC):
    bad.append("main.c names %s" % sorted(set(LPN.findall(MAINC))))


def lone(text, needle):
    """Offsets of needle in text (comments already stripped)."""
    return [m.start() for m in re.finditer(re.escape(needle), text)]


def own_ifdef(text, pos):
    st_ = cond_stack(text, pos)
    return bool(st_) and st_[-1] == "#ifdef AMINDS_LINE_PROFILE"


gb_start = GUEST.find("guest_run_kickstart(")
gfun = functions(GUEST).get("guest_run_kickstart")
if gfun is None:
    bad.append("guest.c has no guest_run_kickstart")
else:
    off0 = GUEST.find(gfun)
    w = lone(gfun, "smp_lprof_wrap_display(")
    pa = lone(gfun, "smp_bar_part_a(pmu_ok);")
    at = lone(gfun, "am_machine_attach_display_sink(")
    if len(w) != 1 or len(pa) != 1 or not at or not (pa[0] < w[0] < at[0]):
        bad.append("smp_lprof_wrap_display( is not once in guest_run_kickstart after smp_bar_part_a(pmu_ok); and before the first am_machine_attach_display_sink(")
    elif not own_ifdef(GUEST, off0 + w[0]):
        bad.append("smp_lprof_wrap_display( is not in its own #ifdef AMINDS_LINE_PROFILE")
    for tok in ("am_lprof_span_begin(LP_SPAN_DRAIN);", "am_lprof_span_end(LP_SPAN_DRAIN);"):
        p_ = lone(gfun, tok)
        if len(p_) != 1:
            bad.append("%s occurs %d times in guest_run_kickstart (want 1)" % (tok, len(p_)))
        elif not own_ifdef(GUEST, off0 + p_[0]):
            bad.append("%s is not in its own #ifdef AMINDS_LINE_PROFILE" % tok)
    if len(lone(gfun, "drain(drain_ctx);")) != 1:
        bad.append("guest_run_kickstart does not hold exactly one drain(drain_ctx);")
    if not re.search(r"am_lprof_span_begin\(LP_SPAN_DRAIN\);\s*(?:#\s*endif\s*)drain\(drain_ctx\);\s*(?:#\s*ifdef AMINDS_LINE_PROFILE\s*)am_lprof_span_end\(LP_SPAN_DRAIN\);", gfun):
        bad.append("the drain span is not 'span_begin; drain(drain_ctx); span_end;' directly around the one drain call")
    if not re.search(r'uart0_puts\("\\n"\);\s*#\s*ifdef AMINDS_LINE_PROFILE\s*smp_lprof_after_status\([^;]*\);\s*#\s*endif\s*next_status \+= KS_STATUS_CCK;', gfun):
        bad.append("smp_lprof_after_status( is not directly after the status line's uart0_puts(\"\\n\"); and before next_status += KS_STATUS_CCK;")
    if len(lone(gfun, "smp_lprof_after_status(")) != 1:
        bad.append("smp_lprof_after_status( occurs %d times" % len(lone(gfun, "smp_lprof_after_status(")))
bnames = sorted(set(LPN.findall(BARC)))
if bnames != sorted(["smp_lprof_calibrate", "smp_lprof_field", "smp_lprof_status_field", "LP_NCLS", "LP_OFF_CLASSES"]):
    bad.append("smp_bar.c names %s" % bnames)
bf = functions(BARC)
if BARC.count("smp_lprof_calibrate(") != 2:
    bad.append("smp_lprof_calibrate( occurs %d times in smp_bar.c (want 2)" % BARC.count("smp_lprof_calibrate("))
else:
    pa_ = norm(bf.get("smp_bar_part_a", ""))
    if not re.search(r'uart0_puts\("\\n"\); #ifdef AMINDS_LINE_PROFILE smp_lprof_calibrate\(0\); #endif return;', pa_):
        bad.append("smp_lprof_calibrate(0) is not directly before the return of smp_bar_part_a's void path")
    if not re.search(r'uart0_tx_flush\(\); #ifdef AMINDS_LINE_PROFILE smp_lprof_calibrate\(g_bar.b_on\); #endif$', pa_):
        bad.append("smp_lprof_calibrate(g_bar.b_on) is not the last statement of smp_bar_part_a")
bb_ = norm(bf.get("smp_bar_boundary", ""))
if BARC.count("smp_lprof_field(cls, lp_counted)") != 1 or BARC.count("smp_lprof_field(") != 1:
    bad.append("smp_lprof_field( is not called exactly once, as smp_lprof_field(cls, lp_counted)")
if BARC.count("lp_counted = 1u;") != 1:
    bad.append("lp_counted = 1u; occurs %d times (want 1)" % BARC.count("lp_counted = 1u;"))
m_ = re.search(r"if \(is_field\) \{.*?if \(g_bar\.have_field && g_bar\.taint == 0u && serial > g_bar\.serial_prev_field && s > g_bar\.s_prev\) \{ #ifdef AMINDS_LINE_PROFILE lp_counted = 1u; #endif "
               r"(?P<blk>.*?) \} #ifdef AMINDS_LINE_PROFILE smp_lprof_field\(cls, lp_counted\);[^#]*#endif g_bar\.have_field = 1;", bb_)
if not m_:
    bad.append("smp_bar_boundary: 'lp_counted = 1u;' is not the first statement of R0536's counted block, or smp_lprof_field(cls, lp_counted) does not follow that block directly")
elif "lp_counted" in m_.group("blk") or "smp_lprof" in m_.group("blk"):
    bad.append("the counted block holds more of the profile than the one assignment")
if "unsigned lp_counted = 0u;" not in bb_:
    bad.append("smp_bar_boundary does not declare 'unsigned lp_counted = 0u;'")
if BARC.count("smp_lprof_status_field()") != 2:
    bad.append("smp_lprof_status_field() occurs %d times in smp_bar.c (want 2)" % BARC.count("smp_lprof_status_field()"))
else:
    sf = norm(bf.get("smp_bar_status_field", ""))
    if not re.search(r'uart0_puts\(" bar=void"\); #ifdef AMINDS_LINE_PROFILE smp_lprof_status_field\(\);\s*#endif return;', sf):
        bad.append("smp_lprof_status_field() is not directly after the ' bar=void' print, before the return")
    if not re.search(r'bar_put_hex\(g_bar\.dead, 1\); #ifdef AMINDS_LINE_PROFILE smp_lprof_status_field\(\);\s*#endif bar_window_reset\(\);', sf):
        bad.append("smp_lprof_status_field() is not directly after ' dead=' and before bar_window_reset();")
rule("LP11", not bad, "guest.c: smp_lprof_wrap_display( once, in guest_run_kickstart after smp_bar_part_a(pmu_ok); and before the first am_machine_attach_display_sink(; the drain "
     "span directly around the one drain(drain_ctx);; smp_lprof_after_status( directly after the status line's newline and before next_status += KS_STATUS_CCK;, each in its own "
     "#ifdef AMINDS_LINE_PROFILE. smp_bar.c: smp_lprof_calibrate( twice (0 on the void path, g_bar.b_on at the end of Part A), smp_lprof_field(cls, lp_counted) once after R0536's "
     "counted block, lp_counted = 1u; once and only in that block, smp_lprof_status_field() twice (the bar=void branch, the end before bar_window_reset();). No other smp_lprof_, "
     "am_lprof_ or LP_ name in guest.c, main.c, smp_bar.c" if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP12
bad = []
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
    for m in re.finditer(r"\b(uart0_puts|lp_put_kv|lp_put_cs)\s*\(", LPC):
        if re.match(r"\s*(?:const|unsigned|int|char|void|uint64_t)\b", LPC[m.end():]):
            continue                                      # a definition's parameter list
        d_, j = 1, m.end()
        while j < len(LPC) and d_:
            d_ += {"(": 1, ")": -1}.get(LPC[j], 0)
            if LPC[j] == '"':
                k_ = j + 1
                while LPC[k_] != '"':
                    k_ += 2 if LPC[k_] == "\\" else 1
                lits.append(LPC[j + 1:k_].encode().decode("unicode_escape"))
                j = k_
            j += 1
    for L in lits:
        if L not in TOK:
            bad.append("the literal %r is not in the grammar's token table" % L)
if TOK is not None and not lits:
    bad.append("smp_lprof.c passes no string literal to uart0_puts / lp_put_kv / lp_put_cs (the rule cannot be read)")
rule("LP12", not bad, "every one of the %d string literals smp_lprof.c passes to uart0_puts, lp_put_kv or lp_put_cs is in check_log_grammar.sh's token table" % len(lits) if not bad else "; ".join(bad[:5]))

# ---------------------------------------------------------------- LP13
bad = []
if OBJ_WHY:
    skip("LP13 (object)", OBJ_WHY)
elif not BDIR:
    skip("LP13 (ELF)", "no LP_BUILD_DIR: the rule reads the linked, LTO-inlined K-LP ELF (who calls the stamps), which this run does not have - Gate 4 accepts no SKIP")
elif OBJ_FAIL:
    rule("LP13", False, OBJ_FAIL)
else:
    dis = run([OBJDUMP, "-d", ELF]).stdout
    own = set(l.split()[-1] for l in run([NM, "--defined-only", OBJC]).stdout.splitlines() if re.match(r"^[0-9a-f]+ [TtWw] ", l))
    body, cur = {}, None
    for l in dis.splitlines():
        m = re.match(r"^[0-9a-f]+ <(.+)>:", l)
        if m:
            cur = m.group(1); body[cur] = []; continue
        if cur and re.match(r"^\s+[0-9a-f]+:\t", l):
            body[cur].append(l)
    base_ = lambda f: re.sub(r"(\.(lto_priv|part|isra|constprop|cold)\.[0-9]+)+$", "", f)

    def writes_w0(ins):
        m = re.match(r"\s+[0-9a-f]+:\t[0-9a-f]+ \t(\w+)\s+([wx]\d+|sp)\b", ins)
        return bool(m) and m.group(2) in ("w0", "x0") and m.group(1) not in ("cmp", "cmn", "tst", "str", "stp", "strb", "strh", "stur")

    cl = {}
    for f, ins in body.items():
        if base_(f) in own:
            continue
        for i, l in enumerate(ins):
            m = re.search(r"\t(bl|b)\s+[0-9a-f]+ <(am_lprof_\w+)>", l)
            if not m:
                continue
            cl.setdefault(m.group(2), {}).setdefault(base_(f), []).append(m.group(1))
            if m.group(2).startswith("am_lprof_span_"):
                k = None
                for j in range(i - 1, -1, -1):
                    if writes_w0(ins[j]):
                        mm = re.search(r"\tmov\s+w0, #(0x[0-9a-f]+|\d+)\b", ins[j]); k = int(mm.group(1), 0) if mm else None
                        break
                if k not in (0, 1, 2):
                    bad.append("%s: %s is not preceded by a constant kind 0, 1 or 2 (the nearest write of w0 gives %r)" % (f, m.group(2), k))
    want = {"am_lprof_den_begin": {"bus_den_process"}, "am_lprof_den_end": {"bus_den_process"},
            "am_lprof_span_begin": {"bus_pa_through", "kernel_main"}, "am_lprof_span_end": {"bus_pa_through", "kernel_main"}}
    found = []
    for e in sorted(set(want) | set(cl)):
        got = set(cl.get(e, {}))
        if got != want.get(e, set()):
            bad.append("%s is called (bl or tail b) from %s, want exactly %s" % (e, sorted(got), sorted(want.get(e, set()))))
        found.append("%s <- %s" % (e, ",".join(sorted(got))))
    rule("LP13", not bad, "in the K-LP ELF, among the functions not defined by smp_lprof.c.obj, the callers (bl or tail b) of the stamps are exactly: " + "; ".join(found) +
         "; every am_lprof_span_* branch has a constant kind 0, 1 or 2" if not bad else "; ".join(bad[:5]))

shutil.rmtree(tmpd, ignore_errors=True)
fails = sum(1 for r_ in results if not r_)
print("%d rule(s) checked, %d failed" % (len(results), fails))
sys.exit(1 if fails else 0)
PYEOF
