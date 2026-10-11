#!/usr/bin/env bash
# R0540 (specs/reference_baseline.md section 5.1; ADR-0079 D7, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i
# gruppi, 256; Manifest: (a).") - THE RECIPE'S STRUCTURAL CHECKS RB1-RB12, on tests/target/build_reference_images.sh and its two companions
# (reference_hal_commit.txt, reference_identity.out). Each rule prints [PASS] or [FAIL]; a part that cannot run prints [SKIP] and never passes
# silently (Gate 4 accepts no SKIP). Exit 0 no FAIL, 1 a FAIL.
#   RB1 the HAL commit, its ancestry, its machine tree, its reason line     RB7  the ROM only as -DAMINDS_KICKSTART_ROM=, never copied
#   RB2 no git-apply route; patch -p1 --fuzz=0 after a --dry-run           RB8  rm -rf before each build-r0540-<arm>-<key>; ignored by git
#   RB3 the patch list from reference/corrections/ in name order, sha256    RB9  git archive into a mktemp -d outside every repository
#   RB4 stage 4's diffs, counts, hashes; --identity-only exits 0            RB10 the per-image checks and the boot-image check
#   RB5 the committed reference_identity.out                                RB11 the order R F F R R F, the stops, the three diskettes
#   RB6 the configure options of both arms, equal-length names, no SMP     RB12 no ROM, ADF, firmware or image file tracked
# Environment (a mutation runner's scratch copy): RB_TARGET_DIR (default ../target), RB_REPO (default the repository holding this file),
#   RB_LSFILES_ROOT (the repository RB12 lists; default RB_REPO). The identity run of RB4 and RB9 uses TMPDIR, which must lie outside every
#   repository.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export RB_HERE="${HERE}"
export RB_TARGET_DIR="${RB_TARGET_DIR:-$(cd "${HERE}/../target" && pwd)}"
export RB_REPO="${RB_REPO:-$(cd "${HERE}/../../../.." && pwd)}"
export RB_LSFILES_ROOT="${RB_LSFILES_ROOT:-${RB_REPO}}"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile

T = os.environ["RB_TARGET_DIR"]
REPO = os.environ["RB_REPO"]
LSROOT = os.environ["RB_LSFILES_ROOT"]
RECIPE = os.path.join(T, "build_reference_images.sh")
HALF = os.path.join(T, "reference_hal_commit.txt")
IDOUT = os.path.join(T, "reference_identity.out")
HAL = "40be259d"
res = {}


def say(rule, status, msg):
    print("  [%s] %s %s" % (status, rule, msg))
    if status == "FAIL" or (status == "SKIP" and res.get(rule) != "FAIL"):
        res[rule] = status
    else:
        res.setdefault(rule, "PASS")


def git(*a, cwd=REPO):
    r = subprocess.run(["git", "-C", cwd] + list(a), capture_output=True, text=True)
    return r.returncode, r.stdout


src = open(RECIPE, encoding="utf-8").read()
phys = src.split("\n")
code = [l for l in phys if not l.lstrip().startswith("#")]
logical, cur = [], ""
for l in code:
    if l.rstrip().endswith("\\"):
        cur += l.rstrip()[:-1] + " "
    else:
        logical.append(cur + l)
        cur = ""


def stage(n):
    """the code lines of stage n (between its marker comment and the next one)"""
    m = re.search(r"# -+ stage %d\n(.*?)(?=\n# -+ stage \d|\Z)" % n, src, re.S)
    return [l for l in (m.group(1).split("\n") if m else []) if not l.lstrip().startswith("#")]


def has(lines, s):
    return any(s in l for l in lines)


have_git = git("rev-parse", "--git-dir")[0] == 0
named = None
for l in open(os.path.join(REPO, "reference", "README.md"), encoding="utf-8"):
    m = re.match(r"^\*\*Named commit: `([0-9a-f]*)`", l)
    if m:
        named = m.group(1)
        break
manifest = {}
for l in open(os.path.join(REPO, "reference", "MANIFEST.sha256"), encoding="utf-8"):
    h, f = l.split()
    manifest[f] = h
prefixes = ",".join(manifest[f][:8] for f in sorted(f for f in manifest if f.startswith("corrections/") and f.endswith(".patch")))

