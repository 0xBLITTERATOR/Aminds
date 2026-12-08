#!/usr/bin/env bash
#
# R0583 THE STRUCTURE MUTANTS (specs/neon_paths.md revision 4, NP-11: MS7, MS9b, MS13, MS18, MS23, MS24, MP15 at the scan level).
# Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
# Each mutant edits a COPY of one file and runs check_r0583_structure.py on it (the .S overrides --den-s/--pa-s, the check script override
# --check-script, or a copied root for MS9b); the mutant is KILLED iff the rule named for it prints [FAIL]. M0 (the tree as it is) must pass
# every rule. A pattern not found exactly once stops the runner (exit 3).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
export R0583_ROOT="${ROOT}" R0583_HERE="${HERE}"
exec python3 -I - "$@" <<'PY'
import os, shutil, subprocess, sys, tempfile
ROOT = os.environ["R0583_ROOT"]; HERE = os.environ["R0583_HERE"]
CHK = os.path.join(HERE, "check_r0583_structure.py")
DEN = os.path.join(ROOT, "src/machine/am_den_neon.S"); PA = os.path.join(ROOT, "src/machine/am_pa_neon.S")
BOOT = os.path.join(ROOT, "tools/check_rpi4_boot_image.sh")
W = tempfile.mkdtemp(prefix="r0583_smut.", dir=os.environ.get("TMPDIR"))
rc = 0

def run(args, root=ROOT):
    r = subprocess.run([sys.executable, "-I", "-B", CHK, "--root", root, *args], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr

def mutfile(src, old, new, name):
    t = open(src, encoding="utf-8").read()
    if t.count(old) != 1:
        print("  RUNNER ERROR: %r found %d time(s) in %s" % (old[:60], t.count(old), src)); sys.exit(3)
    p = os.path.join(W, name)
    open(p, "w", encoding="utf-8").write(t.replace(old, new))
    return p

def expect(id, what, rule, args, root=ROOT):
    global rc
    code, out = run(args, root)
    hit = [l for l in out.split("\n") if l.strip().startswith("[FAIL] %s " % rule)]
    if hit:
        print("  [PASS] %s (%s): KILLED by %s: %s" % (id, what, rule, hit[0].strip()[len("[FAIL] "):][:160]))
    else:
        print("  [FAIL] %s (%s): SURVIVED (%s did not fail)" % (id, what, rule)); rc = 1

print("=== R0583 structure mutants ===")
try:
    code, out = run([])
    if code == 0:
        print("  [PASS] M0: the tree passes N1-N8")
    else:
        print("  [FAIL] M0: the tree itself fails:\n" + out); rc = 1
    RET_D = "    umov    w0, v22.b[0]\n    ret\n"
    RET_P = "    str     h18, [x3]                            // *fr\n    ret\n"
    expect("MS23a", "a second global symbol in a .S", "N1",
           ["--den-s", mutfile(DEN, RET_D, RET_D + "    .global r0583_extra\nr0583_extra:\n    ret\n", "ms23a.S")])
    expect("MS23b", "a .data word in a .S", "N1",
           ["--pa-s", mutfile(PA, RET_P, RET_P + "    .data\n    .word 1\n    .text\n", "ms23b.S")])
    expect("MS23c", "a .comm in a .S", "N1",
           ["--den-s", mutfile(DEN, RET_D, RET_D + "    .comm r0583_c, 8, 8\n", "ms23c.S")])
    expect("MS24a", "a v8 operand without a save", "N2",
           ["--den-s", mutfile(DEN, RET_D, "    mov     v8.16b, v0.16b\n" + RET_D, "ms24a.S")])
    expect("MS24b", "a state-member name in a .S", "N2",
           ["--pa-s", mutfile(PA, RET_P, RET_P.replace("// *fr", "// *fr, the aud_flt_op word"), "ms24b.S")])
    expect("MP15", "SQRSHRN in the Paula kernel (sets FPSR.QC)", "N3",
           ["--pa-s", mutfile(PA, "    srshr   v17.2s, v17.2s, #AUD_FLT_SHIFT", "    sqrshrn v17.2s, v16.2d, #AUD_FLT_SHIFT", "mp15.S")])
    expect("MS13a", "SUQADD in a permitted kernel", "N3", ["--den-s", mutfile(DEN, RET_D, "    suqadd  v0.8b, v1.8b\n" + RET_D, "ms13a.S")])
    expect("MS13b", "USQADD in a permitted kernel", "N3", ["--den-s", mutfile(DEN, RET_D, "    usqadd  v0.8b, v1.8b\n" + RET_D, "ms13b.S")])
    expect("MS13c", "SQADD in a permitted kernel", "N3", ["--pa-s", mutfile(PA, RET_P, "    sqadd   v0.2s, v0.2s, v1.2s\n" + RET_P, "ms13c.S")])
    expect("MS18a", "an integer-NEON instruction not on the list (eor)", "N3", ["--den-s", mutfile(DEN, RET_D, "    eor     v0.16b, v0.16b, v0.16b\n" + RET_D, "ms18a.S")])
    expect("MS18b", "a listed mnemonic in an unlisted shape (add .16b in Paula)", "N3",
           ["--pa-s", mutfile(PA, RET_P, "    add     v0.16b, v0.16b, v1.16b\n" + RET_P, "ms18b.S")])
    expect("MS7", "an embedded permit control removed from the boot-image check", "N8",
           ["--check-script", mutfile(BOOT, '    [ -n "$(pctl 90100 0e348484 add \'v4.8b, v4.8b, v20.8b\')" ] || pbad "(5): an FP/SIMD line inside a non-permitted symbol passed"\n', "", "ms7.sh")])
    # MS9b: a copied root (src, include, tools, the root CMakeLists.txt, the excerpts) with the token in a diagnostic string
    R = os.path.join(W, "root9b")
    for d in ("src", "include", "tools"):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(R, d))
    shutil.copy(os.path.join(ROOT, "CMakeLists.txt"), os.path.join(R, "CMakeLists.txt"))
    shutil.copytree(os.path.join(ROOT, "releases/R0583_NEON_Paths/docs/gate1/sources"), os.path.join(R, "releases/R0583_NEON_Paths/docs/gate1/sources"))
    p = os.path.join(R, "src/hal/rpi4/main.c")
    t = open(p, encoding="utf-8").read()
    open(p, "w", encoding="utf-8").write(t + '\nstatic const char r0583_ms9b[] __attribute__((unused)) = "diagnostic: simd=neon";\n')
    expect("MS9b", "a ' simd=neon' literal in a diagnostic string in src/", "N4", [], R)
finally:
    shutil.rmtree(W, ignore_errors=True)
print("=== R0583 structure mutants: %s ===" % ("PASS" if rc == 0 else "FAIL"))
sys.exit(rc)
PY
