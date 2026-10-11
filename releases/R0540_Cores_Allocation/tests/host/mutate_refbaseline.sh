#!/usr/bin/env bash
#
# R0540 (specs/reference_baseline.md sections 5.2 and 4.5; ADR-0079 D7, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a
# tutti i gruppi, 256; Manifest: (a).") - THE MUTANTS of R0540's own checks: the recipe's structural check RB1-RB12 (check_reference_recipe.sh)
# and the rule script's self-test (reference_sitting_rule.py --selftest). R0535-R0539's pattern: a scratch copy of the release's tests/, one
# change, run, record WHICH rule or case failed, discard. A mutant counts as KILLED only if a rule or case it TARGETS is among the failures (the
# NAMED column; ADR-0078 D7.5 (3)); a kill by another rule alone is NOT-TARGETED and fails the run. The unmutated copy must pass FIRST
# (RB1-RB12 with no FAIL and no SKIP, the self-test with no failed case). An edit whose anchor is not found is an ERROR of the runner (exit 2),
# never a pass.
#   The listed mutants of section 5.2 (M01-M16) and of section 4.5 (S01-S17), then the additions of this Gate 3 (M17-M24, S18-S23), each stated.
#   The scratch copy lives under TMPDIR (outside every repository: the identity runs of RB4 and RB9 extract there); the repository itself is
#   read (git objects, reference/) and never modified. M16 ("a .adf committed") is staged in a throwaway git repository holding a copy of the
#   release's tests and an EMPTY file named x.adf (no ADF byte), which RB12 is pointed at (RB_LSFILES_ROOT).
#
# Usage: bash mutate_refbaseline.sh [repo-root] [id ...]      exit 0 every mutant killed by its target, 1 otherwise, 2 a runner error
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export MR_ROOT="${ROOT}"
export MR_ONLY="$*"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile, atexit

ROOT = os.environ["MR_ROOT"]
ONLY = set(os.environ.get("MR_ONLY", "").split())
REL = "releases/R0540_Cores_Allocation/tests"
W = tempfile.mkdtemp(prefix="r0540_mut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
T = os.path.join(W, "t")
TGT = os.path.join(T, REL, "target")
HOST = os.path.join(T, REL, "host")
RECIPE = REL + "/target/build_reference_images.sh"
HALF = REL + "/target/reference_hal_commit.txt"
IDOUT = REL + "/target/reference_identity.out"
RULE = REL + "/host/reference_sitting_rule.py"


def fresh():
    shutil.rmtree(T, ignore_errors=True)
    os.makedirs(os.path.join(T, REL))
    for d in ("target", "host"):
        shutil.copytree(os.path.join(ROOT, REL, d), os.path.join(T, REL, d))


def edit(path, old, new, count=1):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, path, old))
        sys.exit(2)
    open(p, "w", encoding="utf-8").write(s.replace(old, new))


def resub(path, rx, repl, flags=re.M):
    p = os.path.join(T, path)
    s = open(p, encoding="utf-8").read()
    s2, n = re.subn(rx, repl, s, count=1, flags=flags)
    if n != 1:
        print("ERROR (runner, not a pass): pattern not found in %s: %s" % (path, rx))
        sys.exit(2)
    open(p, "w", encoding="utf-8").write(s2)


