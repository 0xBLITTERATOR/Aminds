#!/usr/bin/env bash
#
# recut_declared_r0589.sh - R0589 Gate 3 (ADR-0095, RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; specs/unpaced_capacity.md revision 2, AU-1, F6; ADR-0078 D7.2 /
# R-FLIP-DECL, one more layer; R0583's recut_declared_r0583.sh part (1), read, not edited). Model in force: Opus 5.5.
# Re-cuts R0589's ONE declared patch: THE FROZEN VIEW (tests/r0542_frozen_view.py's R0589_DECLARED, the TWENTY-EIGHTH layer, the first to come off): src/hal/rpi4/CMakeLists.txt,
# the one file R0589 edits that a frozen-view reader reads - "git diff --abbrev=7 against the base B" (2c89f06c, main at R0589's branch point). main.c needs NO layer: its one edit
# is under #ifdef AM_CORES_UNPACED, which the frozen view's mechanism (1) resolves OFF (F6; check_r0589_structure.py U4). No src/machine file is edited, so there is no OFF
# preprocessed-identity hunk. Writes releases/R0589_Unpaced_Capacity/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch and prints its sha256; it must be RE-CUT in any commit
# that edits the file (and B moves to the merged main when main is merged in). With --pin it also rewrites the pin in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0589.sh [--pin] [<base commit, default 2c89f06c>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-2c89f06c}"
D="${HERE}/declared"
mkdir -p "${D}"
REL=src/hal/rpi4/CMakeLists.txt
P="${D}/${REL//\//__}.patch"
git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
[ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0589 edit against ${B})"; exit 1; }
S="$(sha256sum "${P}" | cut -d' ' -f1)"
echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
if [ "${PIN}" = 1 ]; then
    python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0589_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0589_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
fi
