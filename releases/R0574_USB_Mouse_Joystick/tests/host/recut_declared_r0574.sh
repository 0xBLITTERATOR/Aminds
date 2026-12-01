#!/usr/bin/env bash
#
# recut_declared_r0574.sh - R0574: re-cuts R0574's DECLARED PATCH of the board CMakeLists (the frozen-view layer, tests/r0542_frozen_view.py's R0574_DECLARED, the EIGHTEENTH layer, the
# first to come off) against the base B = 770167b9 (Gate 3's base, which carries R0572's), as R0572's was cut ("git diff --abbrev=7 against B's text"), writes it to
# releases/R0574_USB_Mouse_Joystick/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch and prints the sha256 that R0574_DECLARED, check_cores_default.sh's CD1 and the structure check read as its pin.
# It must be RE-CUT in any commit that edits src/hal/rpi4/CMakeLists.txt, and the pin moves with it (R0572 and R0573 rule). With --pin it also rewrites the pin in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0574.sh [--pin] [<base commit, default 770167b9>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-770167b9}"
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
n = re.subn(r'(R0574_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/CMakeLists.txt":\s*")[0-9a-f]{64}(")', r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0574_DECLARED's pin is not in %s" % p)
open(p, "w", encoding="utf-8").write(n[0]); print("pin written")
PY
fi
