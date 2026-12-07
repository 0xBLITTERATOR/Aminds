#!/usr/bin/env bash
# check_config_r0581.sh - R0581 Gate 3 (ADR-0058 Amendment A6.D7, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
# his Gate 0 answer "a: si', metti la riga (Recommended)"; specs/full_height.txt revision 3, section 3, T-CONFIG; FH-7.1, FH-7.2). Model in force: Opus 5.5.
#   usage: check_config_r0581.sh [config.txt [base-config.txt]]
# Default: the tree's src/hal/rpi4/config.txt against the base's (git show f6cf921e:src/hal/rpi4/config.txt - the ratified commit, whose config.txt is R0580's
# and main's). With a first argument (the delivered folder's config.txt) its FIRST line may be the run sheet's Italian comment line and its kernel= line is the
# one other permitted difference (R0580's delivery rule); every other check is the same.
#   C1 "max_framebuffer_height=1500" exactly once, uncommented, at the start of its line;   C2 no other max_framebuffer_* option (no max_framebuffer_width);
#   C3 the comment block right above it names R0581 and A6.D7;                              C4 the header sentence names R0581, not R0554 (m-3);
#   C5 the file differs from the base ONLY by the header sentence (two lines), the appended block (one blank line, the comment, the option line) and, for a
#      delivered file, the first comment line and kernel=;                                 C6 every option line of the base is present unchanged.
# --selftest: four mutants of the tree's file (the line removed; 1499; 1000; a second option changed) each fail.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
BASE_COMMIT=f6cf921e
export TMPDIR="${TMPDIR:-/tmp}"
check() {   # $1 file, $2 base file, $3 delivered (0/1); prints [PASS]/[FAIL] lines, returns 0 iff all pass
    python3 -I -B - "$1" "$2" "$3" <<'PY'
import sys, re, difflib
f, b, delivered = sys.argv[1], sys.argv[2], sys.argv[3] == "1"
F = open(f, encoding="utf-8").read().split("\n"); B = open(b, encoding="utf-8").read().split("\n")
ok = True
def chk(c, msg):
    global ok
    print("  [%s] %s" % ("PASS" if c else "FAIL", msg)); ok = ok and c
opt = [i for i, l in enumerate(F) if l == "max_framebuffer_height=1500"]
chk(len(opt) == 1, "C1: max_framebuffer_height=1500 exactly once, uncommented (%d)" % len(opt))
chk(sum(1 for l in F if re.match(r"^\s*max_framebuffer_", l)) == 1, "C2: no other max_framebuffer_* option line (no max_framebuffer_width)")
if opt:
    i = opt[0] - 1; blk = []
    while i >= 0 and F[i].startswith("#"):
        blk.insert(0, F[i]); i -= 1
    t = " ".join(blk)
    chk("R0581" in t and "A6.D7" in t, "C3: the comment block above the line names R0581 and A6.D7")
hdr = " ".join(F[:8])
chk("the last change is R0581's" in hdr and "R0554's" not in hdr, "C4: the header sentence names R0581 (m-3)")
G = list(F)
if delivered:
    if G and G[0].startswith("#") and not B[0] == G[0]:
        G = G[1:]
    G = [l for l in G if not l.startswith("kernel=")]
bb = [l for l in B if not (delivered and l.startswith("kernel="))]
add, rem = [], []
for l in difflib.unified_diff(bb, G, lineterm="", n=0):
    if l.startswith(("---", "+++", "@@")):
        continue
    (add if l.startswith("+") else rem).append(l[1:])
want_rem = ["# each under its own comment; the last change is R0554's (the HDMI mode", "# and the scaler, at the end of the file)."]
hdr_add = ["# each under its own comment; the last change is R0581's (the virtual", "# framebuffer's height, at the end of the file)."]
extra = [l for l in add if l not in hdr_add]
ne = [l for l in extra if l != ""]   # difflib may place the one added blank line before the block or after it
blk_ok = bool(ne) and ne[-1] == "max_framebuffer_height=1500" and all(l.startswith("#") for l in ne[:-1]) and extra.count("") <= 1
chk(rem == want_rem and all(l in add for l in hdr_add) and blk_ok,
    "C5: the only differences from the base are the header sentence and the appended block%s (removed %d, added %d)" % (" (the first comment line and kernel= aside)" if delivered else "", len(rem), len(add)))
bopts = [l for l in B if l and not l.startswith("#") and not (delivered and l.startswith("kernel="))]
chk(all(l in F for l in bopts), "C6: every option line of the base present unchanged (%d)" % len(bopts))
sys.exit(0 if ok else 1)
PY
}
X="$(mktemp -d "${TMPDIR}/r0581_cfg.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
if [ "${1:-}" = --selftest ]; then
    git -C "${ROOT}" show "${BASE_COMMIT}:src/hal/rpi4/config.txt" > "${X}/base.txt" || { echo "[FAIL] cannot read the base config.txt"; exit 2; }
    T="${ROOT}/src/hal/rpi4/config.txt"; rc=0; n=0
    for m in del 1499 1000 other; do
        n=$((n+1))
        case "$m" in
            del) grep -v '^max_framebuffer_height=1500$' "$T" > "${X}/m.txt";;
            1499) sed 's/^max_framebuffer_height=1500$/max_framebuffer_height=1499/' "$T" > "${X}/m.txt";;
            1000) sed 's/^max_framebuffer_height=1500$/max_framebuffer_height=1000/' "$T" > "${X}/m.txt";;
            other) sed 's/^scaling_kernel=8$/scaling_kernel=7/' "$T" > "${X}/m.txt";;
        esac
        if check "${X}/m.txt" "${X}/base.txt" 0 > "${X}/out" 2>&1; then echo "  [FAIL] selftest mutant ${m} PASSED the check"; rc=1; else echo "  [PASS] selftest mutant ${m} fails the check"; fi
    done
    check "$T" "${X}/base.txt" 0 > "${X}/out" 2>&1 && echo "  [PASS] selftest M0: the tree's file passes" || { echo "  [FAIL] selftest M0"; cat "${X}/out"; rc=1; }
    [ "$rc" = 0 ] && echo "check_config_r0581 --selftest: PASS" || echo "check_config_r0581 --selftest: FAIL"; exit "$rc"
fi
F="${1:-${ROOT}/src/hal/rpi4/config.txt}"; DEL=0; [ -n "${1:-}" ] && DEL=1
if [ -n "${2:-}" ]; then cp "$2" "${X}/base.txt"; else git -C "${ROOT}" show "${BASE_COMMIT}:src/hal/rpi4/config.txt" > "${X}/base.txt" || { echo "[FAIL] cannot read the base config.txt"; exit 2; }; fi
echo "=== R0581 check_config_r0581: ${F} ==="
if check "$F" "${X}/base.txt" "$DEL"; then echo "check_config_r0581: PASS"; exit 0; else echo "check_config_r0581: FAIL"; exit 1; fi
