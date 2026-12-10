#!/usr/bin/env bash
#
# check_r0584_off_identity.sh - R0584 C OFF-IDENTITY (ADR-0034 A4; R0578's off_preprocessed_identity_r0578.sh shape, which it does not edit). R0584 adds R0578's AM_CORES_USB_PAD2 blocks
# to the Frozen Reference's am_pointing_model.c and am_pointing_model.h. WITH THE MACRO UNDEFINED, both files must preprocess byte-identical to the Reference before the tenth patch,
# and (--objects) compile to identical objects at -O2 -g0; the new machine's two pointing files must be byte-identical to the base's (R0584 edits neither).
#   (i)  `gcc -std=c17 -E -P`, blank lines removed, Reference header and source, base against tree;
#   (ii) with --objects: the Reference's am_pointing_model.c compiled -O2 -g0 -ffile-prefix-map, base against tree, sha256 equal.
# The tree checked is the working tree; the base is 9d7aecb5 (main where r0584-gate0 branched). Usage: bash check_r0584_off_identity.sh [--objects] [repo-root]
set -u
OBJ=0; [ "${1:-}" = "--objects" ] && { OBJ=1; shift; }
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
GITROOT="${R0584_GIT_ROOT:-${ROOT}}"   # the repository holding the base commit (a mutation scratch copy has no .git)
BASE=9d7aecb5; CC="${CC:-gcc}"; FAIL=0
X="$(mktemp -d "${TMPDIR:-/tmp}/r0584_off.XXXXXX")"; trap 'rm -r "${X}"' EXIT
mkdir -p "${X}/base" "${X}/new"
git -C "${GITROOT}" archive "${BASE}" -- reference/src reference/include src/machine/am_pointing_model.c include/aminds/am_pointing_model.h | tar -x -C "${X}/base" || { echo "  [FAIL] cannot extract ${BASE}"; exit 1; }
( cd "${ROOT}" && tar -c reference/src reference/include src/machine/am_pointing_model.c include/aminds/am_pointing_model.h ) | tar -x -C "${X}/new"
echo "=== R0584 C off-identity: the Reference's pointing model with AM_CORES_USB_PAD2 undefined, against ${BASE} (${CC} $(${CC} -dumpfullversion)) ==="
pp() { "${CC}" -std=c17 -E -P -I "$1/reference/include" "$2" 2>&1 | grep -v '^[[:space:]]*$'; }
for f in reference/src/machine/am_pointing_model.c; do
    a="$(pp "${X}/base" "${X}/base/${f}" | sha256sum)"; b="$(pp "${X}/new" "${X}/new/${f}" | sha256sum)"
    n="$(pp "${X}/new" "${X}/new/${f}" | wc -l)"
    if [ "${a}" = "${b}" ] && [ "${n}" -gt 100 ]; then echo "  [PASS] (i) ${f}: preprocesses to ${BASE}'s text (${a:0:16}, ${n} lines)"
    else echo "  [FAIL] (i) ${f}: the preprocessing with the macro undefined differs from ${BASE}'s or is trivial"; FAIL=1; fi
done
printf '#include "aminds/am_pointing_model.h"\n' > "${X}/i.c"
a="$(pp "${X}/base" "${X}/i.c" | sha256sum)"; b="$(pp "${X}/new" "${X}/i.c" | sha256sum)"; n="$(pp "${X}/new" "${X}/i.c" | wc -l)"
if [ "${a}" = "${b}" ] && [ "${n}" -gt 20 ]; then echo "  [PASS] (i) reference/include/aminds/am_pointing_model.h: preprocesses to ${BASE}'s text (${a:0:16}, ${n} lines)"
else echo "  [FAIL] (i) reference/include/aminds/am_pointing_model.h: differs from ${BASE}'s or is trivial"; FAIL=1; fi
for f in src/machine/am_pointing_model.c include/aminds/am_pointing_model.h; do
    if cmp -s "${X}/base/${f}" "${X}/new/${f}"; then echo "  [PASS] the new machine's ${f} is byte-identical to ${BASE}'s (R0584 edits neither)"
    else echo "  [FAIL] the new machine's ${f} differs from ${BASE}'s"; FAIL=1; fi
done
if [ "${OBJ}" -eq 1 ]; then
    for t in base new; do
        "${CC}" -std=c17 -O2 -g0 -ffile-prefix-map="${X}/${t}"=. -I "${X}/${t}/reference/include" -c "${X}/${t}/reference/src/machine/am_pointing_model.c" -o "${X}/${t}/pm.o" || { echo "  [FAIL] (ii) compile ${t}"; FAIL=1; }
    done
    if [ -f "${X}/base/pm.o" ] && cmp -s "${X}/base/pm.o" "${X}/new/pm.o"; then echo "  [PASS] (ii) the Reference's am_pointing_model.o (-O2 -g0) equals ${BASE}'s ($(sha256sum < "${X}/new/pm.o" | cut -c1-16))"
    else echo "  [FAIL] (ii) the object differs from ${BASE}'s or is missing"; FAIL=1; fi
fi
echo "R0584 C off-identity $([ "${OBJ}" -eq 1 ] && echo '(i)+(ii)' || echo '(i)'): $([ "${FAIL}" -eq 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
