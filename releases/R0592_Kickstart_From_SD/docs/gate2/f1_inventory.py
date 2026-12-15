#!/usr/bin/env python3
# R0592 Gate 2 F1: the inventory of every script the `verify` recipe or ctest runs that passes the Kickstart ROM to a build or needs the ROM file present.
# DERIVED, not typed. Run:  python3 -I releases/R0592_Kickstart_From_SD/docs/gate2/f1_inventory.py   (from any directory; reads the repository it sits in; writes nothing).
# Method: (1) the `add_custom_target(verify` block of the root CMakeLists.txt, from its first line to the first line that is a lone ")", plus every `add_test(` line,
# are the recipe; (2) every token ending .sh or .py on those lines is a script; ${Rnnnn_TESTS}-style variables are resolved from the file's own `set(NAME value)` lines;
# (3) tests/verify_repository.sh (the recipe's first command) is added; (4) a script is a CONSUMER if its text matches PAT (the option, the ROM variable, the generated
# header, the symbol); (5) one hop: a script that those scripts run (bash/source/python3 X) and that is not itself in the set is listed if it matches PAT.
# Per consumer it prints: where the recipe names it (verify:LINE or ctest:LINE), CFG = number of lines passing -DAMINDS_KICKSTART_ROM=..., PRE = number of lines that
# test that the ROM file exists / SKIP or FAIL on its absence, ROMUSE = other uses of the ROM variable (host replay: the Oracle reads the ROM by path, unchanged).
import os, re, subprocess, sys
ROOT = subprocess.check_output(["git", "-C", os.path.dirname(os.path.abspath(__file__)), "rev-parse", "--show-toplevel"], text=True).strip()
os.chdir(ROOT)
PAT = re.compile(r"AMINDS_KICKSTART_ROM|AMINDS_R0521_ROM|Kickstart_v1\.3|Kickstart_A500|KICKSTART_ROM|kickstart_image|k_kickstart_rom|ROM_PATH|\$\{?ROM\}?[^A-Za-z_]|build-rpi4-kickstart")
txt = open("CMakeLists.txt", encoding="utf-8").read()
lines = txt.split("\n")
V = {m.group(1): m.group(2) for m in re.finditer(r"set\((\w+)\s+([^\s)]+)\s*\)", txt)}
def sub(s):
    for _ in range(5):
        s = re.sub(r"\$\{(\w+)\}", lambda m: V.get(m.group(1), m.group(0)), s)
    return s
vs = next(i for i, l in enumerate(lines) if l.startswith("add_custom_target(verify"))
ve = next(i for i in range(vs, len(lines)) if lines[i].strip() == ")")
where = {}
for i, l in enumerate(lines):
    inv, ist = vs <= i <= ve, l.lstrip().startswith("add_test")
    if not (inv or ist): continue
    for m in re.finditer(r"[\w${}./-]+\.(?:sh|py)\b", l):
        p = os.path.normpath(sub(m.group(0)).replace("${CMAKE_SOURCE_DIR}/", ""))
        where.setdefault(p, set()).add(("verify" if inv else "ctest") + ":%d" % (i + 1))
where.setdefault("tests/verify_repository.sh", set()).add("verify:%d" % (vs + 2))
exist = sorted(p for p in where if os.path.isfile(p))
def stats(p):
    t = open(p, encoding="utf-8", errors="replace").read().split("\n")
    cfg = sum(1 for l in t if "AMINDS_KICKSTART_ROM=" in l)
    pre = sum(1 for l in t if "ROM" in l and re.search(r"not present|is required|is missing|is not at|required and|-f \"?\$\{?ROM|-r \"?\$\{?ROM|os\.path\.exists\(ROM|skip\(", l))
    use = sum(1 for l in t if re.search(r"(\$\{?ROM\}?|\bROM\b|AMINDS_R0521_ROM)", l) and not re.search(r"AMINDS_KICKSTART_ROM|^\s*#|-f \"?\$\{?ROM|\[FAIL\]|os\.path\.exists\(ROM|ROM *= *os\.environ|^ROM=|^export", l))
    return cfg, pre, use
