#!/usr/bin/env python3
# R0583 STRUCTURE CHECKS (specs/neon_paths.md revision 4, NP-5.8, NP-6, NP-10.4; ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico
# (Recommended)"). Model in force: Opus 5.5 (gate-new-mechanism-implementation). Gate 3, 2026-12-08.
#
#   python3 -I -B check_r0583_structure.py [--root DIR] [--den-s FILE] [--pa-s FILE] [--permit FILE] [--check-script FILE]
#
# One line per rule, [PASS] / [FAIL]; exit 1 on any failure, 2 on a usage or tool error. The overrides let the mutant runner
# (mutate_r0583_structure.sh) feed a mutated copy of one file and require its named rule to fail.
#
#   N1 T-OBJ (objects): each kernel .S assembled by THIS host's gcc holds exactly ONE global symbol, a FUNC with st_size > 0 and the kernel's
#      name; its allocated sections are .text and .rodata only (.data / .bss present only empty); no COMMON and no undefined symbol (a leaf:
#      it references nothing). Under the board toolchain too when it is installed, and the two assemblers' .text and .rodata are
#      BYTE-IDENTICAL (NP-5.1 (ii): the host runs the board's own instructions).                                                  [MS23]
#   N2 T-OBJ (text): the .S code holds no callee-saved operand (v8-v15, q/d/s/h/b8-15); the whole .S text, comments included, names no
#      state member; no .equ / .set / #define / .data / .bss / .comm / .lcomm / .global other than the one; the layout header (and for
#      Paula am_pa_coef.h) is #included and every AM_* macro the .S uses is defined there.                                        [MS24]
#   N3 T-ALLOW: each assembled kernel's FP/SIMD instructions (tools/rpi4_fpsimd_filter.sh's own rule) as (mnemonic, shape) EQUAL its block
#      of tools/rpi4_fpsimd_permitted.txt, both ways; every row's DDI 0487 M.d section(s) are in the committed excerpt and hold no FPSR,
#      FPCR, FPRounding*, FPProcess*, FPDefaultNaN*, FPUnpack*, FPStatus* or QC token.                                       [MP15, MS13, MS18]
#   N4 the banner token: outside CMake comment lines, " simd=neon" appears in src/ and include/ exactly once, on the board CMake's
#      string(APPEND _img_cfg ...) line under if(R0583_SIMD_NEON).                                                                [MS9b]
#   N5 the root CMakeLists.txt: AM_SIMD_NEON is never an add_compile_definitions (NP-2.2, NP-5.4); the two .S are added to aminds_machine
#      only under if(AMINDS_SIMD_NEON), before R0541's get_target_property; the definitions loop gives AM_SIMD_NEON PRIVATE to every target
#      that assembles a kernel.
#   N6 the layout headers and am_pa_coef.h: am_denise.c / am_paula.c include the layout header only under #ifdef AM_SIMD_NEON; am_pa_coef.h's
#      thirteen numbers and AUD_FLT_Q / AUD_FLT_SHIFT equal R0498's literals as they stood in am_paula.c at the base 67965c5d.
#   N7 moved verbatim: den_spr_step_scalar's body is STEP 1 and STEP 2 of den_sprites at the base, byte for byte; pa_tap_scalar's statements
#      are the TAP branch's at the base (the locals and the stage, mix and filter calls, in order).
#   N8 the boot-image check holds the ten numbered permit controls (4)-(13), each with its pbad text; the old rule's text is intact (the
#      strings tests/check_smp_flip.sh F6 requires, "the FP/SIMD scan is broken" exactly 4 times, R0543 DC8).                    [MS7]
import argparse
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = "67965c5d"
TCB = os.environ.get("RPI4_TOOLCHAIN_BIN", os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"))
MEMBERS = r"\b(spr_(?:pos|ctl|data|datb|armed|sr_a|sr_b|sr_left|out)|aud_flt_(?:bq|op)|outsample|vol|den_spr_quiet|bplcon[0-9]|colour|ring_w|cursor)\b"
FORBID_TOK = re.compile(r"(?<![A-Za-z0-9_.])([vqdshb](?:8|9|1[0-5]))(?![0-9A-Za-z_])")
STATUS_TOK = re.compile(r"\b(FPSR|FPCR|FPRounding\w*|FPProcess\w*|FPDefaultNaN\w*|FPUnpack\w*|FPStatus\w*|QC)\b")

results = []


def rule(name, ok, text):
    results.append(ok)
    print("  [%s] %s %s" % ("PASS" if ok else "FAIL", name, text))


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S)
    return "\n".join(l.split("//")[0] for l in s.split("\n"))