print("=== R0540 check_reference_recipe: RB1-RB12 on %s ===" % RECIPE)
# ---- RB1
hl = open(HALF, encoding="utf-8").read().split("\n")
val = [l.strip() for l in hl if l.strip() and not l.startswith("#")]
reason = " ".join(l for l in hl if l.startswith("#"))
if val == [HAL]:
    say("RB1", "PASS", "reference_hal_commit.txt names %s" % HAL)
else:
    say("RB1", "FAIL", "reference_hal_commit.txt names %r, not [%r]" % (val, HAL))
if "last commit whose machine tree equals" in reason and "50 Hz" not in reason:
    say("RB1", "PASS", "its reason line says 'last commit whose machine tree equals' and not '50 Hz'")
else:
    say("RB1", "FAIL", "its reason line %r must say 'last commit whose machine tree equals' and must not say '50 Hz'" % reason)
if have_git and val:
    rc, _ = git("merge-base", "--is-ancestor", val[0], "HEAD")
    say("RB1", "PASS" if rc == 0 else "FAIL", "%s is %san ancestor of HEAD" % (val[0], "" if rc == 0 else "NOT "))
    rc, _ = git("diff", "--quiet", named, val[0], "--", "src/machine", "include/aminds")
    say("RB1", "PASS" if rc == 0 else "FAIL", "git diff %s %s -- src/machine include/aminds is %s" % (named, val[0], "empty" if rc == 0 else "NOT empty"))
else:
    say("RB1", "SKIP", "no git repository at %s: ancestry and machine-tree diff not checked" % REPO)
# ---- RB2
if "git apply" in src:
    say("RB2", "FAIL", "the recipe contains 'git apply' (R-REF-APPLY)")
else:
    say("RB2", "PASS", "no 'git apply' anywhere in the recipe")
unq = lambda l: re.sub(r'"[^"]*"', '""', l)          # the invocations, not the messages that name them
inv = [l for l in logical if re.search(r"(?:^|[\s(;&|])patch\s+-p", unq(l))]
calls = [m for l in inv for m in re.findall(r"patch\s+-p[^<)]*", unq(l))]
if calls and all("--fuzz=0" in c for c in calls):
    say("RB2", "PASS", "every patch invocation carries --fuzz=0 (%d)" % len(calls))
else:
    say("RB2", "FAIL", "a patch invocation without --fuzz=0, or none: %s" % calls)
pair = [l for l in inv if re.search(r'patch -p1 --fuzz=0 --dry-run < "\$P"\s*\)[^(]*?&&\s*\(\s*cd "\$\{X\}/ref" && patch -p1 --fuzz=0 < "\$P"', l)]
if len(pair) == 1 and len(inv) == 1:
    say("RB2", "PASS", "each patch is applied by patch -p1 --fuzz=0 only after its --dry-run succeeds (one && chain)")
else:
    say("RB2", "FAIL", "no single 'patch -p1 --fuzz=0 --dry-run ... && ... patch -p1 --fuzz=0' chain (found %d chain(s), %d patch line(s))" % (len(pair), len(inv)))
# ---- RB3
s2 = stage(2)
lst = [l for l in s2 if "reference/corrections" in l and "*.patch" in l]
if len(lst) == 1 and "LC_ALL=C sort)" in lst[0] and not re.search(r"sort\s+-\w*r", lst[0]):
    say("RB3", "PASS", "the patch list is reference/corrections/*.patch in name order (LC_ALL=C sort)")
else:
    say("RB3", "FAIL", "the patch list is not read from reference/corrections/ in name order: %s" % lst)
ok3 = (has(s2, 'sha256sum "${REPO}/reference/corrections/${p}"') and has(s2, 'corrections/${p}') and has(s2, "MANIFEST.sha256")
       and has(s2, '[ "${have}" = "${want}" ] || fail'))
