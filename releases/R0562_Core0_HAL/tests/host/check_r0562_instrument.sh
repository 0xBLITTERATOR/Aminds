#!/usr/bin/env bash
#
# check_r0562_instrument.sh - R0562 (his Q2 a, "R0562: Q1 a; Q2 a; Q3 a", 2026-11-15; specs/core0_probe.md): THE STANDING STRUCTURE RULES OF THE CORE-0 PROBE IMAGE.
# Written before the code (Gate 1): until the code exists every rule below fails, which is the test's first reading.
#   P1 the option AMINDS_CORE0_PROBE exists as option(... OFF), is not a term of the cores default's condition (it is added to the shipped configuration, never part of it)
#      and no `set(AMINDS_CORE0_PROBE` turns it on: it is OFF by default by construction
#   P2 configure (never built), in a scratch directory outside every work tree: the shipped recipe without the option has the cache AMINDS_CORE0_PROBE:BOOL=OFF and prints
#      no `core0-probe`; with it ON the banner token ' core0-probe=on' is in the image string and the configure line `R0562 core0 probe: ON`; the five refusals
#      (no flip core, no cut, no ROM, with the board hash, with K) are FATAL_ERROR messages naming R0562
#   P3 the OFF view (tests/r0542_frozen_view.py's AM_CORES* conditionals resolved OFF) of every edited HAL file and of the two src/machine files holds none of the probe's literals: every edit is
#      under #ifdef AM_CORES_C0P; core0_probe.h is whole-file guarded and core0_probe.c is a source only inside the option's block of the board CMakeLists (it has no guard: check_component_observation.sh R15 refuses an empty unit); and ALL of src/machine, include/ and reference/ hold none of them (revision 2: the probe is HAL-only; the digest
#      hooks of revision 1 are gone, specs/core0_probe.md section 4, ADR-0085 A4)
#   P3c with the probe's own macro resolved OFF (only AM_CORES_C0P: its blocks deleted, an #else kept) each of the six edited HAL files is BYTE-IDENTICAL to the base's
#      (git merge-base HEAD main; BASE_REF overrides): the source-level half of the default image's identity (P9 and build_r0562_images.sh are the image-level half)
#   P3d (revision 2) src/machine, include/ and reference/ are byte-identical to the base (git diff --name-only is empty): the probe is HAL-only
#   P4 the PMU register stays confined (tests/check_pmu_confinement.sh passes) and the probe's cycle read is the one function am_pmu_rpi4_c0p_now in am_pmu_rpi4.c
#   P5 the linker wrap: exactly --wrap=am_bus_present, only under the option, with a __wrap_ definition calling its __real_; no src/machine file is edited (P3), so no machine file calls a probe function
#   P6 the slot list: core0_probe.c's names, in order, equal the reader's SLOTS (tests/target/r0562_map.py): one copy of the grammar
#   P7 the brackets: each of the nine slots has exactly its begin and end sites (counts per file) and every c0p_end/c0p_begin sits inside an AM_CORES_C0P conditional
#   P8 the reader's selftest passes (the grammar parse, the nulls, the decision)
#   P9 the identity record, once built (tests/target/r0562_images.txt): the default image of the branch is IDENTICAL to main's
# --selftest: mutants, each of which must make its rule fail.
# Usage: bash check_r0562_instrument.sh [--selftest]      exit 0 iff every rule holds (selftest: iff every mutant is killed)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
export R0562_ROM="${ROM}" R0562_TMP="${R0562_TMP:-${TMPDIR:-/tmp}}"
exec python3 -I -B - "${ROOT}" "${1:-}" <<'PY'
import os, re, sys, shutil, subprocess, tempfile
ROOT, MODE = sys.argv[1], sys.argv[2]
ROM, TMP = os.environ["R0562_ROM"], os.environ["R0562_TMP"]
H = "src/hal/rpi4/"
HAL_FILES = ["am_audio_rpi4.c", "am_fb_rpi4.c", "am_pmu_rpi4.c", "am_pmu_rpi4.h", "guest.c", "main.c"]
MACH_EDITED = []       # revision 2: the probe is HAL-only, no src/machine file is edited (the digest hooks are dropped)
SLOTS = ["step", "pres", "draw", "sink", "drain", "bound", "field", "clean", "pace"]
LIT = re.compile(r"c0p|C0P|core0[-_]probe|CORE0_PROBE", re.I)
def rd(root, rel):
    try: return open(os.path.join(root, rel), encoding="utf-8").read()
    except OSError: return ""