def load_helper(root):
    spec = importlib.util.spec_from_file_location("r0583_permit", os.path.join(root, "tools", "rpi4_fpsimd_permit.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def assemble(cc, src, out, root, extra=()):
    r = sh([cc, "-c", *extra, "-I", os.path.join(root, "include"), "-I", os.path.join(root, "src", "machine"), src, "-o", out])
    return r.returncode == 0, r.stderr.strip()[:300]


def main():
    os.environ["LC_ALL"] = "C"
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.abspath(os.path.join(HERE, "..", "..", "..", "..")))
    ap.add_argument("--den-s")
    ap.add_argument("--pa-s")
    ap.add_argument("--permit")
    ap.add_argument("--check-script")
    a = ap.parse_args()
    root = a.root
    kern = {"am_den_spr_step_neon": a.den_s or os.path.join(root, "src/machine/am_den_neon.S"),
            "am_pa_tap_neon": a.pa_s or os.path.join(root, "src/machine/am_pa_neon.S")}
    hdr = {"am_den_spr_step_neon": ["am_den_neon_layout.h"], "am_pa_tap_neon": ["am_pa_neon_layout.h", "am_pa_coef.h"]}
    permit = a.permit or os.path.join(root, "tools/rpi4_fpsimd_permitted.txt")
    chk = a.check_script or os.path.join(root, "tools/check_rpi4_boot_image.sh")
    for t in ("gcc", "readelf", "objdump"):
        if shutil.which(t) is None:
            print("  [FAIL] the host tool %s is missing" % t)
            return 2
    W = tempfile.mkdtemp(prefix="r0583_struct.", dir=os.environ.get("TMPDIR"))
    try:
        helper = load_helper(root)
        print("=== R0583 structure checks N1-N8 (root %s) ===" % root)
        objs = {}
        # ---------------------------------------------------------------- N1
        bad = []
        board_cc = os.path.join(TCB, "aarch64-none-elf-gcc")
        board_objcopy = os.path.join(TCB, "aarch64-none-elf-objcopy")
        have_board = os.access(board_cc, os.X_OK)
        for sym, src in kern.items():
            o = os.path.join(W, sym + ".o")
            ok, err = assemble("gcc", src, o, root)
            if not ok:
                bad.append("%s does not assemble on the host: %s" % (os.path.basename(src), err))
                continue
            objs[sym] = o
            syms = sh(["readelf", "-sW", o]).stdout
            glob = [l.split() for l in syms.split("\n") if re.search(r"\sGLOBAL\s", l)]
            und = [l for l in syms.split("\n") if re.search(r"\sUND\s+\S", l)]
            com = [l for l in syms.split("\n") if re.search(r"\sCOM\s", l)]
            if len(glob) != 1 or glob[0][3] != "FUNC" or glob[0][7] != sym or int(glob[0][2], 0) <= 0:
                bad.append("%s: the global symbols are %r, want exactly one FUNC %s with a size" % (sym, [(g[3], g[7], g[2]) for g in glob], sym))
            if und:
                bad.append("%s: undefined symbol(s) %r (a kernel is a leaf and references nothing)" % (sym, [u.split()[-1] for u in und]))
            if com:
                bad.append("%s: COMMON symbol(s)" % sym)
            secs = sh(["readelf", "-SW", o]).stdout
            for m in re.finditer(r"\]\s+(\S+)\s+(\S+)\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+([A-Z]*)", secs):
                name, typ, size, flags = m.group(1), m.group(2), int(m.group(3), 16), m.group(4)
                if "A" in flags and name not in (".text", ".rodata") and not (name in (".data", ".bss") and size == 0):
                    bad.append("%s: an allocated section %s of %d bytes (only .text and .rodata)" % (sym, name, size))
            if have_board:
                ob = os.path.join(W, sym + ".board.o")
                okb, errb = assemble(board_cc, src, ob, root, ("-mcpu=cortex-a72", "-mgeneral-regs-only", "-ffreestanding", "-O3", "-flto",
                                                              "-DAMINDS_SMP=1", "-DAM_CORES", "-DAM_SIMD_NEON=1"))
                if not okb:
                    bad.append("%s does not assemble with the board toolchain: %s" % (os.path.basename(src), errb))
                else:
                    for sec in (".text", ".rodata"):
                        h = os.path.join(W, sym + ".h" + sec)
                        b = os.path.join(W, sym + ".b" + sec)
                        sh(["objcopy", "-O", "binary", "--only-section=" + sec, o, h])
                        sh([board_objcopy, "-O", "binary", "--only-section=" + sec, ob, b])
                        if open(h, "rb").read() != open(b, "rb").read():
                            bad.append("%s: the host's and the board's %s differ" % (sym, sec))
        rule("N1", not bad, ("T-OBJ: each kernel object one global FUNC with a size, .text/.rodata only, no COMMON, no undefined symbol; "
                             + ("host and board assemblers byte-identical in .text and .rodata" if have_board else "(board toolchain absent: host only)"))
             if not bad else "; ".join(bad))
        # ---------------------------------------------------------------- N2
        bad = []
        for sym, src in kern.items():
            raw = open(src, encoding="utf-8").read()
            code = strip_comments(raw)
            for m in FORBID_TOK.finditer(code):
                bad.append("%s: a callee-saved operand %s" % (os.path.basename(src), m.group(1)))
            for m in re.finditer(MEMBERS, raw):
                bad.append("%s: names the state member %s" % (os.path.basename(src), m.group(1)))
            for d in (r"^\s*\.equ\b", r"^\s*\.set\b", r"^\s*#\s*define\b", r"^\s*\.data\b", r"^\s*\.bss\b", r"^\s*\.comm\b", r"^\s*\.lcomm\b",
                      r"\.section\s+\.data", r"\.section\s+\.bss"):
                if re.search(d, code, re.M):
                    bad.append("%s: the directive %s" % (os.path.basename(src), d))
            globs = re.findall(r"^\s*\.glob(?:a)?l\s+(\S+)", code, re.M)
            if globs != [sym]:
                bad.append("%s: .global %r, want [%s]" % (os.path.basename(src), globs, sym))
            if not re.search(r"^\s*\.type\s+%s,\s*%%function" % sym, code, re.M) or not re.search(r"^\s*\.size\s+%s," % sym, code, re.M):
                bad.append("%s: .type %%function / .size missing" % os.path.basename(src))
            defined = set()
            for h in hdr[sym]:
                if not re.search(r'^#include "%s"' % re.escape(h), raw, re.M):
                    bad.append("%s: does not #include %s" % (os.path.basename(src), h))
                hp = os.path.join(root, "src/machine", h)
                if os.path.isfile(hp):
                    defined |= set(re.findall(r"^#define\s+(\w+)", open(hp).read(), re.M))
            for u in set(re.findall(r"\b(AM_[A-Z0-9_]+|AUD_FLT_[A-Z]+)\b", code)):
                if u not in defined:
                    bad.append("%s: uses %s, which its headers do not define" % (os.path.basename(src), u))
        rule("N2", not bad, "T-OBJ text: no callee-saved operand, no state member named, no data directive, one .global, every number from the headers"
             if not bad else "; ".join(sorted(set(bad))))
        # ---------------------------------------------------------------- N3
        bad = []
        blocks, errs = helper.load_permit(permit)
        bad += errs
        filt = os.path.join(root, "tools", "rpi4_fpsimd_filter.sh")
        exc = open(os.path.join(root, "releases/R0583_NEON_Paths/docs/gate1/sources/ddi0487_md_c7_allowlist_excerpts_r0583.txt"), encoding="utf-8").read()
        sections = {}
        for part in re.split(r"\n=+\n", exc)[1:]:
            m = re.match(r"(C7\.2\.\d+)\s", part)
            if m:
                sections[m.group(1)] = part
        rows_text = [l for l in open(permit, encoding="utf-8").read().split("\n") if l and not l.startswith("#") and not l.startswith("symbol ")]
        for l in rows_text:
            f = l.split("\t")
            for s in (f[2].split(";") if len(f) > 2 else []):
                s = s.strip()
                if s not in sections:
                    bad.append("row %r: section %s is not in the committed excerpt" % (l[:40], s))
                elif STATUS_TOK.search(sections[s]):
                    bad.append("row %r: section %s names %s (an FP status access)" % (l[:40], s, STATUS_TOK.search(sections[s]).group(1)))
        counts = {}
        for sym, o in objs.items():
            dis = sh(["objdump", "-d", o]).stdout
            out = sh(["bash", filt], input=dis).stdout
            got = set()
            n = 0
            for line in out.split("\n"):
                if not line.strip():
                    continue
                f = line.split("\t")
                got.add((f[0].strip(), helper.shape(f[1] if len(f) > 1 else "")))
                n += 1
            counts[sym] = (n, len(got))
            want = blocks.get(sym, set())
            for x in sorted(got - want):
                bad.append("%s assembles (%s, %s), which is not on its list" % (sym, x[0], x[1]))
            for x in sorted(want - got):
                bad.append("%s's list holds (%s, %s), which the .S does not assemble to (the list is the written .S, NP-5.8 (e))" % (sym, x[0], x[1]))
        for sym in blocks:
            if sym not in kern:
                bad.append("the list names %s, which is not a kernel of this release" % sym)
        rule("N3", not bad, "T-ALLOW: the assembled kernels' FP/SIMD instructions equal their lists both ways (%s); every row's page committed, "
             "no FP status token" % ", ".join("%s %d instructions, %d rows" % (k, v[0], v[1]) for k, v in counts.items()) if not bad else "; ".join(bad[:8]))
        # ---------------------------------------------------------------- N4
        bad = []
        hits = []
        for top in ("src", "include"):
            for dp, dn, fn in os.walk(os.path.join(root, top)):
                for f in fn:
                    p = os.path.join(dp, f)
                    try:
                        lines = open(p, encoding="utf-8", errors="replace").read().split("\n")
                    except OSError:
                        continue
                    for i, l in enumerate(lines, 1):
                        if " simd=neon" in l and not (f == "CMakeLists.txt" and l.lstrip().startswith("#")):
                            hits.append((os.path.relpath(p, root), i, l.strip()))
        if len(hits) != 1 or hits[0][0] != "src/hal/rpi4/CMakeLists.txt" or 'string(APPEND _img_cfg " simd=neon")' not in hits[0][2]:
            bad.append("the token appears %r" % hits[:4])
        rule("N4", not bad, "the banner token ' simd=neon' is spelled once, on the board CMake's _img_cfg line" if not bad else "; ".join(bad))
        # ---------------------------------------------------------------- N5
        bad = []
        cm = open(os.path.join(root, "CMakeLists.txt"), encoding="utf-8").read()
        if re.search(r"add_compile_definitions\([^)]*AM_SIMD_NEON", cm):
            bad.append("AM_SIMD_NEON is an add_compile_definitions")
        i_src = cm.find("target_sources(aminds_machine PRIVATE src/machine/am_den_neon.S src/machine/am_pa_neon.S)")
        i_get = cm.find("get_target_property(R0541_MACHINE_SOURCES aminds_machine SOURCES)")
        if i_src < 0 or i_get < 0 or i_src > i_get or "if(AMINDS_SIMD_NEON)\n    target_sources(aminds_machine PRIVATE src/machine/am_den_neon.S" not in cm:
            bad.append("the kernels are not added to aminds_machine under if(AMINDS_SIMD_NEON) before R0541's get_target_property")
        if not re.search(r"target_compile_definitions\(\$\{_r0583_t\} PRIVATE AM_SIMD_NEON=1\)", cm):
            bad.append("the definitions loop (target_compile_definitions(${_r0583_t} PRIVATE AM_SIMD_NEON=1)) is missing")
        rule("N5", not bad, "root CMakeLists.txt: no add_compile_definitions of AM_SIMD_NEON; the kernels joined before R0541's copy; the PRIVATE loop present"
             if not bad else "; ".join(bad))
        # ---------------------------------------------------------------- N6
        bad = []
        den = open(os.path.join(root, "src/machine/am_denise.c"), encoding="utf-8").read()
        pau = open(os.path.join(root, "src/machine/am_paula.c"), encoding="utf-8").read()
        if "#ifdef AM_SIMD_NEON\n/* R0583 (ADR-0094 D2, NP-5.8): the sprite kernel's interface" not in den or den.count('#include "am_den_neon_layout.h"') != 1:
            bad.append("am_denise.c does not include am_den_neon_layout.h once, under #ifdef AM_SIMD_NEON")
        if pau.count('#include "am_pa_neon_layout.h"') != 1 or "#ifdef AM_SIMD_NEON\n/* R0583: the tap kernel's interface" not in pau:
            bad.append("am_paula.c does not include am_pa_neon_layout.h once, under #ifdef AM_SIMD_NEON")
        r = sh(["git", "-C", root, "show", BASE + ":src/machine/am_paula.c"])
        if r.returncode != 0:
            bad.append("git show %s:src/machine/am_paula.c failed (a clone without the base?)" % BASE)
        else:
            old = r.stdout
            m1 = re.search(r"k_aud_flt_bq\[2\]\[5\] = \{(.*?)\};", old, re.S)
            m2 = re.search(r"k_aud_flt_op\[3\] = \{(.*?)\};", old, re.S)
            nums = [int(x) for x in re.findall(r"-?\d+", re.sub(r"/\*.*?\*/", "", m1.group(1), flags=re.S))] + \
                   [int(x) for x in re.findall(r"-?\d+", m2.group(1))]
            coef = open(os.path.join(root, "src/machine/am_pa_coef.h"), encoding="utf-8").read()
            d = {k: int(v.strip("()")) for k, v in re.findall(r"^#define\s+(AM_PA_K_\w+)\s+(\(?-?\d+\)?)", coef, re.M)}
            mine = [d.get(k) for k in ("AM_PA_K_BQ0_B0", "AM_PA_K_BQ0_B1", "AM_PA_K_BQ0_B2", "AM_PA_K_BQ0_A1", "AM_PA_K_BQ0_A2",
                                       "AM_PA_K_BQ1_B0", "AM_PA_K_BQ1_B1", "AM_PA_K_BQ1_B2", "AM_PA_K_BQ1_A1", "AM_PA_K_BQ1_A2",
                                       "AM_PA_K_OP_B0", "AM_PA_K_OP_B1", "AM_PA_K_OP_A1")]
            if mine != nums or len(nums) != 13:
                bad.append("am_pa_coef.h's numbers %r differ from the base's %r" % (mine, nums))
            for k, v in (("AUD_FLT_Q", "30"), ("AUD_FLT_SHIFT", "12")):
                if not re.search(r"^#define %s\s+%s\s*$" % (k, v), coef, re.M) or not re.search(r"^#define %s\s+%s\s*$" % (k, v), old, re.M):
                    bad.append("%s is not %s in both the base's am_paula.c and am_pa_coef.h" % (k, v))
        rule("N6", not bad, "the layout headers included only under AM_SIMD_NEON; am_pa_coef.h holds R0498's thirteen numbers, Q 30 and SHIFT 12, unchanged"
             if not bad else "; ".join(bad))
        # ---------------------------------------------------------------- N7
        bad = []
        r = sh(["git", "-C", root, "show", BASE + ":src/machine/am_denise.c"])
        if r.returncode != 0:
            bad.append("git show of the base failed")
        else:
            old = r.stdout
            i = old.index("    /*\n     * STEP 1 - THE PIXEL BOUNDARY, AND ONLY ON AN EVEN q.")
            j = old.index("    *out_present = present;\n", i)
            step = old[i:j]
            m = re.search(r"static uint8_t den_spr_step_scalar\(am_denise_t \*den, unsigned q, uint16_t c\)\n\{\n    unsigned n;\n    uint8_t present = 0u;\n\n(.*?)    return present;\n\}\n", den, re.S)
            if not m or m.group(1) != step:
                bad.append("den_spr_step_scalar's body is not the base's STEP 1 and STEP 2, byte for byte")
        r = sh(["git", "-C", root, "show", BASE + ":src/machine/am_paula.c"])
        if r.returncode == 0:
            want = ["    pa_stage_output(e, &out);", "    for (x = 0u; x < 4u; x++) {",
                    "        if (out.side[x] == (uint8_t)AM_AUDIO_SIDE_LEFT) {", "            left += (int32_t)out.sample[x];",
                    "        } else {", "            right += (int32_t)out.sample[x];", "        }", "    }"]
            oldb = r.stdout
            for w in want:
                if ("        " + w) not in oldb:
                    bad.append("the base's TAP branch lacks %r (the check's own premise)" % w)
            m = re.search(r"static void pa_tap_scalar\(am_paula_t \*p, const am_pa_entry_t \*e, int16_t \*fl, int16_t \*fr\)\n\{\n(.*?)\n\}\n", pau, re.S)
            body = m.group(1).split("\n") if m else []
            if not m or "\n".join(want) not in "\n".join(body) or "    pa_filter(p, (int16_t)left, (int16_t)right, fl, fr);" not in body:
                bad.append("pa_tap_scalar is not the base's TAP branch moved (the stage, the mix, the filter, in order)")
        rule("N7", not bad, "den_spr_step_scalar is STEP 1 + STEP 2 of the base byte for byte; pa_tap_scalar is the base's TAP branch, moved"
             if not bad else "; ".join(bad))
        # ---------------------------------------------------------------- N8
        bad = []
        c = open(chk, encoding="utf-8").read()
        for n in range(4, 14):
            if not re.search(r'pbad "\(%d\)' % n, c):
                bad.append("control (%d) is missing" % n)
        if c.count("the FP/SIMD scan is broken") != 4:
            bad.append("'the FP/SIMD scan is broken' appears %d times, not 4 (R0543 DC8)" % c.count("the FP/SIMD scan is broken"))
        for need in ('| bash "${FILTER}")', "no floating-point/SIMD instruction or register operand in disassembly (instruction columns)",
                     'if [ "${SCAN_OK}" = 1 ]; then\nFPSIMD=', "    CTL_MN=$(", '--leaf --permit "${PERMIT}"', 'bash "${FILTER}" --permit "${PERMIT}"'):
            if need not in c:
                bad.append("the check lacks %r" % need)
        rule("N8", not bad, "the boot-image check holds controls (4)-(13), the leaf pass, the permit pipe, and the old rule's text intact" if not bad else "; ".join(bad))
    finally:
        shutil.rmtree(W, ignore_errors=True)
    n_bad = results.count(False)
    print("=== R0583 structure: %d rule(s), %d failed ===" % (len(results), n_bad))
    return 1 if n_bad else 0


if __name__ == "__main__":
    sys.exit(main())
