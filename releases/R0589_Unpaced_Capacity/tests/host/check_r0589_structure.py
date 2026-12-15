#!/usr/bin/env python3
"""R0589 Gate 3 - THE STANDING STRUCTURE RULES OF THE UNPACED IMAGE (ADR-0095 D1, D3, D6, RATIFIED by Francesco 2026-12-14; specs/unpaced_capacity.md revision 2,
AT-1, AT-2 (source half), AT-6 (the frozen view), AT-9, AU-10). R0562's check_r0562_instrument.sh shape (P1-P3d). Written before the code: until the code exists the rules
below fail, which is the test's first reading. Model in force: Opus 5.5.

  U1  the option: `option(AMINDS_UNPACED "..." OFF)`, not a term of any computed default (no `if(...)` that sets a `_aminds_*_default ON` reads it), no `set(AMINDS_UNPACED`
  U2  configure (never built), in a scratch directory under TMPDIR, outside every work tree:
      (a) the shipped recipe: cache AMINDS_UNPACED:BOOL=OFF, `R0589 unpaced: OFF`, no `unpaced=on` in the output;
      (b) the shipped recipe + ON under r0590-u-sota: configures, `R0589 unpaced: ON`, and its banner bracket is EXACTLY (a)'s with ` unpaced=on` after `flip-cut=on` (AU-4);
      (c) ONE refusal, closed world (AU-2, F2): each input of the shipped chain moved off its shipped value, with ON, is refused by a FATAL_ERROR; where R0589's own block is
          the first to read the combination its message names R0589 and the input; the name rule refuses r0590-f and r0590-u-sota-shipped (and any case of SHIPPED)
  U3  the one source edit (AU-3, F20): in src/ only main.c and the board CMakeLists name UNPACED; main.c holds exactly one `#ifdef AM_CORES_UNPACED` ... `#else` ... `#endif`,
      inside gov_field_at's for(;;) after the cntpct read; its ON branch is `(void)now;` and `break;` (no deadline read), its #else branch is the base's exit test, text for text;
      (U3e, durable) gov_field_at with AM_CORES_UNPACED resolved OFF is the base's function, sha256 pinned;
      (U3c, base-relative) main.c with AM_CORES_UNPACED resolved OFF equals the base's main.c byte for byte;
      (U3d, base-relative) src/machine, include and reference are byte-identical to the base
  U4  the frozen view (F6): tests/r0542_frozen_view.py's off_view (AM_CORES* resolved OFF) of main.c holds no UNPACED and keeps the exit test; (base-relative) it equals the base's
  U5  the banner token: `string(APPEND _img_cfg " unpaced=on")` once, under `if(AMINDS_UNPACED)`, after the core0-probe token and before the disk-menu token
  U6  the closed world of the refusal (F2): every AMINDS_* configuration input of the board CMakeLists (option(), set(... CACHE), `if(NOT X) set(X`) and every computed
      `_aminds_*_default` is read inside the refusal block, or is in this check's named exemption list with its reason; no stale exemption
  U7  the macro: `add_compile_definitions(AM_CORES_UNPACED=1)` exactly once, inside the `if(AMINDS_UNPACED)` block that holds the refusal, after its FATAL_ERROR; and
      `message(STATUS "R0589 unpaced: ${AMINDS_UNPACED}")` (the build scripts' witness)
  U8  AT-9 / AU-10 (the couplings K reads, pinned by text and order, not by prose): guest.c's `#define KS_STATUS_CCK ((uint64_t)5u * (uint64_t)AM_TIMING_CCK_HZ_PAL)`, the
      ratio's `den` and expression, am_timing.h's AM_TIMING_CCK_HZ_PAL equal to the reader's CCK_HZ_PAL; in the status block, chosen by machine time
      (`m->timing.cck >= next_status`), `am_bus_cores_quiesce` precedes `timer_now()` precedes the tokens t=, frame=, pc=$, dmacon=$, bplcon0=$, color00=$, ratio=,
      max_step_cck=, in that order, color00 read from m->denise.colour[0]
  U9  registration (AT-8): the release's checks are add_test()s and verify COMMANDs of the root CMakeLists.txt
  U10 the name rule text in the board CMakeLists: `^r[0-9][0-9][0-9][0-9]-u-` and a case-folded `shipped` refusal

  python3 -I -B check_r0589_structure.py [--selftest]     exit 0 iff every rule holds (selftest: iff every mutant is killed by the rule it names)
  Environment: R0589_BASE (default: git merge-base HEAD origin/main when that is the release's base 2c89f06c; when it is HEAD - the release merged - or any later main, the base-relative rules are vacuous and say so),
  RPI4_TOOLCHAIN_BIN, TMPDIR. [R0592 (ADR-0097): AMINDS_KICKSTART_ROM and the ROM path are gone: the configure takes -DAMINDS_KICKSTART_ROM=ON.]
"""
import hashlib, os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
REL = "releases/R0589_Unpaced_Capacity"
H = "src/hal/rpi4/"
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image: rom=True configures with -DAMINDS_KICKSTART_ROM=ON; the ROM variable is deleted.]
TCB = os.environ.get("RPI4_TOOLCHAIN_BIN") or os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin")
TMP = os.environ.get("TMPDIR") or "/tmp"
sys.path.insert(0, os.path.join(ROOT, "tests"))
import r0542_frozen_view as fv   # noqa: E402

