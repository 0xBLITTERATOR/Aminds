#!/usr/bin/env bash
#
# recut_declared_r0591.sh - R0591 Gate 3 (ADR-0016 A3, CC-52, RATIFIED by Francesco 2026-12-14; R0585's recut_declared_r0585.sh, read, not edited).
# Re-cuts R0591's DECLARED PATCHES for THE OFF PREPROCESSED IDENTITY (releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh, CS7):
# src/machine/am_memory.c (the register bank's table row and the decode gate of custom_reg_for_cycle) changes its preprocessing with AM_CORES undefined - the rule is always on, not behind a macro. Cut against 09558f1d's text PLUS
# EVERY EARLIER DECLARED HUNK, in the identity script's order, by applying R0591's own edit (git diff against the base B) to that sequence's copy of each file
# and taking git diff --no-index - so every other byte of the OFF preprocessing is still held (R0583's method).
# Writes releases/R0591_Custom_Mirror/tests/host/declared/<rel with / as __>.patch. It must be RE-CUT in any commit that edits one of the two files.
# Usage: bash recut_declared_r0591.sh [<base commit, default b62b0339: Gate 1's last commit, before any R0591 code>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
B="${1:-b62b0339}"
D="${HERE}/declared"
mkdir -p "${D}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0591_recut.XXXXXX")"
trap 'python3 -I -c "import shutil,sys; p=sys.argv[1]; assert \"/r0591_recut.\" in p; shutil.rmtree(p)" "${X}"' EXIT
mkdir -p "${X}/seq"
git -C "${ROOT}" archive 09558f1d -- src/machine include | tar -x -C "${X}/seq"
# every earlier declared hunk, in the identity script's order (read from the script itself, so the two cannot drift; R0591's own layer excluded)
python3 -I -B - "${ROOT}/releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh" "${ROOT}" > "${X}/seq.list" <<'PY'
import glob, re, sys
t = open(sys.argv[1], encoding="utf-8").read(); root = sys.argv[2]
for m in re.finditer(r'"\$\{ROOT\}"?/?(releases/[A-Za-z0-9_]+/tests/host/declared/[^"\s]+\.patch)', t):
    rel = m.group(1)
    if rel.startswith("releases/R0591_"):
        continue
    for f in sorted(glob.glob(root + "/" + rel)):
        print(f)
PY
[ -s "${X}/seq.list" ] || { echo "no earlier declared hunk was read from the identity script"; exit 1; }
while read -r f; do ( cd "${X}/seq" && git apply "${f}" ) || { echo "the earlier hunk ${f} does not apply to the sequence"; exit 1; }; done < "${X}/seq.list"
echo "the sequence: 09558f1d plus $(wc -l < "${X}/seq.list") earlier declared hunks"
for REL in src/machine/am_memory.c; do
    mkdir -p "${X}/ed/src/machine"
    cp "${X}/seq/${REL}" "${X}/ed/${REL}"
    git -C "${ROOT}" diff "${B}" -- "${REL}" > "${X}/own.patch"
    ( cd "${X}/ed" && patch -p1 -F 0 -s -f < "${X}/own.patch" ) || { echo "${REL}: R0591's own edit does not apply to the sequence's text with zero fuzz"; exit 1; }
    P="${D}/${REL//\//__}.patch"
    ( cd "${X}" && git diff --no-index --abbrev=7 "seq/${REL}" "ed/${REL}" ) | sed -e "s#a/seq/${REL}#a/${REL}#g; s#b/ed/${REL}#b/${REL}#g" > "${P}" || true
    [ -s "${P}" ] || { echo "${REL}: the declared hunk is EMPTY"; exit 1; }
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 $(sha256sum "${P}" | cut -d' ' -f1)"
done
