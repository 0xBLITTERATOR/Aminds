#!/usr/bin/env bash
#
# check_consumers_r0592.sh - R0592 AT-15 (ADR-0097 KS-5; Gate 2 F1): NO CONSUMER DEPENDS ON THE ROM OR PASSES ITS PATH. Runs docs/gate2/f1_inventory.py's own derivation (the scripts the verify
# target and ctest run, one hop included) on the final tree and asserts mechanically:
#   (a) no recipe script has, on a non-comment line, `AMINDS_KICKSTART_ROM=` followed by anything but ON or OFF - except the ONE whitelisted line, the base side of check_cck_structure.sh's cbuild
#       (`"-DAMINDS_KICKSTART_ROM=${4}"`, KS-5.2 K); R0592's own tests (the refusal of a path is theirs to type) are outside this rule;
#   (b) no class C, D or S script tests the ROM file's presence or prints a SKIP for its absence (a non-comment line with ROM and "not present", "is required", `-f "${ROM}"`, or `skip(`);
#   (c) every class H script's text equals the base's (git diff dd7689d3 empty) - the host replays read the ROM by path, unchanged - except R0592's own;
#   (d) class I follows KS-5.3: the thirteen retired ctest lines are comments naming ADR-0097 and no add_test of those names exists; check_off_identity_r0592.sh is registered in ctest and verify;
#   (e) every consumer the derivation finds is listed in docs/gate3/inventory_final.txt (the committed table), with its class.
# MUTANTS (a scratch repository copy of the files each rule reads): M1 `-DAMINDS_KICKSTART_ROM=/x/y.rom` typed into a class C script -> (a); M2 a `-f "${ROM}"` test in a class S script -> (b);
# M3 a class H script edited -> (c); M4 a retired add_test restored -> (d); M5 a consumer missing from the table -> (e).
# Usage: bash check_consumers_r0592.sh [tree-root]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
exec python3 -I -B - "${ROOT}" <<'PY'
import contextlib, io, os, re, runpy, shutil, subprocess, sys, tempfile
ROOT = sys.argv[1]
BASE = "dd7689d3"
FAILS = []
def ok(c, row, msg):
    print("  [%s] %s %s" % ("PASS" if c else "FAIL", row, msg))
    if not c: FAILS.append(row)
RETIRED = ["r0567_identity", "r0568_identity", "flip_identity", "cores_offbuild_identity", "r0570_identity", "r0572_identity", "r0576_identity", "r0577_rp_identity", "r0577_identity",
           "r0578_identity", "r0575_identity", "cores_default_identity", "r0546_off_identity"]
def analyse(root):
    """returns (rows, problems): rows = [(class, path)], problems = {rule: [text]}"""
    inv = os.path.join(root, "releases/R0592_Kickstart_From_SD/docs/gate2/f1_inventory.py")
    cwd = os.getcwd(); out = io.StringIO()
    try:
        with contextlib.redirect_stdout(out):
            g = runpy.run_path(inv, run_name="f1")
    finally:
        os.chdir(cwd)
    rows = [(l[0], l[2:].split()[0]) for l in out.getvalue().split("\n") if re.match(r"^[A-Z] \S", l) and "/" in l.split()[1] and l.split()[1].endswith((".sh", ".py"))]
    exist = g["exist"]
    P = {"a": [], "b": [], "c": [], "d": [], "e": []}
    def code_lines(p):
        for n, l in enumerate(open(os.path.join(root, p), encoding="utf-8", errors="replace").read().split("\n"), 1):
            if not l.lstrip().startswith("#"): yield n, l
    clsmap = dict((p, c) for c, p in rows)
    for p in exist:
        if p.startswith("releases/R0592_Kickstart_From_SD/tests/") or clsmap.get(p) == "R": continue   # R: RB7 COUNTS the path spelling in R0540's unedited history scripts, it passes no path (KS-5.2 R)
        for n, l in code_lines(p):
            for m in re.finditer(r"AMINDS_KICKSTART_ROM=(\S*)", l):
                v = m.group(1)
                if re.match(r"^\"?(ON|OFF)\b", v) or v.startswith("${4}") and p.endswith("check_cck_structure.sh"): continue
                if re.match(r"^(<|\.\.\.|\$\{?[A-Za-z_]*\}?\"?\)?$)", v) and False: continue
                P["a"].append("%s:%d: %s" % (p, n, l.strip()[:110]))
    cls = dict((p, c) for c, p in rows)
    for p, c in cls.items():
        if c in "CDS" and not p.startswith("releases/R0592_"):
            for n, l in code_lines(p):
                if "ROM" in l and (re.search(r"not present|is required|-f \"?\$\{?ROM", l) or re.search(r"\bskip\(", l) and "ROM" in l):
                    P["b"].append("%s:%d: %s" % (p, n, l.strip()[:110]))
        if c == "H" and not p.startswith("releases/R0592_"):
            if subprocess.run(["git", "-C", root, "cat-file", "-e", "%s:%s" % (BASE, p)], capture_output=True).returncode != 0: continue   # new in R0592 (a tool of its own): no base text
            r = subprocess.run(["git", "-C", root, "diff", "--quiet", BASE, "--", p])
            if r.returncode != 0: P["c"].append(p)
    cm = open(os.path.join(root, "CMakeLists.txt"), encoding="utf-8").read()
    for n in RETIRED:
        if re.search(r"^add_test\(NAME %s " % re.escape(n), cm, re.M): P["d"].append("%s is registered" % n)
        if ("[Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: %s compared" % n) not in cm: P["d"].append("%s has no retirement comment" % n)
    if "add_test(NAME r0592_off_identity " not in cm or "check_off_identity_r0592.sh ${CMAKE_SOURCE_DIR}\n" not in cm[cm.find("add_custom_target(verify"):]: P["d"].append("check_off_identity_r0592.sh is not registered in ctest and verify")
    tp = os.path.join(root, "releases/R0592_Kickstart_From_SD/docs/gate3/inventory_final.txt")
    table = open(tp, encoding="utf-8").read() if os.path.exists(tp) else ""
    for c, p in rows:
        if not re.search(r"^%s %s\b" % (c, re.escape(p)), table, re.M): P["e"].append("%s %s" % (c, p))
    return rows, P