# the base's gov_field_at (main 2c89f06c, the release's base), the whole function from its signature to its closing brace: AM_CORES_UNPACED resolved OFF must give it back
GOV_SIG = "static void gov_field_at(unsigned lace, unsigned lof, uint64_t cck)\n{"
GOV_SHA = "a9a0dde39470c770617fbfa72ba262c5e8e974c4a5d7c9a0f37d2e9e211a0b67"
EXIT_TEST = ("        if ((int64_t)(now - deadline) >= 0) {\n"
             "            break;   /* deadline reached (signed compare tolerates wrap) */\n"
             "        }")
CNTPCT = '        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));'
# U6: inputs the refusal does not read, each with its reason (a new input is added here only with a reason)
EXEMPT = {
    "AMINDS_UNPACED": "the option itself",
    "AMINDS_DISK_IMAGE": "the title's diskette, a name string in the image; the K reader checks it against the title (AU-5 WRONG-IMAGE)",
    "AMINDS_SIMD_NEON": "read through its effective value R0583_SIMD_NEON (AUTO and ON give the same image with AMINDS_SMP; OFF is refused as R0583_SIMD_NEON OFF)",
}
# U2 (c): every input of the shipped chain moved off its shipped value, one at a time, with AMINDS_UNPACED=ON under a good name. 'own' = R0589's block is the first refusal
# that reads the combination (it sits right after the board-hash option); 'earlier' = an older refusal above it reads it first (refused is what counts, R0562 P2's rule)
SHIP_NAME = "r0590-u-sota"
REFUSALS = [
    ("rom unset", [], "own", "AMINDS_KICKSTART_ROM", False),
    ("layout align64", ["-DAMINDS_LAYOUT=align64"], "own", "AMINDS_LAYOUT", True),
    ("smp off", ["-DAMINDS_SMP=OFF"], "own", "AMINDS_SMP", True),
    ("smp-cores off", ["-DAMINDS_SMP_CORES=OFF"], "own", "AMINDS_SMP_CORES", True),
    ("flip-core off", ["-DAMINDS_FLIP_CORE=OFF"], "own", "AMINDS_FLIP_CORE", True),
    ("flip-cut off", ["-DAMINDS_FLIP_CUT=OFF"], "own", "AMINDS_FLIP_CUT", True),
    ("disk-menu off", ["-DAMINDS_DISK_MENU=OFF"], "own", "AMINDS_DISK_MENU", True),
    ("usb-host off", ["-DAMINDS_USB_HOST=OFF"], "own", "AMINDS_USB_HOST", True),
    ("usb-kbd off", ["-DAMINDS_USB_KBD=OFF"], "own", "AMINDS_USB_KBD", True),
    ("usb-ptr off", ["-DAMINDS_USB_PTR=OFF"], "own", "AMINDS_USB_PTR", True),
    ("usb-pad off", ["-DAMINDS_USB_PAD=OFF"], "own", "AMINDS_USB_PAD", True),
    ("usb-pad2 off", ["-DAMINDS_USB_PAD2=OFF"], "own", "AMINDS_USB_PAD2", True),
    ("ext-drives off", ["-DAMINDS_EXT_DRIVES=OFF"], "own", "AMINDS_EXT_DRIVES", True),
    ("simd off", ["-DAMINDS_SIMD_NEON=OFF"], "own", "R0583_SIMD_NEON", True),
    ("fault test", ["-DAMINDS_SMP_FAULT_TEST=ON"], "own", "AMINDS_SMP_FAULT_TEST", True),
    ("barrier", ["-DAMINDS_SMP_BARRIER=ON"], "own", "AMINDS_SMP_BARRIER", True),
    ("substrate probe", ["-DAMINDS_SUBSTRATE_PROBE=ON"], "earlier", "AMINDS_SUBSTRATE_PROBE", True),
    ("substrate skip", ["-DAMINDS_SUBSTRATE_PROBE_SKIP=1"], "any", "AMINDS_SUBSTRATE_PROBE_SKIP", True),
    ("engine profile", ["-DAMINDS_ENGINE_PROFILE=ON"], "earlier", "AMINDS_ENGINE_PROFILE", True),   # R0449 (:660) refuses it with the ROM first
    ("vsync align", ["-DAMINDS_VSYNC_ALIGN=ON"], "own", "AMINDS_VSYNC_ALIGN", True),
    ("vsync lead", ["-DAMINDS_VSYNC_LEAD_US=100"], "own", "AMINDS_VSYNC_LEAD_US", True),
    ("vsync probe", ["-DAMINDS_VSYNC_PROBE=ON"], "any", "AMINDS_VSYNC_PROBE", True),
    ("no music", ["-DAMINDS_NO_MUSIC=ON"], "own", "AMINDS_NO_MUSIC", True),
    ("bring-up stages", ["-DAMINDS_BRINGUP_STAGES=ON"], "own", "AMINDS_BRINGUP_STAGES", True),
    ("board hash", ["-DAMINDS_BOARD_HASH=ON"], "own", "AMINDS_BOARD_HASH", True),
    ("cores K", ["-DAMINDS_CORES_K=ON"], "own", "AMINDS_CORES_K", True),
    ("cores K allp", ["-DAMINDS_CORES_K_ALLP=ON"], "own", "AMINDS_CORES_K_ALLP", True),
    ("cores K probe", ["-DAMINDS_CORES_K_PROBE=ON"], "own", "AMINDS_CORES_K_PROBE", True),
    ("force wait", ["-DAMINDS_CORES_FORCE_WAIT=ON"], "own", "AMINDS_CORES_FORCE_WAIT", True),
    ("flip cal", ["-DAMINDS_FLIP_CAL=ON"], "any", "AMINDS_FLIP_CAL", True),
    ("core0 probe", ["-DAMINDS_CORE0_PROBE=ON"], "own", "AMINDS_CORE0_PROBE", True),
    ("usb probe", ["-DAMINDS_USB_PROBE=ON"], "own", "AMINDS_USB_PROBE", True),
]
NAMES_REFUSED = ["r0590-f", "r0590-u-sota-shipped", "r0590-u-SOTA-Shipped", "u-sota", "r590-u-sota"]


