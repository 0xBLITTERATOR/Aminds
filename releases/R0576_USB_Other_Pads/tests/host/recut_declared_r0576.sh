#!/usr/bin/env bash
#
# recut_declared_r0576.sh - R0576 (a copy of R0574's recut_declared_r0574.sh, which it does not edit): re-cuts R0576's DECLARED PATCH of the board CMakeLists (the frozen-view layer, tests/r0542_frozen_view.py's R0576_DECLARED, the NINETEENTH layer, the
# first to come off) against the base B = 365e22b7 (main after R0574's merge: Gate 3's base, which carries R0574's), as R0574's was cut ("git diff --abbrev=7 against B's text"), writes it to
# releases/R0576_USB_Other_Pads/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch and prints the sha256 that R0576_DECLARED, check_cores_default.sh's CD1 and the structure check read as its pin.
# It must be RE-CUT in any commit that edits src/hal/rpi4/CMakeLists.txt, and the pin moves with it (R0572, R0573 and R0574 rule). With --pin it also rewrites the pin in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0576.sh [--pin] [<base commit, default 365e22b7>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-365e22b7}"
P="${HERE}/declared/src__hal__rpi4__CMakeLists.txt.patch"
mkdir -p "${HERE}/declared"
git -C "${ROOT}" diff --abbrev=7 "${B}" -- src/hal/rpi4/CMakeLists.txt > "${P}"
S="$(sha256sum "${P}" | cut -d' ' -f1)"
echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
if [ "${PIN}" = 1 ]; then
    python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${S}" <<'PY'
import re, sys
p, s = sys.argv[1], sys.argv[2]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0576_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*")[0-9a-f]{64}(")', r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0576_DECLARED's pin is not in %s" % p)
open(p, "w", encoding="utf-8").write(n[0]); print("pin written")
PY
fi