print("=== R0592 AT-15: no consumer depends on the ROM or passes its path ===")
rows, P = analyse(ROOT)
ok(len(rows) > 30, "AT-15", "the derivation finds %d consumers (a vacuous pass is refused below 30)" % len(rows))
for r, d in (("a", "no `AMINDS_KICKSTART_ROM=<path>` in any recipe script (but the one whitelisted cbuild line)"), ("b", "no class C, D or S script tests the ROM's presence or SKIPs on its absence"),
             ("c", "every class H script equals the base's text"), ("d", "class I follows KS-5.3: thirteen retirements are comments, the OFF-identity rows are registered"),
             ("e", "every consumer is in docs/gate3/inventory_final.txt with its class")):
    ok(not P[r], "AT-15(%s)" % r, d + ("" if not P[r] else ": " + "; ".join(P[r][:4])))
# mutants on a scratch repository of the files the rules read
W = tempfile.mkdtemp(prefix="r0592_cons.", dir=os.environ.get("TMPDIR", "/tmp"))
try:
    def scratch():
        s = os.path.join(W, "t"); shutil.rmtree(s, ignore_errors=True)
        subprocess.run(["git", "clone", "-q", "--no-hardlinks", "--no-checkout", ROOT, s], capture_output=True)
        subprocess.run(["git", "-C", s, "checkout", "-q", "--detach", subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()], capture_output=True)
        # the working tree's uncommitted state is the tree under test: copy the files the rules read over the checkout
        for rel in subprocess.run(["git", "-C", ROOT, "ls-files", "-m", "-o", "--exclude-standard"], capture_output=True, text=True).stdout.split("\n"):
            if rel and os.path.isfile(os.path.join(ROOT, rel)):
                os.makedirs(os.path.dirname(os.path.join(s, rel)) or s, exist_ok=True); shutil.copy(os.path.join(ROOT, rel), os.path.join(s, rel))
        subprocess.run(["git", "-C", s, "fetch", "-q", ROOT, BASE], capture_output=True)
        return s
    def edit(s, rel, a, b):
        p = os.path.join(s, rel); t = open(p, encoding="utf-8").read(); assert t.count(a) >= 1, (rel, t.count(a)); open(p, "w", encoding="utf-8").write(t.replace(a, b, 1))
    for mid, rule, fn in (
        ("M1", "a", lambda s: edit(s, "releases/R0559_Lazy_Audio/tests/target/check_audio_loop_split.sh", "F)  echo \"-DAMINDS_IMAGE_NAME=r0559-bench-f -DAMINDS_KICKSTART_ROM=ON", "F)  echo \"-DAMINDS_IMAGE_NAME=r0559-bench-f -DAMINDS_KICKSTART_ROM=/x/y.rom")),
        ("M2", "b", lambda s: edit(s, "tests/check_smp_flip.sh", "set -u\n", "set -u\n[ -f \"${ROM}\" ] || { echo 'the ROM is required'; exit 2; }\n")),
        ("M3", "c", lambda s: open(os.path.join(s, "releases/R0541_Denise_Core1/tests/host/oracle_cores.sh"), "a").write("# touched\n")),
        ("M4", "d", lambda s: edit(s, "CMakeLists.txt", "# [Retired by ADR-0097 (R0592, KS-5.3), RATIFIED by Francesco 2026-12-15: r0575_identity compared", "add_test(NAME r0575_identity COMMAND true)\n# [x")),
        ("M5", "e", lambda s: edit(s, "releases/R0592_Kickstart_From_SD/docs/gate3/inventory_final.txt", "check_cores_options.sh", "check_cores_options_x.sh"))):
        s = scratch()
        try: fn(s)
        except Exception as e:
            ok(False, "AT-15(M)", "%s: the mutant could not be made: %s" % (mid, e)); continue
        _, PM = analyse(s)
        ok(bool(PM[rule]), "AT-15(M)", "%s KILLED by rule (%s)" % (mid, rule) if PM[rule] else "%s SURVIVED rule (%s)" % (mid, rule))
finally:
    shutil.rmtree(W, ignore_errors=True)
print("R0592 AT-15: %s" % ("ALL CHECKS PASS" if not FAILS else "FAIL (%s)" % ", ".join(sorted(set(FAILS)))))
sys.exit(1 if FAILS else 0)
PY
