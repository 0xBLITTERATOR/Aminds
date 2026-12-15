#!/usr/bin/env bash
#
# check_frozen_layer_r0592.sh - R0592 AT-16 (ADR-0097 KS-5A; Gate 2 F2): THE TWENTY-NINTH LAYER OF THE FROZEN-VIEW CHAIN.
#   (a) each of the nine declared patches (tests/host/declared/) reverse-applies with zero fuzz to the tree's file and gives EXACTLY the blob at dd7689d3 (R0592 is the first layer to come off);
#   (b) the patches' sha256 equal the pins of R0592_DECLARED in tests/r0542_frozen_view.py, and pre_r0542() of the module takes R0592's layer off first (its result for each file
#       equals pre_r0542() of the BASE blob's own layers, i.e. the chain below R0592 is untouched);
#   (c) recut_declared_r0592.sh --pin is IDEMPOTENT on the tree (the patches and the module are byte-identical after it);
#   (d) MUTANTS, on a scratch copy of tests/r0542_frozen_view.py and the declared directory: a patch altered by one byte; a pin altered; the layer removed from pre_r0542 - each makes
#       pre_r0542() fail (None) or differ from the base for the file it touches.
# The readers themselves (check_cores_default.sh CD1, check_smp_barrier.sh B11/B12, check_smp_flip.sh F3, check_smp_release.sh R8, check_input_boundary.sh) run in verify with the layer in place.
# Usage: bash check_frozen_layer_r0592.sh [tree-root]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
exec python3 -I -B - "${ROOT}" "${HERE}/recut_declared_r0592.sh" <<'PY'
import hashlib, importlib.util, os, re, shutil, subprocess, sys, tempfile
ROOT, RECUT = sys.argv[1], sys.argv[2]
BASE = "dd7689d3"
FAILS = []
def ok(c, row, msg):
    print("  [%s] %s %s" % ("PASS" if c else "FAIL", row, msg))
    if not c: FAILS.append(row)
def load(path):
    spec = importlib.util.spec_from_file_location("frozen_view_r0592", path)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
def sha(p): return hashlib.sha256(open(p, "rb").read()).hexdigest()
def base_blob(rel): return subprocess.run(["git", "-C", ROOT, "show", "%s:%s" % (BASE, rel)], capture_output=True).stdout
D = os.path.join(ROOT, "releases/R0592_Kickstart_From_SD/tests/host/declared")
fv = os.path.join(ROOT, "tests/r0542_frozen_view.py")
mod = load(fv)
RELS = sorted(mod.R0592_DECLARED)
print("=== R0592 AT-16: the twenty-ninth layer of the frozen-view chain ===")
ok(len(RELS) == 9 and sorted(f for f in os.listdir(D)) == sorted(r.replace("/", "__") + ".patch" for r in RELS), "AT-16", "nine pinned patches, and no other file in the declared directory")
W = tempfile.mkdtemp(prefix="r0592_fl.", dir=os.environ.get("TMPDIR", "/tmp"))
try:
    for rel in RELS:
        pf = os.path.join(D, rel.replace("/", "__") + ".patch")
        cur = open(os.path.join(ROOT, rel), "rb").read()
        c, o = os.path.join(W, "c"), os.path.join(W, "o")
        open(c, "wb").write(cur)
        r = subprocess.run(["patch", "-R", "-F", "0", "-s", "-f", "-o", o, c, pf], capture_output=True)
        ok(r.returncode == 0 and open(o, "rb").read() == base_blob(rel), "AT-16(a)", "%s: the patch reverse-applies with zero fuzz and gives the blob at %s" % (rel, BASE))
        ok(sha(pf) == mod.R0592_DECLARED[rel], "AT-16(b)", "%s: sha256 equals the pin" % rel)
        v = mod.pre_r0542(ROOT, rel, cur)
        saved = dict(mod.R0592_DECLARED); mod.R0592_DECLARED.clear()   # the chain WITHOUT the layer, from the base blob
        want = mod.pre_r0542(ROOT, rel, base_blob(rel)); mod.R0592_DECLARED.update(saved)
        ok(v is not None and (v == want), "AT-16(b)", "%s: pre_r0542 takes the layer off first (the chain below is the base's)" % rel)
    # (c) idempotence
    before = {f: sha(os.path.join(D, f)) for f in os.listdir(D)}; fvb = sha(fv)
    subprocess.run(["bash", RECUT, "--pin"], capture_output=True)
    after = {f: sha(os.path.join(D, f)) for f in os.listdir(D)}
    ok(before == after and fvb == sha(fv), "AT-16(c)", "recut_declared_r0592.sh --pin on this tree changes nothing (idempotent)")
    # (d) mutants
    def scratch():
        s = os.path.join(W, "s"); shutil.rmtree(s, ignore_errors=True)
        os.makedirs(os.path.join(s, "tests")); os.makedirs(os.path.join(s, "releases/R0592_Kickstart_From_SD/tests/host"))
        shutil.copytree(os.path.join(ROOT, "releases"), os.path.join(s, "releases"), dirs_exist_ok=True, ignore=shutil.ignore_patterns("*.img", "*.adf"))
        shutil.copy(fv, os.path.join(s, "tests/r0542_frozen_view.py"))
        return s
    rel = "src/hal/rpi4/am_fb_rpi4.h"; cur = open(os.path.join(ROOT, rel), "rb").read()
    s = scratch(); pf = os.path.join(s, "releases/R0592_Kickstart_From_SD/tests/host/declared", rel.replace("/", "__") + ".patch")
    b = bytearray(open(pf, "rb").read()); i = b.rfind(b"\n+") + 2; b[i] = b[i] ^ 1; open(pf, "wb").write(bytes(b))
    m = load(os.path.join(s, "tests/r0542_frozen_view.py"))
    ok(m.pre_r0542(s, rel, cur) is None, "AT-16(d)", "M1 a patch altered by one byte: the view fails (its sha256 no longer equals the pin)")
    s = scratch(); t = open(os.path.join(s, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
    t = t.replace(mod.R0592_DECLARED[rel], "f" * 64, 1); open(os.path.join(s, "tests/r0542_frozen_view.py"), "w", encoding="utf-8").write(t)
    m = load(os.path.join(s, "tests/r0542_frozen_view.py"))
    ok(m.pre_r0542(s, rel, cur) is None, "AT-16(d)", "M2 a pin altered: the view fails")
    s = scratch(); t = open(os.path.join(s, "tests/r0542_frozen_view.py"), encoding="utf-8").read()
    a = "    if rel in R0592_DECLARED:"
    assert t.count(a) == 1
    t = t.replace(a, "    if False:", 1); open(os.path.join(s, "tests/r0542_frozen_view.py"), "w", encoding="utf-8").write(t)
    m = load(os.path.join(s, "tests/r0542_frozen_view.py"))
    r1 = "src/hal/rpi4/CMakeLists.txt"; c1 = open(os.path.join(ROOT, r1), "rb").read()
    ok(m.pre_r0542(s, r1, c1) is None or m.pre_r0542(s, r1, c1) != mod.pre_r0542(ROOT, r1, c1), "AT-16(d)", "M3 the layer removed from pre_r0542: the next layer's patch no longer reverse-applies, the view fails")
finally:
    shutil.rmtree(W, ignore_errors=True)
print("R0592 AT-16: %s" % ("ALL CHECKS PASS" if not FAILS else "FAIL (%s)" % ", ".join(sorted(set(FAILS)))))
sys.exit(1 if FAILS else 0)
PY
