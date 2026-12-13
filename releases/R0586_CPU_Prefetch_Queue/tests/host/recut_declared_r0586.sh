#!/usr/bin/env bash
#
# recut_declared_r0586.sh - R0586 Gate 3 (ADR-0035 A1, CC-51, RATIFIED by Francesco 2026-12-12; R0585's recut_declared_r0585.sh, read, not edited).
# Re-cuts R0586's DECLARED PATCHES for THE OFF PREPROCESSED IDENTITY (releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh, CS7):
# src/machine/am_cpu.c (the held words), include/aminds/am_cpu.h (the three members) and src/machine/am_machine.c (the members hashed in line_barrier's group 2)
# change their preprocessing with AM_CORES undefined - the rule is always on, not behind a macro. Cut against 09558f1d's text PLUS EVERY EARLIER DECLARED HUNK,
# in the identity script's order, by applying R0586's own edit (git diff against the base B) to that sequence's copy of each file and taking git diff
# --no-index - so every other byte of the OFF preprocessing is still held (R0583's method).
# Writes releases/R0586_CPU_Prefetch_Queue/tests/host/declared/<rel with / as __>.patch. It must be RE-CUT in any commit that edits one of the three files.
# ALSO (R0583's recut_declared_r0583.sh section (1), read, not edited) THE FROZEN VIEW (tests/r0542_frozen_view.py's R0586_DECLARED, the TWENTY-SIXTH layer,
# the first to come off): src/hal/rpi4/main.c and src/hal/rpi4/mmu.h, the two files R0586 edits that a frozen-view reader reads (the OFF size assertion
# re-stated at the measured 1,486,112 with its history line, mmu.h's annotation; ADR-0054 D5's measured figure, not under an option) - "git diff
# --abbrev=7 against the base B". With --pin it also rewrites the frozen-view pins in tests/r0542_frozen_view.py. It must be RE-CUT in any commit
# that edits either file.
# [R0586's merge of main, 2026-12-13 (R0587 merged first, 65bf8d65): R0586_DECLARED is now the TWENTY-SEVENTH layer, still the first to come off; R0587's
#  (config.txt only) is the twenty-sixth. R0587 edits neither main.c nor mmu.h: the pins do not move.]
# Usage: bash recut_declared_r0586.sh [--pin] [<base commit, default 0a8c220d: the merge of main into r0586-gate0, before any R0586 code>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-0a8c220d}"
D="${HERE}/declared"
mkdir -p "${D}"
# ---- (1) the frozen view
for REL in src/hal/rpi4/main.c src/hal/rpi4/mmu.h; do
    P="${D}/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0586 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0586_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0586_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
# ---- (2) the OFF preprocessed identity
X="$(mktemp -d "${TMPDIR:-/tmp}/r0586_recut.XXXXXX")"
trap 'python3 -I -c "import shutil,sys; p=sys.argv[1]; assert \"/r0586_recut.\" in p; shutil.rmtree(p)" "${X}"' EXIT
mkdir -p "${X}/seq"
git -C "${ROOT}" archive 09558f1d -- src/machine include | tar -x -C "${X}/seq"
# every earlier declared hunk, in the identity script's order (read from the script itself, so the two cannot drift; R0586's own layer excluded)
python3 -I -B - "${ROOT}/releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh" "${ROOT}" > "${X}/seq.list" <<'PY'
import glob, re, sys
t = open(sys.argv[1], encoding="utf-8").read(); root = sys.argv[2]
for m in re.finditer(r'"\$\{ROOT\}"?/?(releases/[A-Za-z0-9_]+/tests/host/declared/[^"\s]+\.patch)', t):
    rel = m.group(1)
    if rel.startswith("releases/R0586_"):
        continue
    for f in sorted(glob.glob(root + "/" + rel)):
        print(f)
PY
[ -s "${X}/seq.list" ] || { echo "no earlier declared hunk was read from the identity script"; exit 1; }
while read -r f; do ( cd "${X}/seq" && git apply "${f}" ) || { echo "the earlier hunk ${f} does not apply to the sequence"; exit 1; }; done < "${X}/seq.list"
echo "the sequence: 09558f1d plus $(wc -l < "${X}/seq.list") earlier declared hunks"
# [Gate 3's return (docs/gate3_record.txt section 30): src/machine/am_memory.c joins - the queue peeks' even-address storage fast paths. Was the three files.]
for REL in src/machine/am_cpu.c src/machine/am_machine.c include/aminds/am_cpu.h src/machine/am_memory.c; do
    mkdir -p "${X}/ed/$(dirname "${REL}")"
    cp "${X}/seq/${REL}" "${X}/ed/${REL}"
    git -C "${ROOT}" diff "${B}" -- "${REL}" > "${X}/own.patch"
    ( cd "${X}/ed" && patch -p1 -F 0 -s -f < "${X}/own.patch" ) || { echo "${REL}: R0586's own edit does not apply to the sequence's text with zero fuzz"; exit 1; }
    P="${D}/${REL//\//__}.patch"
    ( cd "${X}" && git diff --no-index --abbrev=7 "seq/${REL}" "ed/${REL}" ) | sed -e "s#a/seq/${REL}#a/${REL}#g; s#b/ed/${REL}#b/${REL}#g" > "${P}" || true
    [ -s "${P}" ] || { echo "${REL}: the declared hunk is EMPTY"; exit 1; }
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 $(sha256sum "${P}" | cut -d' ' -f1)"
done
