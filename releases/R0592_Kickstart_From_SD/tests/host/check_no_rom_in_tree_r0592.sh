#!/usr/bin/env bash
#
# check_no_rom_in_tree_r0592.sh - R0592 AT-7 (ADR-0097 D1, D8; KS-11): THE TREE HOLDS NO ROM. R0540's RB12 recipe (check_reference_recipe.sh, the "no *.rom, *.adf, kickstart_image.h,
# kernel8.img or *.elf tracked, nor untracked and unignored" rule), run over THIS release's directory and over src/hal/ (src/hal/rpi4 included), and then the three things the recipe
# does not say: (1) no tracked file anywhere named kickstart_image.h; (2) no binary file, and no hex byte array, of 262,144 bytes or more under src/ or this release's directory; (3) the generated
# am_splash_logo.c holds the logo only: exactly 54,000 index bytes (450 x 120) and 8 palette words, and its data digest line equals the sha256 of those bytes (the generator's own
# claim, recomputed here). Mutant (scratch git repository): a file named Kickstart.rom added under src/hal/rpi4 -> (RB12 rule) fails; a 300,000-byte file -> (2) fails.
# Usage: bash check_no_rom_in_tree_r0592.sh [tree-root]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${1:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
exec python3 -I -B - "${ROOT}" <<'PY'
import hashlib, os, re, shutil, subprocess, sys, tempfile
ROOT = sys.argv[1]
FAILS = []
def ok(c, row, msg):
    print("  [%s] %s %s" % ("PASS" if c else "FAIL", row, msg))
    if not c: FAILS.append(row)
def git(cwd, *a): return subprocess.run(["git", "-C", cwd] + list(a), capture_output=True, text=True).stdout.split("\n")
BAD = re.compile(r"(\.rom|\.adf|/kickstart_image\.h|/kernel8\.img|\.elf)$", re.I)
REL = ["releases/R0592_Kickstart_From_SD", "src/hal"]
def sweep(cwd, label):
    out = []
    tracked = [f for r in REL for f in git(cwd, "ls-files", "--", r) if f]
    others = [f for r in REL for f in git(cwd, "ls-files", "--others", "--exclude-standard", "--", r) if f]
    bt = [f for f in tracked + others if BAD.search("/" + f)]
    ok(not bt, "AT-7", "%s: no *.rom, *.adf, kickstart_image.h, kernel8.img or *.elf tracked or untracked-unignored under %s%s" % (label, " and ".join(REL), "" if not bt else ": %s" % bt))
    allf = [f for f in git(cwd, "ls-files") if f]
    ki = [f for f in allf if os.path.basename(f) == "kickstart_image.h"]
    ok(not ki, "AT-7", "%s: no tracked kickstart_image.h anywhere%s" % (label, "" if not ki else ": %s" % ki))
    def romlike(f):   # a file of 262,144 bytes or more that is binary (a NUL) or holds 100,000 or more two-digit hex byte literals (a ROM spelled as an array)
        d = open(os.path.join(cwd, f), "rb").read()
        return len(d) >= 262144 and (b"\0" in d or len(re.findall(rb"\b0[xX][0-9A-Fa-f]{2}\b", d)) >= 100000)
    big = [f for f in tracked + others if (f.startswith("src/") or f.startswith("releases/R0592_")) and os.path.isfile(os.path.join(cwd, f)) and romlike(f)]
    ok(not big, "AT-7", "%s: no binary file or hex byte array of ROM size under src/ or this release's directory%s" % (label, "" if not big else ": %s" % big))
sweep(ROOT, "the tree")
s = open(os.path.join(ROOT, "src/hal/rpi4/am_splash_logo.c"), encoding="utf-8").read()
body = s[s.index("am_splash_logo[") :]
vals = re.findall(r"\b(\d+)\b", body[body.index("{") : body.rindex("}")])
data = bytes(int(v) for v in vals)
ok(len(data) == 54000 and max(data) < 8, "AT-7", "am_splash_logo.c: exactly 54,000 index bytes (450 x 120), every one below 8 (the palette's size)")
m = re.search(r"data sha256:\s+([0-9a-f]{64})", s)
ok(bool(m) and hashlib.sha256(data).hexdigest() == m.group(1), "AT-7", "am_splash_logo.c: its data sha256 line equals the digest of the 54,000 bytes")
ok(len(re.findall(r"0x[0-9A-Fa-f]{8}u,", s[: s.index("am_splash_logo[")])) == 8, "AT-7", "am_splash_logo.c: eight palette words")
# mutants on a scratch repository
W = tempfile.mkdtemp(prefix="r0592_tree.", dir=os.environ.get("TMPDIR", "/tmp"))
try:
    for mid, name, size, row in (("M1", "src/hal/rpi4/Kickstart.rom", 1000, "AT-7"), ("M2", "src/hal/rpi4/blob.bin", 300000, "AT-7")):
        subprocess.run(["git", "init", "-q", W], capture_output=True)
        os.makedirs(os.path.join(W, "src/hal/rpi4"), exist_ok=True); os.makedirs(os.path.join(W, "releases/R0592_Kickstart_From_SD"), exist_ok=True)
        open(os.path.join(W, name), "wb").write(b"\x01" * size if size < 262144 else b"\x00\x01" * (size // 2))
        subprocess.run(["git", "-C", W, "add", "-f", name], capture_output=True)
        import io, contextlib
        buf = io.StringIO(); n0 = len(FAILS)
        with contextlib.redirect_stdout(buf):
            sweep(W, "mutant " + mid)
        killed = len(FAILS) > n0
        del FAILS[n0:]   # the mutant's failures are the expected result, not this script's
        print("  [%s] AT-7 %s %s: %s" % ("PASS" if killed else "FAIL", mid, "KILLED" if killed else "SURVIVED", "a tracked %s of %d bytes" % (os.path.basename(name), size)))
        if not killed: FAILS.append("AT-7")
        subprocess.run(["git", "-C", W, "rm", "-q", "-f", "--cached", name], capture_output=True); os.unlink(os.path.join(W, name))
finally:
    shutil.rmtree(W, ignore_errors=True)
print("R0592 AT-7: %s" % ("ALL CHECKS PASS" if not FAILS else "FAIL"))
sys.exit(1 if FAILS else 0)
PY