CLASSES = {
 "C": "CONFIGURE consumer: -DAMINDS_KICKSTART_ROM=<path> becomes =ON; the ROM variable, its default path and its 'ROM is required / not present' precondition are DELETED (no dead skip left)",
 "I": "IDENTITY-BY-BYTES consumer: compares image bytes built at a pinned pre-R0592 base (or a recorded/shipped image that embeds the ROM) with the tree's; every Kickstart image changes bytes by design (KS-5.3): cfg-only modes -> ON; full modes -> KS-5.3's rule",
 "H": "HOST REPLAY: the ROM is read BY PATH as a test input (Oracle, exporter, board_compare); no configure; UNCHANGED, re-run; its ROM precondition stays",
 "K": "check_cck_structure.sh: base side keeps the path spelling (pre-R0592 tree), candidate side =ON; the ROM precondition moves into the base-rebuild branch (KS-5.2 K)",
 "D": "check_cores_default.sh: 48 path lines -> ON, CD2/CD3 preconditions deleted, CD1 gains the R0592 layer (KS-5.2 D, KS-5A)",
 "S": "check_smp_{barrier,flip,release}.sh: path -> ON; the ROM-absent SKIPs (B13, F1, R18) deleted; B11/B12, F3, R8 gain the R0592 layer (KS-5.2 S, KS-5A)",
 "R": "check_reference_recipe.sh RB7: counts the path spelling in R0540's (history) build scripts; they are unedited, RB7 holds; re-run (KS-5.2 R)",
 "A": "check_board_hash.sh: the anchor am_memory_load_rom(&m->memory, k_kickstart_rom, -> g_ks_rom, (KS-5.4)",
 "B": "board_compare.sh: banner grammar unchanged; gains the full-digest check against [KSROM] ok (KS-5.4)",
 "Y": "check_rpi4_driver_syntax.sh: guest.c syntax pass under -DAMINDS_KICKSTART=1 added (closes R-BAR-GUESTSYNTAX) (KS-5.4)",
}
SPECIAL = {"check_cck_structure.sh": "K", "check_cores_default.sh": "D", "check_smp_barrier.sh": "S", "check_smp_flip.sh": "S", "check_smp_release.sh": "S",
           "check_reference_recipe.sh": "R", "check_board_hash.sh": "A", "board_compare.sh": "B", "check_rpi4_driver_syntax.sh": "Y"}
def klass(p, cfg):
    b = os.path.basename(p)
    if b in SPECIAL: return SPECIAL[b]
    if re.search(r"build_identity|off_identity|offbuild_identity|check_rp_identity|default_identity", b): return "I"
    return "C" if cfg else "H"
hits = [p for p in exist if PAT.search(open(p, encoding="utf-8", errors="replace").read())]
print("recipe: %d script tokens resolved, %d exist, %d consumers (PAT)" % (len(where), len(exist), len(hits)))
for p in hits:
    cfg, pre, use = stats(p)
    w = sorted(where[p], key=lambda s: (not s.startswith("verify"), s))
    print("%s %-92s %-9s %-24s CFG=%-2d PRE=%-2d ROMUSE=%d" % (klass(p, cfg), p, "IN-VERIFY" if any(s.startswith("verify") for s in w) else "ctest-only", ",".join(w[:2]), cfg, pre, use))
hop = set()
for p in exist:
    d = os.path.dirname(p)
    for x in re.findall(r"(?:bash|source|python3 -I|python3|sh|\. )[ \"]+([^ \";|)]*\.(?:sh|py))", open(p, encoding="utf-8", errors="replace").read()):
        for c in (x, os.path.join(d, os.path.basename(x)), "tests/" + os.path.basename(x), "tools/" + os.path.basename(x)):
            if os.path.isfile(c): hop.add(c); break
hop = sorted(h for h in hop if h not in where)
hh = [h for h in hop if PAT.search(open(h, encoding="utf-8", errors="replace").read())]
print("one hop: %d further scripts run by the recipe's scripts, %d of them consumers%s" % (len(hop), len(hh), (": " + ", ".join(hh)) if hh else ""))
print("classes:")
for k, v in CLASSES.items(): print("  %s  %s" % (k, v))