say("RB3", "PASS" if ok3 else "FAIL", "each patch's sha256 is compared with its line in reference/MANIFEST.sha256, failing closed")
# ---- RB4
s4 = stage(4)
ok4 = (has(s4, 'diff -r "${X}/ref/src/machine" "${REPO}/reference/src/machine"') and has(s4, 'diff -r "${X}/ref/include/aminds" "${REPO}/reference/include/aminds"'))
say("RB4", "PASS" if ok4 else "FAIL", "stage 4 holds both diff -r calls on the patched extract against reference/")
okc = has(s4, '[ "${NM_X}" -eq "${NM_R}" ] && [ "${NI_X}" -eq "${NI_R}" ] || fail')
say("RB4", "PASS" if okc else "FAIL", "stage 4 compares the file counts of both trees, failing closed")
okm = has(s4, "MANIFEST.sha256") and has(s4, '[ "${have}" = "${want}" ] || fail') and has(s4, '[ "${NMAN}" -eq "${NLIST}" ] || fail')
say("RB4", "PASS" if okm else "FAIL", "stage 4 hashes every extracted file against reference/MANIFEST.sha256, and counts them")
if shutil.which("patch") and have_git:
    env = dict(os.environ, R0540_REPO=REPO)
    r = subprocess.run(["bash", RECIPE, "--identity-only"], capture_output=True, text=True, env=env, timeout=600)
    idl = [l for l in r.stdout.split("\n") if l.startswith("IDENTITY: PASS")]
    good = r.returncode == 0 and len(idl) == 1 and " machine_files=11 include_files=17 manifest=ok" in idl[0]
    say("RB4", "PASS" if good else "FAIL", "--identity-only on the repository exits %d %s" % (
        r.returncode, ("printing " + idl[0]) if idl else ("- last lines: " + " | ".join(r.stdout.strip().split("\n")[-2:]))))
    IDRUN = r.stdout
else:
    say("RB4", "SKIP", "the identity run needs 'patch' and the repository's git objects")
    IDRUN = None
# ---- RB5
if os.path.isfile(IDOUT):
    io = open(IDOUT, encoding="utf-8").read()
    m = re.search(r"^IDENTITY: PASS named=(\S+) hal=(\S+) patches=(\S+) machine_files=(\d+) include_files=(\d+) manifest=ok$", io, re.M)
    want = (named, HAL, prefixes, "11", "17")
    if m and m.groups() == want and "[FAIL]" not in io:
        say("RB5", "PASS", "reference_identity.out holds IDENTITY: PASS with named=%s hal=%s patches=%s (= reference/MANIFEST.sha256) 11 and 17" % want[:3])
    else:
        say("RB5", "FAIL", "reference_identity.out: %s, want %s" % (m.groups() if m else "no IDENTITY: PASS line", want))
    if IDRUN is not None:
        same = IDRUN.strip() == io.strip()
        say("RB5", "PASS" if same else "FAIL", "reference_identity.out equals a fresh --identity-only run %s" % ("line for line" if same else "- it does NOT"))
else:
    say("RB5", "FAIL", "reference_identity.out is missing")
# ---- RB6
cfg = [l for l in logical if re.search(r"\bcmake -B\b", l)]
if len(cfg) == 1:
    c = cfg[0]
    need = ["-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF", '"-DAMINDS_IMAGE_NAME=$(name_of "${arm}")"', '"-DAMINDS_DISK_IMAGE=${disk}"',
            '-DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake"']
    miss = [n for n in need if n not in c]
    say("RB6", "PASS" if not miss else "FAIL", "one configure line serves both arms with %s" % ("the four options, the name, the diskette and the toolchain file" if not miss else "MISSING %s" % miss))
else:
    say("RB6", "FAIL", "%d 'cmake -B' configure lines, want exactly 1 (both arms)" % len(cfg))
def fn(name):
    m = re.search(r"^%s\(\) \{.*?\n\}" % name, src, re.M | re.S)
    return m.group(0) if m else ""