def rd(root, rel):
    try:
        return open(os.path.join(root, rel), encoding="utf-8").read()
    except OSError:
        return ""


def strip_c(t):
    return re.sub(r"/\*.*?\*/|//[^\n]*", " ", t, flags=re.S)


def unp_off(t):
    """the text with every '#ifdef AM_CORES_UNPACED' block resolved OFF (its #if branch deleted, an #else branch kept, the three directives gone); every other line byte for byte"""
    out, st = [], []
    for l in t.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|elif|endif)\b(.*)$", l)
        if m:
            kw, arg = m.group(1), m.group(2).strip()
            if kw in ("if", "ifdef", "ifndef"):
                st.append(["u" if (kw == "ifdef" and arg == "AM_CORES_UNPACED") else "o", False])
                if st[-1][0] == "o" and all(not (x[0] == "u" and not x[1]) for x in st[:-1]):
                    out.append(l)
                continue
            if kw == "else" and st and st[-1][0] == "u":
                st[-1][1] = True
                continue
            if kw == "endif" and st:
                k = st.pop()
                if k[0] == "u":
                    continue
                if all(not (x[0] == "u" and not x[1]) for x in st):
                    out.append(l)
                continue
        if all(not (x[0] == "u" and not x[1]) for x in st):
            out.append(l)
    return "\n".join(out)


def gov_fn(t):
    a = t.find(GOV_SIG)
    if a < 0:
        return None
    b = t.find("\n}\n", a)
    return t[a:b + 3] if b > 0 else None


RELEASE_BASE = "2c89f06c2f831708d84c76d91ce871c11fc0a29d"   # main when R0589 branched; the base-relative rules apply only while this is the merge-base


def base_ref():
    b = os.environ.get("R0589_BASE")
    if b:
        return b, False
    head = subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    mb = subprocess.run(["git", "-C", ROOT, "merge-base", "HEAD", "origin/main"], capture_output=True, text=True).stdout.strip()
    # Gate 5 (fresh check F1): the base-relative rules judge R0589's OWN branch only, i.e. while its merge-base with main is
    # still the release's base. Once main has moved past it (R0589 merged), any later branch - R0591's first - legitimately
    # changes src/machine, reference or main.c, and comparing it with main's tip would fail it for changes that are not R0589's.
    if not mb or mb == head or mb != RELEASE_BASE:
        return None, True
    return mb, False


def git_show(base, rel):
    r = subprocess.run(["git", "-C", ROOT, "show", "%s:%s" % (base, rel)], capture_output=True)
    return r.stdout.decode("utf-8") if r.returncode == 0 else None


def tree_diff(root, base):
    """src/machine, include, reference of `root` (a work tree or a copy) against `base`: the paths that differ, are missing or are extra"""
    ls = subprocess.run(["git", "-C", ROOT, "ls-tree", "-r", base, "--", "src/machine", "include", "reference"], capture_output=True, text=True).stdout.split("\n")
    want = {}
    for l in ls:
        if l.strip():
            meta, path = l.split("\t", 1)
            want[path] = meta.split()[2]
    have = []
    for top in ("src/machine", "include", "reference"):
        for dp, _, fs in os.walk(os.path.join(root, top)):
            for f in fs:
                have.append(os.path.relpath(os.path.join(dp, f), root))
    r = subprocess.run(["git", "-C", ROOT, "hash-object", "--no-filters", "--stdin-paths"], input="\n".join(os.path.join(root, p) for p in have) + "\n", capture_output=True, text=True)
    got = dict(zip(have, r.stdout.split()))
    return sorted(set(p for p in set(want) | set(got) if want.get(p) != got.get(p)))


