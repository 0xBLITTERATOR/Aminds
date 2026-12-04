#!/usr/bin/env bash
#
# recut_declared_r0578.sh - R0578 (ADR-0090 Amendment A7, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.8 (a); a copy of R0577's
# recut_declared_r0577.sh for ONE file, which it does not edit): re-cuts R0578's DECLARED PATCH - the frozen-view layer, tests/r0542_frozen_view.py's R0578_DECLARED, the TWENTY-FIRST layer, the first
# to come off - of the ONE file R0578 edits outside the macro: src/hal/rpi4/CMakeLists.txt (the option AMINDS_USB_PAD2, its computed default, the refusal R0578-1, the macro on every unit, the banner
# token), against the base B = 16762947 (main at Gate 3's start), "git diff --abbrev=7 against B's text", writes it to releases/R0578_USB_Two_Players/tests/host/declared/<rel with / as __>.patch and
# prints the sha256 the pin reads. It must be RE-CUT in any commit that edits the file (the R0572-R0577 rule). With --pin it also rewrites the pin in tests/r0542_frozen_view.py.
# The C and header files need NO layer: every R0578 line in them is under AM_CORES_USB_PAD2, which begins AM_CORES and is resolved OFF (TP-3.1).
# Usage: bash recut_declared_r0578.sh [--pin] [<base commit, default 16762947>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-16762947}"
mkdir -p "${HERE}/declared"
for REL in src/hal/rpi4/CMakeLists.txt; do
    P="${HERE}/declared/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0578 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0578_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0578_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