names = dict(re.findall(r'^\s+([rf])\) echo "([^"]*)" ;;', fn("name_of"), re.M))
trees = dict(re.findall(r'^\s+([rf])\) echo "([^"]*)" ;;', fn("tree_of"), re.M))
okn = names.get("r") == "r0540-bench-r" and names.get("f") == "r0540-bench-f" and len(names["r"]) == len(names["f"])
say("RB6", "PASS" if okn else "FAIL", "the image names are r0540-bench-r and r0540-bench-f, of equal length (%s)" % names)
oka = has(stage(5), 't="$(tree_of "${arm}")"') and trees == {"r": "${X}/ref", "f": "${X}/f"} and has(code, 'X="$(cd "${X}" && pwd)"')
say("RB6", "PASS" if oka else "FAIL", "each arm builds from its own extracted tree (r: ${X}/ref, f: ${X}/f; %s) and the toolchain file is absolute (X made absolute by cd && pwd)" % trees)
say("RB6", "FAIL" if "-DAMINDS_SMP" in src else "PASS", "%s -DAMINDS_SMP in the recipe (neither arm names it)" % ("a" if "-DAMINDS_SMP" in src else "no"))
# ---- RB7
romlines = [l for l in code if re.search(r"\$\{?ROM\b", l)]
bad = [l.strip() for l in romlines if re.search(r"\b(cp|cat|dd|install|ln|tee|rsync|mv)\b", l) or re.search(r"(?<![0-9&])>(?!&)(?!\s*/dev/null)", l)]
nrom = sum(l.count('"-DAMINDS_KICKSTART_ROM=${ROM}"') for l in code)
if not bad and nrom == 1:
    say("RB7", "PASS", "the ROM appears only as -DAMINDS_KICKSTART_ROM=${ROM} (once) and in its existence test - never copied, catted or redirected")
else:
    say("RB7", "FAIL", "the ROM is used otherwise: %s (%d -DAMINDS_KICKSTART_ROM=${ROM})" % (bad, nrom))
# ---- RB8
s5 = stage(5)
i_d = next((i for i, l in enumerate(s5) if 'd="${OUT}/build-r0540-${arm}-${key}"' in l), None)
i_rm = next((i for i, l in enumerate(s5) if re.match(r'^\s*rm -rf "\$\{d\}"\s*$', l)), None)
i_cm = next((i for i, l in enumerate(s5) if 'cmake -B "${d}"' in l), None)
ok8 = None not in (i_d, i_rm, i_cm) and i_d < i_rm < i_cm
say("RB8", "PASS" if ok8 else "FAIL", "each build directory is build-r0540-<arm>-<key> and is rm -rf'd before cmake -B (lines %s, %s, %s)" % (i_d, i_rm, i_cm))
if have_git:
    rc, _ = git("check-ignore", "-q", "build-r0540-r-sota/")
    say("RB8", "PASS" if rc == 0 else "FAIL", "git check-ignore build-r0540-r-sota/ %s" % ("succeeds" if rc == 0 else "FAILS"))
else:
    say("RB8", "SKIP", "no git repository: check-ignore not run")
# ---- RB9
mk = [l for l in code if "mktemp -d" in l]
ok9 = len(mk) == 1 and 'mktemp -d "${TMPDIR:-/tmp}/r0540_ref.XXXXXX"' in mk[0] and not re.search(r"REPO|HERE|OUT", mk[0])
say("RB9", "PASS" if ok9 else "FAIL", "the extract is one mktemp -d under ${TMPDIR:-/tmp}, never under the repository: %s" % [m.strip() for m in mk])
okx = (has(code, 'git -C "${REPO}" archive "${REF_HAL}" -- ${DIRS_R} | tar -x -C "${X}/ref"') and has(code, 'git -C "${REPO}" archive "${FCOMMIT}" -- ${DIRS_F} | tar -x -C "${X}/f"'))
dr = re.search(r'^DIRS_R="([^"]*)"', src, re.M)
df = re.search(r'^DIRS_F="([^"]*)"', src, re.M)
okl = bool(dr and df and "tests/execution/frozen" in dr.group(1).split() and "tests/execution/frozen" in df.group(1).split())
say("RB9", "PASS" if okx and okl else "FAIL", "both arms are extracted by git archive into the mktemp directory, both lists hold tests/execution/frozen")
okg = has(stage(3), 'if git -C "${X}" rev-parse --is-inside-work-tree') and has(stage(0), 'if git -C "${TMPDIR:-/tmp}" rev-parse --is-inside-work-tree')
say("RB9", "PASS" if okg else "FAIL", "stages 0 and 3 refuse a TMPDIR or an extract inside a work tree (the recipe's guard)")
if shutil.which("patch") and have_git and shutil.which("git"):
    w = tempfile.mkdtemp(prefix="r0540_rb9.")
    try:
        subprocess.run(["git", "init", "-q", w], check=True, capture_output=True)
        env = dict(os.environ, R0540_REPO=REPO, TMPDIR=w)
        r = subprocess.run(["bash", RECIPE, "--identity-only"], capture_output=True, text=True, env=env, timeout=600)
        refused = r.returncode != 0 and "inside a repository's work tree" in r.stdout and "IDENTITY: PASS" not in r.stdout
        left = [x for x in os.listdir(w) if x != ".git"]
        say("RB9", "PASS" if refused and not left else "FAIL", "with TMPDIR inside a repository the recipe %s (exit %d)%s" % (
            "refuses (stage 0 or 3)" if refused else "DOES NOT refuse", r.returncode, "" if not left else ", and leaves %s behind" % left))
    finally:
        shutil.rmtree(w, ignore_errors=True)