def cmake(root, name, *opts, rom=True):
    d = tempfile.mkdtemp(prefix="r0589_chk.", dir=TMP)
    try:
        cmd = ["cmake", "-B", d + "/b", "-S", os.path.join(root, H), "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(root, "tools/rpi4-baremetal.toolchain.cmake"), "-DAMINDS_IMAGE_NAME=" + name]
        if rom:
            cmd += ["-DAMINDS_KICKSTART_ROM=ON"]
        cmd += list(opts)
        env = dict(os.environ, PATH=TCB + ":" + os.environ.get("PATH", ""))
        r = subprocess.run(["nice", "-n", "19"] + cmd, capture_output=True, text=True, env=env)
        cache = rd("/", d + "/b/CMakeCache.txt")
        return r.returncode, r.stdout + r.stderr, cache
    finally:
        shutil.rmtree(d, ignore_errors=True)


def banner(out):
    m = re.search(r"R0460 image name: (\S*) \[([^\]]*)\]", out)
    return (m.group(1), m.group(2)) if m else (None, None)


def refusal_block(cm):
    """the `if(AMINDS_UNPACED)` block (column 0 to its column-0 endif()) that holds R0589's FATAL_ERROR, or None"""
    for m in re.finditer(r"^if\(AMINDS_UNPACED\)\n(.*?)^endif\(\)", cm, flags=re.M | re.S):
        if "R0589: AMINDS_UNPACED=ON is refused" in m.group(1):
            return m.group(1)
    return None


def rules(root, run_cmake=True, base=None, vacuous=False, only=None):
    res = {}
    want = lambda k: only is None or any(o.startswith(k) for o in only)   # U3 computes U3c, U3d and U3e too
    cm = rd(root, H + "CMakeLists.txt")
    mc = rd(root, H + "main.c")
    gc = rd(root, H + "guest.c")
    if want("U1"):
        opt = re.findall(r'^option\(AMINDS_UNPACED\s+"[^"]*"\s+(\S+)\)', cm, flags=re.M)
        conds = [c for c in re.findall(r"^if\((.*?)\)\n\s*set\(_aminds_\w+_default ON\)", cm, flags=re.M | re.S)]
        in_cond = [c[:60] for c in conds if "AMINDS_UNPACED" in c]
        sets = re.search(r"set\(AMINDS_UNPACED\b", cm)
        res["U1"] = (opt == ["OFF"] and not in_cond and not sets and len(conds) >= 8,
                     "option(AMINDS_UNPACED ... OFF) once (%s); read by no computed default's condition (%d conditions, reading it: %s); never set() (%s)" % (opt, len(conds), in_cond or "none", "set" if sets else "none"))
    if want("U2"):
        if run_cmake:
            rc, out, cache = cmake(root, "r0590-f")
            n0, b0 = banner(out)
            a = rc == 0 and "AMINDS_UNPACED:BOOL=OFF" in cache and "unpaced=on" not in out and "R0589 unpaced: OFF" in out
            rc2, out2, cache2 = cmake(root, SHIP_NAME, "-DAMINDS_UNPACED=ON")
            n2, b2 = banner(out2)
            exp = b0.replace(" flip-cut=on ", " flip-cut=on unpaced=on ", 1) if b0 else None
            b = rc2 == 0 and "R0589 unpaced: ON" in out2 and "AMINDS_UNPACED:BOOL=ON" in cache2 and b2 is not None and b2 == exp and b2 != b0
            bad = []
            for lab, opts, who, nm, rom in REFUSALS:
                r3, o3, _ = cmake(root, SHIP_NAME, "-DAMINDS_UNPACED=ON", *opts, rom=rom)
                ok = r3 != 0 and "CMake Error" in o3
                if who == "own":
                    ok = ok and "R0589: AMINDS_UNPACED=ON is refused" in o3 and nm in o3[o3.find("R0589: AMINDS_UNPACED=ON is refused"):]
                elif who == "earlier":
                    ok = ok and "R0589" not in o3
                if not ok:
                    bad.append("%s (rc %d%s)" % (lab, r3, ", R0589 named" if "R0589" in o3 else ""))
            for nmx in NAMES_REFUSED:
                r4, o4, _ = cmake(root, nmx, "-DAMINDS_UNPACED=ON")
                if not (r4 != 0 and "R0589: AMINDS_UNPACED=ON is refused" in o4 and "AMINDS_IMAGE_NAME" in o4):
                    bad.append("name %s (rc %d)" % (nmx, r4))
            res["U2"] = (a and b and not bad, "shipped recipe: cache OFF, witness OFF, no token (%s); + ON as %s: configures, witness ON, banner = shipped + ' unpaced=on' after flip-cut=on (%s); %d refusals and %d names refused as declared (failing: %s)"
                         % (a, SHIP_NAME, b, len(REFUSALS), len(NAMES_REFUSED), bad or "none"))
        else:
            res["U2"] = (True, "(configure not run)")
    if want("U3"):
        hal = []
        for top in ("src", "include", "reference"):
            for dp, _, fs in os.walk(os.path.join(root, top)):
                for f in fs:
                    p = os.path.relpath(os.path.join(dp, f), root)
                    if p in (H + "CMakeLists.txt", H + "main.c"):
                        continue
                    try:
                        if "UNPACED" in open(os.path.join(dp, f), encoding="utf-8", errors="replace").read():
                            hal.append(p)
                    except OSError:
                        pass
        blocks = list(re.finditer(r"^#ifdef AM_CORES_UNPACED\n(.*?)^#else\n(.*?)^#endif[^\n]*\n", mc, flags=re.M | re.S))
        n_if = len(re.findall(r"^\s*#\s*if(?:def|ndef)?\b[^\n]*AM_CORES_UNPACED", mc, flags=re.M))
        shape = False
        why = "no block"
        if len(blocks) == 1 and n_if == 1:
            on, off = blocks[0].group(1), blocks[0].group(2)
            on_code = [x.strip() for x in strip_c(on).split("\n") if x.strip()]
            g = gov_fn(mc) or ""
            pre = mc[:blocks[0].start()]
            after_cnt = pre.rstrip("\n").endswith("#endif") and CNTPCT in pre[pre.rfind("for (;;) {"):]
            shape = (on_code == ["(void)now;", "break;"] and "deadline" not in strip_c(on) and off.rstrip("\n") == EXIT_TEST and blocks[0].group(0) in g and after_cnt)
            why = "ON branch %s, #else = the base's exit test (%s), inside gov_field_at (%s) after the cntpct read (%s)" % (on_code, off.rstrip("\n") == EXIT_TEST, blocks[0].group(0) in g, after_cnt)
        g_off = gov_fn(unp_off(mc))
        gsha = hashlib.sha256(g_off.encode()).hexdigest() if g_off else None
        res["U3"] = (not hal and shape, "UNPACED named only in main.c and the board CMakeLists (others: %s); one #ifdef AM_CORES_UNPACED (%d): %s" % (hal or "none", n_if, why))
        res["U3e"] = (gsha == GOV_SHA, "gov_field_at with AM_CORES_UNPACED resolved OFF is the base's function (sha256 %s, pinned %s)" % ((gsha or "absent")[:16], GOV_SHA[:16]))
        if vacuous or not base:
            res["U3c"] = (True, "vacuous: the merge-base is not R0589's base 2c89f06c (the release merged); the edit's shape is U3 and U3e's, the image identity is the build-identity record's")
            res["U3d"] = (True, "vacuous: the merge-base is not R0589's base 2c89f06c (the release merged)")
        else:
            bm = git_show(base, H + "main.c")
            res["U3c"] = (bm is not None and unp_off(mc) == bm, "main.c with AM_CORES_UNPACED resolved OFF equals the base %s byte for byte" % base[:10])
            td = tree_diff(root, base)
            res["U3d"] = (not td, "src/machine, include and reference equal the base %s (differing: %s)" % (base[:10], td[:5] or "none"))
    if want("U4"):
        ov = fv.off_view(mc)
        okv = "UNPACED" not in ov and EXIT_TEST in ov
        if vacuous or not base:
            res["U4"] = (okv, "the frozen view's OFF view of main.c holds no UNPACED and keeps the exit test (%s); base comparison vacuous on origin/main" % okv)
        else:
            bm = git_show(base, H + "main.c") or ""
            same = ov == fv.off_view(bm)
            res["U4"] = (okv and same, "the frozen view's OFF view of main.c holds no UNPACED and keeps the exit test (%s) and equals the base's OFF view (%s): no main.c layer (F6)" % (okv, same))
    if want("U5"):
        tok = list(re.finditer(r'^(\s*)if\(AMINDS_UNPACED\)\n\s*string\(APPEND _img_cfg " unpaced=on"\)[^\n]*\n\s*endif\(\)', cm, flags=re.M))
        all_tok = len(re.findall(r'unpaced=on', strip_cmake(cm)))
        c0 = cm.find('string(APPEND _img_cfg " core0-probe=on")')
        dm = cm.find('string(APPEND _img_cfg " disk-menu=on")')
        res["U5"] = (len(tok) == 1 and all_tok == 1 and c0 >= 0 and dm >= 0 and c0 < tok[0].start() < dm,
                     "one ' unpaced=on' APPEND (%d; the literal %d time(s) in code), under if(AMINDS_UNPACED), after core0-probe and before disk-menu (%s)" % (len(tok), all_tok, bool(tok) and c0 < tok[0].start() < dm))
    if want("U6"):
        blk = refusal_block(cm)
        inputs = set(re.findall(r"^\s*option\((AMINDS_[A-Z0-9_]+)\b", cm, re.M))
        inputs |= set(re.findall(r"^\s*set\((AMINDS_[A-Z0-9_]+)\s[^\n]*?\bCACHE\b", cm, re.M))
        inputs |= set(re.findall(r"if\(NOT (AMINDS_[A-Z0-9_]+)\)\s*\n\s*set\(\1\s", cm))
        defaults = set(re.findall(r"^set\((_aminds_\w+_default) OFF\)", cm, re.M))
        if blk is None:
            res["U6"] = (False, "no refusal block (if(AMINDS_UNPACED) holding 'R0589: AMINDS_UNPACED=ON is refused')")
        else:
            read = set(re.findall(r"\b(AMINDS_[A-Z0-9_]+|_aminds_\w+_default|R0583_SIMD_NEON)\b", strip_cmake(blk)))
            uncl = sorted((inputs | defaults) - read - set(EXEMPT))
            stale = sorted(n for n in EXEMPT if n not in inputs)
            both = sorted(n for n in EXEMPT if n in read and n != "AMINDS_UNPACED")
            simd = "R0583_SIMD_NEON" in read
            res["U6"] = (not uncl and not stale and not both and simd and len(defaults) >= 10,
                         "%d inputs and %d computed defaults: each read by the refusal or exempt with a reason (%s); unclassified %s, stale %s, both %s, R0583_SIMD_NEON read %s" % (
                             len(inputs), len(defaults), ", ".join(sorted(EXEMPT)), uncl or "none", stale or "none", both or "none", simd))
    if want("U7"):
        blk = refusal_block(cm) or ""
        n = len(re.findall(r"add_compile_definitions\(AM_CORES_UNPACED=1\)", strip_cmake(cm)))
        inb = "add_compile_definitions(AM_CORES_UNPACED=1)" in blk and blk.find("add_compile_definitions(AM_CORES_UNPACED=1)") > blk.rfind("FATAL_ERROR")
        wit = 'message(STATUS "R0589 unpaced: ${AMINDS_UNPACED}")' in cm
        res["U7"] = (n == 1 and inb and wit and "#ifdef AM_CORES_UNPACED" in mc, "add_compile_definitions(AM_CORES_UNPACED=1) once (%d), in the refusal's block after its FATAL_ERROR (%s); the witness line (%s); main.c reads the same macro" % (n, inb, wit))
    if want("U8"):
        tm = rd(root, "include/aminds/am_timing.h") + rd(root, "src/machine/am_timing.h")
        hz = re.search(r"#define\s+AM_TIMING_CCK_HZ_PAL\s+\(?\s*(\d+)u?", tm)
        rdr = rd(root, REL + "/tests/target/read_k_unpaced_r0589.py")
        rhz = re.search(r"^CCK_HZ_PAL = (\d+)", rdr, flags=re.M)
        a = "#define KS_STATUS_CCK ((uint64_t)5u * (uint64_t)AM_TIMING_CCK_HZ_PAL)" in gc
        b = "uint64_t den = (uint64_t)AM_TIMING_CCK_HZ_PAL * d_t;" in gc and "? ((d_cck * hz * 100u) + den / 2u) / den : 0u;" in gc
        c = bool(hz and rhz and hz.group(1) == rhz.group(1))
        i0 = gc.find("if (m->timing.cck >= next_status) {")
        seq = ["if (m->timing.cck >= next_status) {", "am_bus_cores_quiesce(&m->bus)", "uint64_t now = timer_now();", 'uart0_puts("[R0449 KS] t=");', 'uart0_puts("s frame=");',
               'uart0_puts(" pc=$");', 'uart0_puts(" dmacon=$");', 'uart0_puts(" bplcon0=$");', 'uart0_puts(" color00=$");', "ks_put_hex(m->denise.colour[0], 4);",
               'uart0_puts(" ratio=");', 'uart0_puts(" max_step_cck=");']
        pos, p, order = [], i0, True
        for s in seq:
            q = gc.find(s, p)
            if q < 0:
                order = False
                break
            pos.append(q)
            p = q + 1
        tight = order and pos[-1] - pos[0] < 4000
        res["U8"] = (a and b and c and order and tight, "KS_STATUS_CCK = 5 * CCK_HZ_PAL (%s); den and the ratio's expression (%s); AM_TIMING_CCK_HZ_PAL %s = the reader's %s (%s); quiesce, timer_now and the eight tokens in order inside the status block (%s)" % (
            a, b, hz.group(1) if hz else "?", rhz.group(1) if rhz else "?", c, order and tight))
    if want("U9"):
        top = rd(root, "CMakeLists.txt")
        need = ["check_r0589_structure.py\n", "check_r0589_structure.py --selftest", "check_elf_r0589.py --selftest", "read_k_unpaced_r0589.py --selftest", "inject_k_r0589.py\n",
                "mutate_k_reader_r0589.py\n", "check_not_shipped_r0589.sh --selftest"]
        tl = "\n".join(l + "\n" for l in re.findall(r"^add_test\(NAME r0589_\w+ COMMAND ([^\n]*)\)$", top, flags=re.M))
        miss_t = [x.strip() for x in need if x not in tl]
        vstart = top.find("add_custom_target(verify")
        miss_v = [x.strip() for x in need if x not in top[vstart:]] if vstart >= 0 else need
        res["U9"] = (not miss_t and not miss_v, "the release's checks registered: add_test missing %s, verify missing %s" % (miss_t or "none", miss_v or "none"))
    if want("U10"):
        blk = refusal_block(cm) or ""
        a = 'MATCHES "^r[0-9][0-9][0-9][0-9]-u-"' in blk
        b = bool(re.search(r'string\(TOLOWER "\$\{AMINDS_IMAGE_NAME\}" (\w+)\)', blk)) and 'MATCHES "shipped"' in blk
        res["U10"] = (a and b, "the name rule ^r[0-9]{4}-u- (%s) and a case-folded 'shipped' refusal (%s)" % (a, b))
    return res


def strip_cmake(t):
    return "\n".join(l.split("#", 1)[0] if not l.lstrip().startswith("#") else "" for l in t.split("\n"))


def report(res):
    ok = True
    for k in sorted(res, key=lambda x: (int(re.sub(r"\D", "", x)), x)):
        g, why = res[k]
        print("  [%s] %s: %s" % ("PASS" if g else "FAIL", k, why))
        ok = ok and g
    return ok


def selftest():
    base, vac = base_ref()
    print("=== R0589 check_r0589_structure --selftest (base %s) ===" % (base[:10] if base else "none: R0589 merged, merge-base not 2c89f06c, the base-relative mutants not judged"))
    d = tempfile.mkdtemp(prefix="r0589_st.", dir=TMP)
    try:
        for rel in ("src", "include", "reference", "tools", "third_party", "firmware", REL + "/tests/target"):
            shutil.copytree(os.path.join(ROOT, rel), os.path.join(d, rel), symlinks=True)
        shutil.copy(os.path.join(ROOT, "CMakeLists.txt"), os.path.join(d, "CMakeLists.txt"))
        r0 = rules(d, run_cmake=False, base=base, vacuous=vac)
        if not all(g for g, _ in r0.values()):
            report(r0)
            print("check_r0589_structure --selftest: the UNMUTATED copy fails (no mutant can be judged)")
            return 1

        def sub(rel, a, b, n=1):
            p = os.path.join(d, rel)
            t = open(p, encoding="utf-8").read()
            if t.count(a) < 1:
                return False
            open(p, "w", encoding="utf-8").write(t.replace(a, b, n))
            return True

        def app(rel, s):
            open(os.path.join(d, rel), "a", encoding="utf-8").write(s)
            return True
        CM = H + "CMakeLists.txt"
        M = [
            ("U1", "the option's default ON", False, lambda: sub(CM, 'never shipped; default OFF" OFF)', 'never shipped; default OFF" ON)')),
            ("U1", "the option a term of the cores default", False, lambda: sub(CM, "AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_FLIP_CAL)\n    set(_aminds_cores_default ON)", "AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_FLIP_CAL AND AMINDS_UNPACED)\n    set(_aminds_cores_default ON)")),
            ("U1", "set(AMINDS_UNPACED ON)", False, lambda: sub(CM, "option(AMINDS_UNPACED ", "set(AMINDS_UNPACED ON)\noption(AMINDS_UNPACED ")),
            ("U6", "a chain option dropped from the refusal (AMINDS_USB_PAD2)", False, lambda: sub(CM, " AMINDS_USB_PAD2 AMINDS_EXT_DRIVES R0583_SIMD_NEON)", " AMINDS_EXT_DRIVES R0583_SIMD_NEON)")),
            ("U2", "the same drop, configured: -DAMINDS_USB_PAD2=OFF with ON is accepted", True, lambda: sub(CM, " AMINDS_USB_PAD2 AMINDS_EXT_DRIVES R0583_SIMD_NEON)", " AMINDS_EXT_DRIVES R0583_SIMD_NEON)")),
            ("U6", "an unclassified new input (option AMINDS_NEW_THING)", False, lambda: sub(CM, "option(AMINDS_UNPACED ", 'option(AMINDS_NEW_THING "x" OFF)\noption(AMINDS_UNPACED ')),
            ("U10", "the name rule loosened (any r<NNNN>- name)", False, lambda: sub(CM, 'MATCHES "^r[0-9][0-9][0-9][0-9]-u-"', 'MATCHES "^r[0-9][0-9][0-9][0-9]-"')),
            ("U2", "the name rule loosened, configured: r0590-f with ON is accepted", True, lambda: sub(CM, 'MATCHES "^r[0-9][0-9][0-9][0-9]-u-"', 'MATCHES "^r[0-9][0-9][0-9][0-9]-"')),
            ("U5", "the banner token outside its if", False, lambda: sub(CM, '    if(AMINDS_UNPACED)\n        string(APPEND _img_cfg " unpaced=on")', '    string(APPEND _img_cfg " unpaced=on")\n    if(AMINDS_UNPACED)\n')),
            ("U7", "the macro renamed AM_UNPACED (the frozen view no longer resolves it)", False, lambda: sub(CM, "AM_CORES_UNPACED=1", "AM_UNPACED=1") and sub(H + "main.c", "#ifdef AM_CORES_UNPACED", "#ifdef AM_UNPACED")),
            ("U3e", "an edit in gov_field_at outside the #ifdef (the lead's sign)", False, lambda: sub(H + "main.c", "        lead_ticks = (int64_t)(deadline - nowl);", "        lead_ticks = (int64_t)(nowl - deadline);")),
            ("U3", "the ON branch keeps the deadline compare", False, lambda: sub(H + "main.c", "        (void)now;\n        break;\n#else", "        if ((int64_t)(now - deadline) >= 0) {\n            break;\n        }\n#else")),
            ("U3", "the #else branch's compare changed (> instead of >=)", False, lambda: sub(H + "main.c", "#else\n        if ((int64_t)(now - deadline) >= 0) {", "#else\n        if ((int64_t)(now - deadline) > 0) {")),
            ("U3", "a second UNPACED site in another HAL file", False, lambda: app(H + "guest.c", "\n#ifdef AM_CORES_UNPACED\n#endif\n")),
            ("U7", "the definition outside the refusal's block", False, lambda: sub(CM, "    add_compile_definitions(AM_CORES_UNPACED=1)", "    set(_r0589_x 1)") and app(CM, "\nadd_compile_definitions(AM_CORES_UNPACED=1)\n")),
            ("U8", "KS_STATUS_CCK changed to 4 s", False, lambda: sub(H + "guest.c", "#define KS_STATUS_CCK ((uint64_t)5u * (uint64_t)AM_TIMING_CCK_HZ_PAL)", "#define KS_STATUS_CCK ((uint64_t)4u * (uint64_t)AM_TIMING_CCK_HZ_PAL)")),
            ("U8", "the status tokens' order changed (color00 before bplcon0)", False, lambda: sub(H + "guest.c", '            uart0_puts(" bplcon0=$");\n            ks_put_hex(m->chipset.bplcon0, 4);\n            uart0_puts(" color00=$");\n            ks_put_hex(m->denise.colour[0], 4);',
                                                                                    '            uart0_puts(" color00=$");\n            ks_put_hex(m->denise.colour[0], 4);\n            uart0_puts(" bplcon0=$");\n            ks_put_hex(m->chipset.bplcon0, 4);')),
            ("U8", "the reader's CCK_HZ_PAL drifts from am_timing.h", False, lambda: sub(REL + "/tests/target/read_k_unpaced_r0589.py", "CCK_HZ_PAL = 3546895 ", "CCK_HZ_PAL = 3546894 ")),
            ("U9", "a check unregistered from verify", False, lambda: sub("CMakeLists.txt", "read_k_unpaced_r0589.py --selftest", "read_k_unpaced_r0589.py --help", 9)),
        ]
        if base:
            M.append(("U3c", "an edit elsewhere in main.c (outside the #ifdef and gov_field_at)", False, lambda: app(H + "main.c", "/* stray */\n")))
            M.append(("U3d", "a src/machine edit", False, lambda: app("src/machine/am_bus.c", "\n/* stray */\n")))
        killed = 0
        for rule, desc, cfg, fn in M:
            saved = {}
            for rel in (CM, H + "main.c", H + "guest.c", "CMakeLists.txt", REL + "/tests/target/read_k_unpaced_r0589.py", "src/machine/am_bus.c"):
                saved[rel] = open(os.path.join(d, rel), encoding="utf-8").read()
            try:
                if not fn():
                    print("  [FAIL] mutant (%s) %s: its text is not found (re-aim it)" % (rule, desc))
                    continue
                if cfg:
                    rc, out, _ = cmake(d, "r0590-f" if "name" in desc else SHIP_NAME, "-DAMINDS_UNPACED=ON", *([] if "name" in desc else ["-DAMINDS_USB_PAD2=OFF"]))
                    dead = rc != 0
                    print("  [%s] mutant (%s) %s: configure rc %d (%s)" % ("PASS" if not dead else "FAIL", rule, desc, rc, "accepted: the closed world / name rule is what refuses it" if not dead else "still refused: the mutant shows nothing"))
                    killed += 0 if dead else 1
                    continue
                r = rules(d, run_cmake=False, base=base, vacuous=vac, only=[rule])
                g = r.get(rule, (True, ""))[0]
                print("  [%s] mutant (%s) %s: %s" % ("PASS" if not g else "FAIL", rule, desc, "KILLED" if not g else "SURVIVED"))
                killed += 0 if g else 1
            finally:
                for rel, t in saved.items():
                    open(os.path.join(d, rel), "w", encoding="utf-8").write(t)
        print("check_r0589_structure --selftest: %d of %d mutants killed%s" % (killed, len(M), "" if base else " (U3c/U3d mutants not judged on origin/main)"))
        return 0 if killed == len(M) else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)


def main(a):
    if "--selftest" in a:
        return selftest()
    base, vac = base_ref()
    print("=== R0589 check_r0589_structure (base %s) ===" % (base[:10] if base else "none: R0589 merged, merge-base not 2c89f06c"))
    ok = report(rules(ROOT, run_cmake=True, base=base, vacuous=vac))
    print("check_r0589_structure: %s" % ("every rule holds" if ok else "FAILURES above"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
