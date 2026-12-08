#!/usr/bin/env bash
#
# recut_declared_r0583.sh - R0583 Gate 3 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; specs/neon_paths.md revision 4;
# Amends rows 4 and 16; R0582's recut_declared_r0582.sh and R0580's method, read, not edited). Model in force: Opus 5.5.
# Re-cuts R0583's DECLARED PATCHES, two layers:
#   (1) THE FROZEN VIEW (tests/r0542_frozen_view.py's R0583_DECLARED, the TWENTY-FIFTH layer, the first to come off): src/hal/rpi4/CMakeLists.txt, the one file
#       R0583 edits that a frozen-view reader reads - "git diff --abbrev=7 against the base B" (67965c5d, R0583's base after its merge of origin/main).
#   (2) THE OFF PREPROCESSED IDENTITY (releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh, CS7; R0580's method): src/machine/am_denise.c
#       (den_spr_step_scalar: STEP 1 and STEP 2 moved verbatim; den_sprites' #else branch calls it) and src/machine/am_paula.c (am_pa_coef.h's include, the
#       tables written from its macros, pa_tap_scalar, the TAP branch's #else call) change their preprocessing with AM_CORES and AM_SIMD_NEON undefined, and
#       am_paula.c now includes src/machine/am_pa_coef.h, so the new header is declared too (a new-file patch: without it the base's am_paula.c would not
#       preprocess). Cut against 09558f1d's text PLUS EVERY EARLIER DECLARED HUNK, in the identity script's order, by applying R0583's own edit (git diff
#       against B) to that sequence's copy of each file and taking git diff --no-index - so every other byte of the OFF preprocessing is still held.
# Writes releases/R0583_NEON_Paths/tests/host/declared/<rel with / as __>.patch and prints the sha256 the frozen-view pin reads. It must be RE-CUT in any
# commit that edits one of the four files. With --pin it also rewrites the frozen-view pin in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0583.sh [--pin] [<base commit, default 67965c5d>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-67965c5d}"
D="${HERE}/declared"
mkdir -p "${D}"
# ---- (1) the frozen view
REL=src/hal/rpi4/CMakeLists.txt
P="${D}/${REL//\//__}.patch"
git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
[ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0583 edit against ${B})"; exit 1; }
S="$(sha256sum "${P}" | cut -d' ' -f1)"
echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
if [ "${PIN}" = 1 ]; then
    python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0583_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0583_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
fi
# ---- (2) the OFF preprocessed identity
X="$(mktemp -d "${TMPDIR:-/tmp}/r0583_recut.XXXXXX")"
trap 'python3 -I -c "import shutil,sys; p=sys.argv[1]; assert \"/r0583_recut.\" in p; shutil.rmtree(p)" "${X}"' EXIT
mkdir -p "${X}/seq"
git -C "${ROOT}" archive 09558f1d -- src/machine include | tar -x -C "${X}/seq"
# every earlier declared hunk, in the identity script's order (read from the script itself, so the two cannot drift; R0583's own layer excluded)
python3 -I -B - "${ROOT}/releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh" "${ROOT}" > "${X}/seq.list" <<'PY'
import glob, re, sys
t = open(sys.argv[1], encoding="utf-8").read(); root = sys.argv[2]
for m in re.finditer(r'"\$\{ROOT\}"?/?(releases/[A-Za-z0-9_]+/tests/host/declared/[^"\s]+\.patch)', t):
    rel = m.group(1)
    if rel.startswith("releases/R0583_"):
        continue
    for f in sorted(glob.glob(root + "/" + rel)):
        print(f)
PY
[ -s "${X}/seq.list" ] || { echo "no earlier declared hunk was read from the identity script"; exit 1; }
while read -r f; do ( cd "${X}/seq" && git apply "${f}" ) || { echo "the earlier hunk ${f} does not apply to the sequence"; exit 1; }; done < "${X}/seq.list"
echo "the sequence: 09558f1d plus $(wc -l < "${X}/seq.list") earlier declared hunks"
for REL in src/machine/am_denise.c src/machine/am_paula.c; do
    mkdir -p "${X}/ed/src/machine"
    cp "${X}/seq/${REL}" "${X}/ed/${REL}"
    git -C "${ROOT}" diff "${B}" -- "${REL}" > "${X}/own.patch"
    ( cd "${X}/ed" && patch -p1 -F 0 -s -f < "${X}/own.patch" ) || { echo "${REL}: R0583's own edit does not apply to the sequence's text with zero fuzz"; exit 1; }
    P="${D}/${REL//\//__}.patch"
    ( cd "${X}" && git diff --no-index --abbrev=7 "seq/${REL}" "ed/${REL}" ) | sed -e "s#a/seq/${REL}#a/${REL}#g; s#b/ed/${REL}#b/${REL}#g" > "${P}" || true
    [ -s "${P}" ] || { echo "${REL}: the declared hunk is EMPTY"; exit 1; }
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 $(sha256sum "${P}" | cut -d' ' -f1)"
done
REL=src/machine/am_pa_coef.h
P="${D}/${REL//\//__}.patch"
git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
if [ ! -s "${P}" ]; then   # not yet committed: the working tree's file as a new-file patch
    ( cd "${ROOT}" && git diff --no-index --abbrev=7 /dev/null "${REL}" ) | sed -e "s#b/${REL}#b/${REL}#g" > "${P}" || true
fi
[ -s "${P}" ] || { echo "${REL}: the new-file patch is EMPTY"; exit 1; }
echo "${P}: new file, sha256 $(sha256sum "${P}" | cut -d' ' -f1)"