else:
    say("RB9", "SKIP", "the refusal run needs 'patch' and git")
# ---- RB10
need10 = {
    "R: no ' smp=' in the image": 'grep -qF " smp="; [ $? -ne 0 ]',
    "R: no 'pmu: ' in the image": 'grep -qF "pmu: "; [ $? -ne 0 ]',
    "R: no 'R0535 secondary release' configure line": 'grep -qF "R0535 secondary release" "${d}/r0540.cfg.log"; [ $? -ne 0 ]',
    "F: 'R0535 secondary release: ON'": 'grep -qF "R0535 secondary release: ON" "${d}/r0540.cfg.log"; echo $?',
    "F: ' smp=on' in the image": 'grep -qF " smp=on"; echo $?',
    "F: no research token": 'grep -qE "smp-fault-test=on|smp-bar=on|line-profile=on"; [ $? -ne 0 ]',
    "the arm's own boot-image check on each image": 'bash "${t}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}"',
}
miss = [k for k, v in need10.items() if not has(s5, v)]
say("RB10", "PASS" if not miss else "FAIL", "the per-image checks are present in stage 5's loop%s" % ("" if not miss else ": MISSING %s" % miss))
# ---- RB11
ob = re.search(r"^ORDER=\(\n(.*?)\n\)", src, re.M | re.S)
order = re.findall(r'"([^"]*)"', ob.group(1)) if ob else []
want11 = ["r|sota|180|State of the Art (Spaceballs).adf", "f|sota|180|State of the Art (Spaceballs).adf", "f|capricorn|205|Capricorn One (Cydonia).adf",
          "r|capricorn|205|Capricorn One (Cydonia).adf", "r|wb13|200|Wb13_1.adf", "f|wb13|200|Wb13_1.adf"]
ok11 = order == want11 and has(s5, 'for spec in "${ORDER[@]}"; do')
say("RB11", "PASS" if ok11 else "FAIL", "the six images in the order R F F R R F, stops 180/180/205/205/200/200, the three diskettes%s" % ("" if ok11 else ": found %s" % order))
# ---- RB12
rel = "releases/R0540_Cores_Allocation"
if git("rev-parse", "--git-dir", cwd=LSROOT)[0] == 0:
    BAD = re.compile(r"(\.rom|\.adf|/kickstart_image\.h|/kernel8\.img|\.elf)$", re.I)
    tracked = git("ls-files", "--", rel, cwd=LSROOT)[1].split("\n")
    others = git("ls-files", "--others", "--exclude-standard", "--", rel, cwd=LSROOT)[1].split("\n")
    bt = [f for f in tracked if f and BAD.search(f)]
    bo = [f for f in others if f and BAD.search(f)]
    say("RB12", "PASS" if not bt else "FAIL", "no *.rom, *.adf, kickstart_image.h, kernel8.img or *.elf tracked under %s%s" % (rel, "" if not bt else ": %s" % bt))
    say("RB12", "PASS" if not bo else "FAIL", "... nor untracked and unignored there (a 'git add' would take it)%s" % ("" if not bo else ": %s" % bo))
else:
    say("RB12", "SKIP", "no git repository at %s" % LSROOT)
rules = ["RB%d" % i for i in range(1, 13)]
nf = [r for r in rules if res.get(r) == "FAIL"]
ns = [r for r in rules if res.get(r) == "SKIP"]
print("check_reference_recipe: %d rules, %d failed%s, %d with a skipped part%s" % (len(rules), len(nf), (" (%s)" % ",".join(nf)) if nf else "", len(ns), (" (%s)" % ",".join(ns)) if ns else ""))
sys.exit(1 if nf else 0)
PYEOF
