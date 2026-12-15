#!/usr/bin/env bash
# R0592 AT-10 (spec KS-8.4): the logo generator. (a) gen_logo.py's no-argument mode gives the eight SVGs of the recorded digests; (b) `--social` gives the recorded PNG
# and writes nothing else (the guard; mutant: the guard removed -> detected); (c) tools/gen_splash_logo.py --check passes on a READ-ONLY copy and writes nothing (mutant: a
# --check that writes -> detected); (d) a mutated committed table is caught; (e) the palette words are ocs() of the brand README's colours; (f) a colour outside the
# palette is an error; and the committed table holds the logo only (54,000 index bytes plus the palette).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "${HERE}/../../../.." && pwd)"
BASE="${REPO}/releases/R0592_Kickstart_From_SD/docs/gate3/at10_baseline_before.txt"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"; mkdir -p "${TMPDIR}"
S="$(mktemp -d "${TMPDIR}/r0592_logo.XXXXXX")"
rmS() { python3 -I -B -c 'import os, shutil, sys
p = sys.argv[1]
if os.path.basename(p).startswith("r0592_logo.") and os.path.isdir(p):
    for r, ds, fs in os.walk(p):
        os.chmod(r, 0o755)
    shutil.rmtree(p, ignore_errors=True)' "$1"; }
trap 'rmS "${S}"' EXIT
FAIL=0
ok() { echo "[PASS] $1"; }
bad() { echo "[FAIL] $1"; FAIL=1; }
dsum() { (cd "$1" && find . -type f | LC_ALL=C sort | xargs sha256sum | sha256sum | cut -d' ' -f1); }
GL="${REPO}/docs/brand/gen_logo.py"
SOCIAL_SHA="$(grep ' aminds-social-preview.png$' "${BASE}" | cut -d' ' -f1)"
TREE_BEFORE="$(dsum "${REPO}/docs/brand")"

# (a)
mkdir "${S}/a" && cp "${GL}" "${S}/a/gen_logo.py" && python3 -I -B "${S}/a/gen_logo.py"
n=0; allok=1
for f in $(grep ' aminds-.*\.svg$' "${BASE}" | sed 's/^[0-9a-f]*  //'); do
    n=$((n+1)); want="$(grep " ${f}\$" "${BASE}" | head -1 | cut -d' ' -f1)"; have="$(sha256sum "${S}/a/${f}" 2>/dev/null | cut -d' ' -f1)"
    [ "${want}" = "${have}" ] || { allok=0; echo "  ${f}: ${have} != ${want}"; }
done
[ "${n}" -eq 8 ] && [ "${allok}" -eq 1 ] && ok "(a) the no-argument mode gives the ${n} SVGs, each with the digest recorded from the unedited script" || bad "(a) the SVGs (${n} checked)"

# (b)
socialcase() {   # socialcase <script copy dir> -> 0 if the PNG has the recorded digest and the dir is unchanged
    local d="$1" before after
    before="$(dsum "${d}")"
    python3 -I -B "${d}/gen_logo.py" --social "${S}/social_$(basename "${d}").png" > /dev/null 2>&1
    after="$(dsum "${d}")"
    [ "$(sha256sum "${S}/social_$(basename "${d}").png" 2>/dev/null | cut -d' ' -f1)" = "${SOCIAL_SHA}" ] && [ "${before}" = "${after}" ]
}
mkdir "${S}/b" && cp "${GL}" "${S}/b/gen_logo.py"
if socialcase "${S}/b" && [ "$(dsum "${REPO}/docs/brand")" = "${TREE_BEFORE}" ]; then ok "(b) --social gives the recorded PNG digest and leaves the scratch directory and docs/brand untouched"; else bad "(b) --social"; fi
mkdir "${S}/m" && python3 -I -B -c '
import sys
s = open(sys.argv[1]).read(); a = "    if len(_sys.argv) == 1:\n"
assert s.count(a) == 1
open(sys.argv[2], "w").write(s.replace(a, "    if True:\n"))' "${GL}" "${S}/m/gen_logo.py"
if socialcase "${S}/m"; then bad "(b) mutant: the guard removed was NOT detected"; else ok "(b) mutant: the guard removed is detected (--social then rewrites the SVGs)"; fi

# (c)
mkro() {   # mkro <dir> <generator source>
    mkdir -p "$1/tools" "$1/docs/brand" "$1/src/hal/rpi4"
    cp "$2" "$1/tools/gen_splash_logo.py"; cp "${GL}" "$1/docs/brand/gen_logo.py"
    cp "${REPO}/src/hal/rpi4/am_splash_logo.c" "${REPO}/src/hal/rpi4/am_splash_logo.h" "$1/src/hal/rpi4/"
}
mkro "${S}/ro" "${REPO}/tools/gen_splash_logo.py"; chmod -R a-w "${S}/ro"
d1="$(dsum "${S}/ro")"
python3 -I -B "${S}/ro/tools/gen_splash_logo.py" --check > "${S}/ro.out" 2>&1; rc=$?
d2="$(dsum "${S}/ro")"
[ "${rc}" -eq 0 ] && [ "${d1}" = "${d2}" ] && [ -z "$(find "${S}/ro" -name __pycache__)" ] && ok "(c) --check passes on a read-only copy of the files it needs, and the copy's digest is unchanged (no file written, no __pycache__)" || { bad "(c) --check on the read-only copy (rc ${rc}): $(tail -2 "${S}/ro.out" | tr '\n' ' ')"; }
python3 -I -B -c '
import sys
s = open(sys.argv[1]).read(); a = "            print(\x27gen_splash_logo --check: the committed table is the regeneration\x27)\n"
assert s.count(a) == 1
open(sys.argv[2], "w").write(s.replace(a, a + "            open(os.path.join(ROOT, \x27written.tmp\x27), \x27w\x27).write(\x27x\x27)\n"))' "${REPO}/tools/gen_splash_logo.py" "${S}/gen_writes.py"
mkro "${S}/ro2" "${S}/gen_writes.py"; chmod -R a-w "${S}/ro2"
python3 -I -B "${S}/ro2/tools/gen_splash_logo.py" --check > "${S}/ro2.out" 2>&1; rc2=$?
[ "${rc2}" -ne 0 ] && ok "(c) mutant: a --check that writes FAILS on the read-only copy (rc ${rc2})" || bad "(c) mutant: a writing --check was NOT detected"

# (d)
mkro "${S}/d" "${REPO}/tools/gen_splash_logo.py"
python3 -I -B -c '
import sys
s = open(sys.argv[1]).read(); i = s.index("am_splash_logo[AM_SPLASH_LOGO_H * AM_SPLASH_LOGO_W] = {\n    ") + len("am_splash_logo[AM_SPLASH_LOGO_H * AM_SPLASH_LOGO_W] = {\n    ")
assert s[i] in "01234567"
open(sys.argv[1], "w").write(s[:i] + ("1" if s[i] != "1" else "2") + s[i+1:])' "${S}/d/src/hal/rpi4/am_splash_logo.c"
python3 -I -B "${S}/d/tools/gen_splash_logo.py" --check > "${S}/d.out" 2>&1; rcd=$?
[ "${rcd}" -eq 1 ] && ok "(d) a table with one pixel index changed is caught by --check (exit 1)" || bad "(d) the mutated table was not caught (rc ${rcd})"

# (e), (f), the table's content
python3 -I -B - "${REPO}" <<'PY'
import importlib.util, re, sys
sys.dont_write_bytecode = True
root = sys.argv[1]
ok = True
def res(c, m):
    global ok
    print(("[PASS] " if c else "[FAIL] ") + m)
    ok = ok and c
c = open(root + "/src/hal/rpi4/am_splash_logo.c").read()
readme = open(root + "/docs/brand/README.md").read()
want = []
for col in ("002", "74F", "B4D", "E46", "F84", "FB5", "2DE", "EEF"):
    res(("`$%s`" % col) in readme, "(e) the README's colour table lists $%s" % col)
    want.append(int("".join(ch * 2 for ch in col), 16))
pal = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})u,\s+/\* \d: \$", c)]
res(pal == want, "(e) the committed palette words equal ocs() of the README's colours %s" % [hex(w) for w in want])
body = c[c.index("am_splash_logo[AM_SPLASH_LOGO_H * AM_SPLASH_LOGO_W] = {"):]
nums = re.findall(r"\b([0-7]),", body)
res(len(nums) == 54000 and max(map(int, nums)) <= 7, "the table holds exactly 54,000 index bytes (0..7), got %d" % len(nums))
res("262144" not in c and "262144" not in open(root + "/src/hal/rpi4/am_splash_logo.h").read(), "the generated files contain no 262144-long array and no such size")
spec = importlib.util.spec_from_file_location("gsl", root + "/tools/gen_splash_logo.py")
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
gl = m.load_logo(); cols, table = m.palette(gl)
good = m.map_rows([[gl.rgb("002"), gl.rgb("EEF")]], table)
res(list(good) == [0, 7], "(f) palette colours map to their indexes")
try:
    m.map_rows([[(1, 2, 3)]], table); res(False, "(f) a colour outside the palette is an error")
except m.LogoError:
    res(True, "(f) a pixel value outside the palette table is an error, not a nearest match")
sys.exit(0 if ok else 1)
PY
[ $? -eq 0 ] || FAIL=1
[ "$(dsum "${REPO}/docs/brand")" = "${TREE_BEFORE}" ] && ok "docs/brand is unchanged by the whole test" || bad "docs/brand changed"
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-10 (logo generator): ALL CHECKS PASS" || echo "R0592 AT-10: FAIL"
exit "${FAIL}"