def run(cmd, env=None, timeout=900):
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(cmd, capture_output=True, text=True, env=e, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


LSROOT = [None]


def structural():
    env = {"RB_TARGET_DIR": TGT, "RB_REPO": ROOT}
    if LSROOT[0]:
        env["RB_LSFILES_ROOT"] = LSROOT[0]
    rc, out = run(["bash", os.path.join(HOST, "check_reference_recipe.sh")], env)
    fails = sorted(set(re.findall(r"\[FAIL\] (RB\d+)", out)), key=lambda x: int(x[2:]))
    skips = sorted(set(re.findall(r"\[SKIP\] (RB\d+)", out)))
    if rc and not fails:
        fails.append("check-error")
    return rc, fails, skips, out


def selftest():
    rc, out = run([sys.executable, "-I", "-B", os.path.join(HOST, "reference_sitting_rule.py"), "--selftest"], {"R0540_REPO": ROOT}, timeout=600)
    fails = sorted(set(re.findall(r"^\s+\[FAIL\] (C\d+b?)\b", out, re.M)))
    if rc and not fails:
        fails.append("selftest-error")
    return rc, fails, out


def stage_adf():
    """M16: a throwaway repository holding the release's tests and an empty x.adf, staged (git ls-files lists it)"""
    L = os.path.join(W, "lsroot")
    shutil.rmtree(L, ignore_errors=True)
    shutil.copytree(os.path.join(T, REL), os.path.join(L, REL))
    open(os.path.join(L, REL, "target", "x.adf"), "w").close()
    subprocess.run(["git", "init", "-q", L], check=True, capture_output=True)
    subprocess.run(["git", "-C", L, "add", "-A"], check=True, capture_output=True)
    LSROOT[0] = L


M = []


def mk(i, kind, named, fn, what):
    M.append((i, kind, named, fn, what))


CHAIN = '( cd "${X}/ref" && patch -p1 --fuzz=0 --dry-run < "$P" ) >/dev/null 2>&1 && ( cd "${X}/ref" && patch -p1 --fuzz=0 < "$P" ) >/dev/null 2>&1'
# ---- section 5.2: the recipe's mutants, each with the rule it targets
mk("M01", "S", ["RB2"], lambda: edit(RECIPE, CHAIN, '( cd "${X}/ref" && git apply --check "$P" ) >/dev/null 2>&1 && ( cd "${X}/ref" && git apply "$P" ) >/dev/null 2>&1'),
   "git apply substituted for patch")
mk("M02", "S", ["RB2"], lambda: edit(RECIPE, '&& ( cd "${X}/ref" && patch -p1 --fuzz=0 < "$P" )', '&& ( cd "${X}/ref" && patch -p1 < "$P" )'), "--fuzz=0 dropped")
mk("M03", "S", ["RB2"], lambda: edit(RECIPE, '( cd "${X}/ref" && patch -p1 --fuzz=0 --dry-run < "$P" ) >/dev/null 2>&1 && ', ''), "the dry run dropped")
mk("M04", "S", ["RB3"], lambda: resub(RECIPE, r'^    \[ -n "\$\{want\}" \] && \[ "\$\{have\}" = "\$\{want\}" \] \|\| fail "stage 2: .*\n', ''),
   "the sha256 check against the manifest removed")
mk("M05", "S", ["RB3"], lambda: edit(RECIPE, 'ls -1 -- *.patch | LC_ALL=C sort)', 'ls -1 -- *.patch | LC_ALL=C sort -r)'), "the patch order reversed")
mk("M06", "S", ["RB4"], lambda: edit(RECIPE, '    P="${REPO}/reference/corrections/${p}"\n', '    P="${REPO}/reference/corrections/${p}"\n    [ "${p}" = R0531_last_sector.patch ] && continue\n'),
   "one patch skipped (the identity run must fail)")
mk("M07", "S", ["RB4"], lambda: (edit(RECIPE, 'diff -r "${X}/ref/src/machine" "${REPO}/reference/src/machine"',
                                      'mkdir -p "${X}/raw" && git -C "${REPO}" archive "${REF_HAL}" -- src/machine include/aminds | tar -x -C "${X}/raw"; diff -r "${X}/raw/src/machine" "${REPO}/reference/src/machine"')),
   "the identity diff -r pointed at the unpatched extract")
mk("M08", "S", ["RB4"], lambda: resub(RECIPE, r'^\[ "\$\{NM_X\}" -eq "\$\{NM_R\}" \] && .*\n', ''), "the file-count comparison removed")
mk("M09", "S", ["RB6"], lambda: (edit(RECIPE, '    rm -rf "${d}"\n', '    EXTRA=""; [ "${arm}" = r ] && EXTRA="-DAMINDS_SMP=ON"\n    rm -rf "${d}"\n'),
                                 edit(RECIPE, '-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > ', '-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF ${EXTRA} > ')),
   "-DAMINDS_SMP=ON added to the R arm")
mk("M10", "S", ["RB6"], lambda: edit(RECIPE, 'f) echo "r0540-bench-f" ;;', 'f) echo "r0540-bench-fast" ;;'), "image names of unequal length")
mk("M11", "S", ["RB7"], lambda: edit(RECIPE, '    mkdir -p "${d}"\n', '    mkdir -p "${d}"\n    cp "${ROM}" "${d}/kickstart.rom"\n'), "the ROM copied into the build directory")
mk("M12", "S", ["RB8"], lambda: edit(RECIPE, '    rm -rf "${d}"\n', ''), "rm -rf removed")
mk("M13", "S", ["RB9"], lambda: edit(RECIPE, 'mktemp -d "${TMPDIR:-/tmp}/r0540_ref.XXXXXX"', 'mktemp -d "${HERE}/r0540_ref.XXXXXX"'), "the extract made inside the repository (beside the recipe)")
mk("M14", "S", ["RB10"], lambda: resub(RECIPE, r'^        check "\$\(echo "\$\{S\}" \| grep -qF " smp="; .*\n', ''), "the R arm's smp= check removed")
mk("M15", "S", ["RB11"], lambda: resub(RECIPE, r'^ORDER=\(\n.*?\n\)', 'ORDER=(\n    "r|sota|180|State of the Art (Spaceballs).adf"\n    "r|capricorn|205|Capricorn One (Cydonia).adf"\n'
                                                                    '    "f|sota|180|State of the Art (Spaceballs).adf"\n    "f|capricorn|205|Capricorn One (Cydonia).adf"\n'
                                                                    '    "f|wb13|200|Wb13_1.adf"\n    "r|wb13|200|Wb13_1.adf"\n)', flags=re.M | re.S),
   "the order changed to R R F F F R")
mk("M16", "S", ["RB12"], stage_adf, "a .adf committed (staged in a throwaway repository: an empty x.adf)")
# ---- additions of this Gate 3
mk("M17", "S", ["RB1"], lambda: edit(HALF, "# the last commit whose machine tree equals the named Reference's", "# R0510-A's 50 Hz configuration"), "the withdrawn '50 Hz' reason restored")
mk("M18", "S", ["RB1"], lambda: edit(HALF, "\n40be259d\n", "\n9e39f9f7\n"), "the HAL commit moved to 9e39f9f7 (R0517: its machine tree differs)")
mk("M19", "S", ["RB5"], lambda: edit(IDOUT, "patches=f2baed22,aa855b40", "patches=f2baed22,00000000"), "the committed identity output with a wrong patch prefix")
mk("M20", "S", ["RB9"], lambda: (resub(RECIPE, r'^if git -C "\$\{TMPDIR:-/tmp\}" rev-parse --is-inside-work-tree .*\n.*\nfi\n', ''),
                                 resub(RECIPE, r'^if git -C "\$\{X\}" rev-parse --is-inside-work-tree .*\n.*\nfi\n', '')),
   "the work-tree guards of stages 0 and 3 removed")
mk("M21", "S", ["RB10"], lambda: resub(RECIPE, r'^        check "\$\(echo "\$\{S\}" \| grep -qF " smp=on"; .*\n', ''), "the F arm's ' smp=on' check removed")
mk("M22", "S", ["RB10"], lambda: edit(RECIPE, 'bash "${t}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}"', 'true "${elf}" "${img}"'), "the boot-image check call removed")
mk("M23", "S", ["RB6"], lambda: edit(RECIPE, '-DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake"', '-DCMAKE_TOOLCHAIN_FILE="tools/rpi4-baremetal.toolchain.cmake"'),
   "a relative toolchain file")
mk("M24", "S", ["RB6"], lambda: edit(RECIPE, '        r) echo "${X}/ref" ;;', '        r) echo "${X}/r" ;;'), "the R arm built from a tree that is not the patched extract (run 1's defect)")
# ---- section 4.5: the rule script's mutants, each with the self-test case(s) it targets
mk("S01", "R", ["C2"], lambda: edit(RULE, 'return "exact" if w["late"] == w["fields"] else "paced"', 'return "paced" if w["ratio"] >= 100 else "exact"'),
   "classification by ratio >= 100 instead of late == fields")
mk("S02", "R", ["C2"], lambda: edit(RULE, '''    elif cR == "paced" and cF == "exact":
        d["label"] = "R paced: no speedup"''', '''    elif cR == "paced" and cF == "exact":
        d["speedup"] = speedup_of(wR["ratio"], wF["ratio"])
        d["label"] = "speedup %s" % dec(d["speedup"], 3)'''), "a paced R given a speedup (the unsafe direction)")
mk("S03", "R", ["C2b"], lambda: edit(RULE, '''        out("    no speedup figure: R paced in every common window")''',
                                     '''        out("    median speedup (new over Reference, ratio_F / ratio_R): %s" % dec(median([Fraction(s["P"][t][1]["ratio"], s["P"][t][0]["ratio"]) for t in s["ts"]]), 3))'''),
   "a title with R paced throughout given a median speedup")
mk("S04", "R", ["C2"], lambda: edit(RULE, 'd["label"] = "speedup %s F paced: floor" % dec(d["speedup"], 3)', 'd["label"] = "speedup %s" % dec(d["speedup"], 3)'), "a paced F not marked floor")
mk("S05", "R", ["C1"], lambda: edit(RULE, "    return Fraction(rF, rR)", "    return Fraction(rR, rF)"), "the speedup inverted")
mk("S06", "R", ["C1"], lambda: edit(RULE, "T_LINE = 96450 ", "T_LINE = 96540 "), "the T constant changed")
mk("S07", "R", ["C3"], lambda: edit(RULE, "    return {t: (R[t], F[t]) for t in sorted(R) if t in F}", "    return {tr: (R[tr], F[tf]) for tr, tf in zip(sorted(R), sorted(F))}"), "alignment by index")
mk("S08", "R", ["C3"], lambda: edit(RULE, "\nWARM = 30\n", "\nWARM = 0\n"), "warm-up 0 instead of 30")
mk("S09", "R", ["C5"], lambda: edit(RULE, '        nz = [t for t, l in c["status"] if " throttled=0x00000000" not in l]', '        nz = []'), "the throttled check removed")
mk("S10", "R", ["C7"], lambda: edit(RULE, '            if c["g6"] != 1:', '            if False:'), "the G6 count check removed")
mk("S11", "R", ["C6"], lambda: edit(RULE, '        c["role"] = NAMES.get(c["name"])',
                                    '        c["role"] = "R" if "_r_" in os.path.basename(c["path"]) else ("F" if "_f_" in os.path.basename(c["path"]) else None)'), "the role taken from the file name")
mk("S12", "R", ["C2"], lambda: edit(RULE, "    cR, cF = klass(wR), klass(wF)", '    cR, cF = klass(wR), "exact"'), "the F paced flag removed")
mk("S13", "R", ["C5"], lambda: edit(RULE, "        gaps = [(a, b) for a, b in zip(ts, ts[1:]) if b - a != 5]", "        gaps = []"), "the gap check removed")
mk("S14", "R", ["C4"], lambda: edit(RULE, '"late": int(aw.group(2)) if aw else None', '"late": int(re.search(r" late=(\\d+)", line).group(1)) if aw else None'), "the late= regex unanchored to aw:")
mk("S15", "R", ["C5"], lambda: edit(RULE, "EXIT_OK, EXIT_INVALID, EXIT_STOP, EXIT_USAGE = 0, 1, 3, 2", "EXIT_OK, EXIT_INVALID, EXIT_STOP, EXIT_USAGE = 0, 3, 1, 2"), "the stop-versus-repeat exit codes swapped")
mk("S16", "R", ["C1"], lambda: edit(RULE, "    out(NOT_JUDGED)\n    return rc\n", "    return rc\n"), "the NOT JUDGED line removed")
mk("S17", "R", ["C1"], lambda: edit(RULE, ", so each ratio and speedup carries the 6.3 % layout lottery of R0460 and it is not cancelled here (ADR-0079 D7.5)", ""), "the layout-lottery sentence removed")
# ---- additions of this Gate 3
mk("S18", "R", ["C9"], lambda: edit(RULE, "    idr = check_identity(identity)\n", "    idr = None\n"), "the identity proof (V6) not checked")
mk("S19", "R", ["C5"], lambda: edit(RULE, "            if nchk and nrej == nchk:", "            if False:"), "every-line-rejected read as capture damage")
mk("S20", "R", ["C6"], lambda: edit(RULE, '        if len(c["banners"]) > 1:', '        if False:'), "a second banner not a stop")
mk("S21", "R", ["C8"], lambda: edit(RULE, '        if c["warn"] or c["fatal"]:\n            stop_f', '        if c["fatal"]:\n            stop_f'), "a WARNING not a stop")
mk("S22", "R", ["C10"], lambda: edit(RULE, '''    if p is None:
        return None
    f = w["fields"]''', '''    if p is None:
        p = {"inst": 0, "cyc": 0, "brmis": 0, "brpred": 0, "l1d": 0}
    f = w["fields"]'''), "a pmu=void window read as zero")
mk("S23", "R", ["C10"], lambda: edit(RULE, "    return xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2", "    return xs[n // 2]"), "the median of an even count not the mean of the middle two")

print("=== R0540 mutation runner: %d mutants (scratch %s; repository %s, read only) ===" % (len(M), W, ROOT))
fresh()
rc, f, sk, out = structural()
if rc or f or sk:
    print("BASELINE FAILS (the unmutated copy): RB check rc %d, failed %s, skipped %s\n%s" % (rc, f, sk, out))
    sys.exit(2)
rc2, f2, out2 = selftest()
if rc2 or f2:
    print("BASELINE FAILS (the unmutated copy): selftest rc %d, failed %s\n%s" % (rc2, f2, out2[-2000:]))
    sys.exit(2)
print("  baseline: RB1-RB12 pass with no SKIP; the self-test passes (%s)" % out2.strip().split("\n")[-1])
killed, bad = 0, []
for i, kind, named, fn, what in M:
    if ONLY and i not in ONLY:
        continue
    fresh()
    LSROOT[0] = None
    fn()
    if kind == "S":
        rc, fails, _, out = structural()
    else:
        rc, fails, out = selftest()
    hit = [n for n in named if n in fails]
    if rc and hit:
        killed += 1
        status = "KILLED"
    elif rc:
        bad.append(i)
        status = "NOT-TARGETED"
    else:
        bad.append(i)
        status = "SURVIVED"
    print("  %-4s %-12s %-28s by %-22s %s" % (i, status, ",".join(named), ",".join(fails) or "-", what))
n = len([m for m in M if not ONLY or m[0] in ONLY])
print("R0540 mutation runner: %d of %d killed by their targeted rule or case%s" % (killed, n, "" if not bad else "; NOT killed by target: %s" % ",".join(bad)))
sys.exit(0 if not bad else 1)
PYEOF