def strip_c(t): return re.sub(r"/\*.*?\*/|//[^\n]*", " ", t, flags=re.S)
def c0p_off(t):
    """the text with every '#ifdef AM_CORES_C0P' block deleted (an '#else' branch kept, the directives gone); every other line byte for byte"""
    out, st = [], []
    for l in t.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|elif|endif)\b(.*)$", l)
        if m:
            kw, arg = m.group(1), m.group(2).strip()
            if kw in ("if", "ifdef", "ifndef"):
                st.append(["c0p" if (kw == "ifdef" and arg == "AM_CORES_C0P") else "o", False])
                if st[-1][0] == "o" and all(not (x[0] == "c0p" and not x[1]) for x in st[:-1]): out.append(l)
                continue
            if kw == "else" and st and st[-1][0] == "c0p": st[-1][1] = True; continue
            if kw == "endif" and st:
                k = st.pop()
                if k[0] == "c0p": continue
                if all(not (x[0] == "c0p" and not x[1]) for x in st): out.append(l)
                continue
        if all(not (x[0] == "c0p" and not x[1]) for x in st): out.append(l)
    return "\n".join(out)
def tmpdir(): return tempfile.mkdtemp(prefix="r0562_chk.", dir=TMP)
def cmake(root, name, *opts, rom=True):
    d = tmpdir()
    try:
        cmd = ["cmake", "-B", d + "/b", "-S", os.path.join(root, H), "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(root, "tools/rpi4-baremetal.toolchain.cmake"), "-DAMINDS_IMAGE_NAME=r0562-chk"]
        if rom: cmd += ["-DAMINDS_KICKSTART_ROM=" + ROM]
        cmd += list(opts)
        r = subprocess.run(["nice", "-n", "19"] + cmd, capture_output=True, text=True)
        cache = rd("/", d + "/b/CMakeCache.txt") if os.path.exists(d + "/b/CMakeCache.txt") else ""
        return r.returncode, r.stdout + r.stderr, cache
    finally: shutil.rmtree(d, ignore_errors=True)
def rules(root, run_cmake=True):
    res = {}
    cm = rd(root, H + "CMakeLists.txt")
    # P1
    opt = re.search(r'^option\(AMINDS_CORE0_PROBE\s+"[^"]*"\s+OFF\)', cm, flags=re.M)
    cond = re.search(r"set\(_aminds_cores_default OFF\)\s*\nif\((.*?)\)\n", cm, flags=re.S)
    sets_on = re.search(r"set\(AMINDS_CORE0_PROBE\s+(ON|TRUE|1)", cm, flags=re.I)
    res["P1"] = (bool(opt) and bool(cond) and "AMINDS_CORE0_PROBE" not in cond.group(1) and not sets_on, "option(AMINDS_CORE0_PROBE ... OFF), not a term of the cores default's condition, never set ON")
    # P2
    if run_cmake:
        rc, out, cache = cmake(root, "default")
        a = rc == 0 and "AMINDS_CORE0_PROBE:BOOL=OFF" in cache and "core0-probe" not in out and "R0562 core0 probe: OFF" in out
        rc2, out2, cache2 = cmake(root, "on", "-DAMINDS_CORE0_PROBE=ON")
        b = rc2 == 0 and "R0562 core0 probe: ON" in out2 and "AMINDS_CORE0_PROBE:BOOL=ON" in cache2
        ref = []
        for lab, opts, kw in (("no-flip", ["-DAMINDS_CORE0_PROBE=ON", "-DAMINDS_FLIP_CORE=OFF"], {}), ("no-cut", ["-DAMINDS_CORE0_PROBE=ON", "-DAMINDS_FLIP_CUT=OFF"], {}),
                              ("no-rom", ["-DAMINDS_CORE0_PROBE=ON"], {"rom": False}), ("hash", ["-DAMINDS_CORE0_PROBE=ON", "-DAMINDS_BOARD_HASH=ON"], {}), ("k", ["-DAMINDS_CORE0_PROBE=ON", "-DAMINDS_CORES_K=ON"], {})):
            r3, o3, _ = cmake(root, lab, *opts, **kw)
            ref.append(r3 != 0 and ("R0562" in o3 or lab in ("hash", "k")))   # hash and K are refused earlier by R0535's and R0546 (16)'s own messages: refused is what counts
        res["P2"] = (a and b and all(ref), "default: cache OFF, no token, 'R0562 core0 probe: OFF' (%s); ON: configure line and cache (%s); five refusals (the first three name R0562) (%s)" % (a, b, ref))
    else: res["P2"] = (True, "(configure not run)")
    # P3
    sys.path.insert(0, os.path.join(root, "tests")); import r0542_frozen_view as fv
    leaks = []
    for f in HAL_FILES:
        if LIT.search(strip_c(fv.off_view(rd(root, H + f)))): leaks.append(f)
    for f in MACH_EDITED:
        if LIT.search(strip_c(fv.off_view(rd(root, "src/machine/" + f)))): leaks.append(f)
    hh = rd(root, H + "core0_probe.h")
    guarded = bool(re.search(r"^#ifdef AM_CORES_C0P\s*$", hh, flags=re.M)) and hh.rstrip().endswith("#endif /* AM_CORES_C0P */") and bool(rd(root, H + "core0_probe.c"))
    # P3e: core0_probe.c (no whole-file guard: check_component_observation.sh R15 refuses a unit empty in the OFF view) is a source only inside the option's block of the board CMakeLists
    code_lines = [l for l in cm.split("\n") if not l.lstrip().startswith("#") and "core0_probe.c" in l]
    in_opt = len(code_lines) == 1 and any("core0_probe.c" in m.group(1) for m in re.finditer(r"if\(AMINDS_CORE0_PROBE\)\n((?:(?!endif\(\)).*\n)*)endif\(\)", cm))
    guarded = guarded and in_opt
    mach = []
    for top in ("src/machine", "include", "reference"):
        for dp, _, fs in os.walk(os.path.join(root, top)):
            for f in fs:
                if f.endswith((".c", ".h", ".S")) and f not in MACH_EDITED and LIT.search(strip_c(open(os.path.join(dp, f), encoding="utf-8", errors="replace").read())): mach.append(os.path.join(dp, f)[len(root) + 1:])
    res["P3"] = (not leaks and guarded and not mach, "OFF view of the six edited HAL files holds no probe literal (leaks: %s); core0_probe.h whole-file guarded and core0_probe.c a source only inside the option's CMake block (%s); src/machine, include, reference hold none (%s)" % (leaks or "none", guarded, mach or "none"))
    # P3c
    base = os.environ.get("R0562_BASE") or subprocess.run(["git", "-C", ROOT, "merge-base", "HEAD", "main"], capture_output=True, text=True).stdout.strip()
    diffs = []
    if base:
        for f in [H + x for x in HAL_FILES] + ["src/machine/" + x for x in MACH_EDITED]:
            b = subprocess.run(["git", "-C", ROOT, "show", base + ":" + f], capture_output=True, text=True).stdout
            if c0p_off(rd(root, f)) != b: diffs.append(f)
    res["P3c"] = (bool(base) and not diffs, "with AM_CORES_C0P resolved OFF each of the six edited HAL files equals the base %s byte for byte (differing: %s)" % (base[:10], diffs or "none"))
    # P3d (revision 2): the probe is HAL-only - src/machine, include and reference are byte-identical to the base's (only where the root is a git work tree; the selftest's file copies are not)
    md = None
    if base and os.path.exists(os.path.join(root, ".git")):
        md = subprocess.run(["git", "-C", root, "diff", "--name-only", base, "--", "src/machine", "include", "reference"], capture_output=True, text=True).stdout.split()
    res["P3d"] = (not md, "src/machine, include and reference equal the base's (differing: %s)" % (md if md else ("none" if md is not None else "not a git tree: vacuous")))
    # P4
    r = subprocess.run(["bash", os.path.join(root, "tests/check_pmu_confinement.sh")], capture_output=True, text=True, env=dict(os.environ))
    pm = strip_c(rd(root, H + "am_pmu_rpi4.c"))
    res["P4"] = (r.returncode == 0 and len(re.findall(r"am_pmu_rpi4_c0p_now\s*\(void\)\s*\{", pm)) == 1 and "pmccntr_el0" in pm[pm.find("am_pmu_rpi4_c0p_now"):] if "am_pmu_rpi4_c0p_now" in pm else False, "check_pmu_confinement.sh passes (rc %d) and am_pmu_rpi4.c defines am_pmu_rpi4_c0p_now once, reading pmccntr_el0" % r.returncode)
    # P5
    wraps = sorted(set(re.findall(r"--wrap=(\w+)", cm)))
    want = ["am_bus_present"]
    only = all(("AMINDS_CORE0_PROBE" in cm[max(0, m.start() - 600):m.start()]) for m in re.finditer(r"--wrap=", cm))
    cp = strip_c(rd(root, H + "core0_probe.c"))
    defs = all(re.search(r"__wrap_%s\s*\(" % w, cp) and re.search(r"__real_%s\s*\(" % w, cp) for w in want)
    hooks = "am_c0p_digest" not in cp and "am_c0p_digest" not in rd(root, "src/machine/am_denise.c") + rd(root, "src/machine/am_paula.c")   # the digest hooks of revision 1 are gone
    defs = defs and hooks
    res["P5"] = (wraps == want and only and defs, "wraps %s (want %s), under the option (%s), each defined with its __real_ call (%s)" % (wraps, want, only, defs))
    # P6
    nm = re.search(r"k_c0p_names\[[^\]]*\]\s*=\s*\{([^}]*)\}", cp)
    names = re.findall(r'"(\w+)"', nm.group(1)) if nm else None
    rdr = rd(root, "releases/R0562_Core0_HAL/tests/target/r0562_map.py"); sm = re.search(r"^SLOTS = \[([^\]]*)\]", rdr, flags=re.M)
    rs = re.findall(r'"(\w+)"', sm.group(1)) if sm else None
    enum = re.search(r"enum\s+c0p_slot\s*\{([^}]*)\}", strip_c(rd(root, H + "core0_probe.h")))
    en = [x.lower() for x in re.findall(r"C0P_(\w+)", enum.group(1))] if enum else None
    res["P6"] = (names == SLOTS and rs == SLOTS and en is not None and en[:len(SLOTS)] == SLOTS, "slot order: core0_probe.c %s, reader %s, enum %s: one copy" % (names, rs, en))
    # P7
    # [Amended by ADR-0086 Amendment A1 (R0564), RATIFIED by Francesco 2026-11-18 ("a: ratifico (Recommended)"), A1.4: the draw slot has TWO end sites in am_fb_rpi4.c -
    #  fb_on_line_c0p (R0562's) and fb_on_line_panel_c0p (the panel's line function in probe images, the same bracket around fb_on_line_panel). Was 1.]
    # [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/specs/
    #  clean_core2.md CC-9.5, CC-15.12 row 5): the publication's clean moved to core 2 and its bracket was removed - the slot `clean` has ZERO end sites in
    #  am_fb_rpi4.c (the slot stays in the enum and prints 0). Was 1.]
    sites = {"step": ("guest.c", 1), "drain": ("guest.c", 1), "bound": ("guest.c", 1), "field": ("guest.c", 1), "pace": ("main.c", 1), "clean": ("am_fb_rpi4.c", 0), "draw": ("am_fb_rpi4.c", 2), "sink": ("am_audio_rpi4.c", 1),
             "pres": ("core0_probe.c", 1)}
    bad = []
    for s, (f, k) in sites.items():
        t = strip_c(rd(root, H + f)); e = len(re.findall(r"\bc0p_end\w*\(\s*C0P_%s\b" % s.upper(), t))
        if e != k: bad.append("%s in %s: %d ends (want %d)" % (s, f, e, k))
    nb = sum(len(re.findall(r"\bc0p_begin\(\)", strip_c(rd(root, H + f)))) for f in ("guest.c", "main.c", "am_fb_rpi4.c", "am_audio_rpi4.c", "core0_probe.c"))
    ne = sum(len(re.findall(r"\bc0p_end\w*\(", strip_c(rd(root, H + f)))) for f in ("guest.c", "main.c", "am_fb_rpi4.c", "am_audio_rpi4.c", "core0_probe.c"))
    res["P7"] = (not bad and nb >= ne and nb > 0, "each of the nine slots has its end site (%s); begins %d, ends %d" % (bad or "all", nb, ne))
    # P8
    r8 = subprocess.run(["python3", "-I", "-B", os.path.join(root, "releases/R0562_Core0_HAL/tests/target/r0562_map.py"), "--selftest"], capture_output=True, text=True)
    res["P8"] = (r8.returncode == 0 and "ALL PASS" in r8.stdout, "the reader's selftest (grammar, nulls, decision, arithmetic)")
    # P9
    rec = rd(root, "releases/R0562_Core0_HAL/tests/target/r0562_images.txt")
    res["P9"] = (("# identity: IDENTICAL" in rec) if rec else True, "the identity record, when present, says the default image equals main's (%s)" % ("present" if rec else "not yet built: vacuous"))
    return res
def report(res):
    ok = True
    for k in sorted(res):
        g, why = res[k]; print("  [%s] %s: %s" % ("PASS" if g else "FAIL", k, why)); ok = ok and g
    return ok
if MODE == "--selftest":
    # mutants of the tree: a copy of the files the rules read, mutated one way each; the rule named must fail
    import itertools
    def clone():
        d = tmpdir()
        for rel in ("src/hal/rpi4", "tests", "tools", "include", "src/machine", "releases/R0562_Core0_HAL/tests/target"):
            if os.path.exists(os.path.join(ROOT, rel)): shutil.copytree(os.path.join(ROOT, rel), os.path.join(d, rel), symlinks=True)
        return d
    def sub(d, rel, a, b, count=1):
        p = os.path.join(d, rel); t = open(p, encoding="utf-8").read()
        if a not in t: return False
        open(p, "w", encoding="utf-8").write(t.replace(a, b, count)); return True
    os.environ["R0562_BASE"] = os.environ.get("R0562_BASE") or subprocess.run(["git", "-C", ROOT, "merge-base", "HEAD", "main"], capture_output=True, text=True).stdout.strip()
    muts = [("P1", "option default ON", lambda d: sub(d, H + "CMakeLists.txt", 'option(AMINDS_CORE0_PROBE', 'set(AMINDS_CORE0_PROBE ON)\noption(AMINDS_CORE0_PROBE')),
            ("P1", "option in the default's condition", lambda d: sub(d, H + "CMakeLists.txt", "AND NOT AMINDS_FLIP_CAL)\n    set(_aminds_cores_default ON)", "AND NOT AMINDS_FLIP_CAL AND AMINDS_CORE0_PROBE)\n    set(_aminds_cores_default ON)")),
            ("P3", "an unguarded probe call in main.c", lambda d: sub(d, H + "main.c", "static void ks_drain(void *ctx)\n{", "static void ks_drain(void *ctx)\n{\n    c0p_begin();")),
            ("P3", "a probe literal in src/machine", lambda d: open(os.path.join(d, "src/machine/am_bus.c"), "a").write("\n/* x */ static int c0p_x;\n")),
            ("P5", "a second wrap", lambda d: sub(d, H + "CMakeLists.txt", "-Wl,--wrap=am_bus_present", "-Wl,--wrap=am_bus_present -Wl,--wrap=am_cpu_step")),
            ("P3", "a probe hook in am_paula.c (revision 1's digest bracket back)", lambda d: sub(d, "src/machine/am_paula.c", "    rec->pa_digest = h;\n", "    rec->pa_digest = h;\n#ifdef AM_CORES_C0P\n    am_c0p_digest_end(1u, 0);\n#endif\n")),
            ("P6", "slot order swapped in the reader", lambda d: sub(d, "releases/R0562_Core0_HAL/tests/target/r0562_map.py", '"step", "pres"', '"pres", "step"')),
            # [R0582 (CC-15.12 row 5): "the clean's end removed" has nothing left to substitute; replaced by a C0P_CLEAN end planted in the publication]
            ("P7", "a c0p_end(C0P_CLEAN planted in the publication", lambda d: sub(d, H + "am_fb_rpi4.c", '    __asm__ volatile("dsb sy" ::: "memory");   /* R0582 (A-4.D1)',
                                                                                    '#ifdef AM_CORES_C0P\n    c0p_end(C0P_CLEAN, 0u);\n#endif\n    __asm__ volatile("dsb sy" ::: "memory");   /* R0582 (A-4.D1)'))]
    muts.append(("P3", "core0_probe.c added to the sources outside the option's block", lambda d: sub(d, H + "CMakeLists.txt", "set_target_properties(aminds_rpi4_boot PROPERTIES", "target_sources(aminds_rpi4_boot PRIVATE core0_probe.c)\nset_target_properties(aminds_rpi4_boot PROPERTIES")))
    muts.append(("P3c", "a stray blank line after a probe block", lambda d: sub(d, H + "am_pmu_rpi4.c", "    return v;\n}\n#endif\n/* ----", "    return v;\n}\n#endif\n\n/* ----")))
    killed = 0; n = 0
    for rule, what, f in muts:
        d = clone()
        try:
            applied = f(d) is not False
            res = rules(d, run_cmake=False)
            k = applied and not res[rule][0]
            print("  [%s] mutant '%s' makes %s fail%s" % ("KILLED" if k else "SURVIVED", what, rule, "" if applied else " (mutation did not apply)")); killed += k; n += 1
        finally: shutil.rmtree(d, ignore_errors=True)
    print("SELFTEST: %d of %d mutants killed" % (killed, n)); sys.exit(0 if killed == n else 1)
res = rules(ROOT)
ok = report(res)
print("R0562 INSTRUMENT STRUCTURE: %s" % ("ALL RULES HOLD" if ok else "FAIL")); sys.exit(0 if ok else 1)
PY
