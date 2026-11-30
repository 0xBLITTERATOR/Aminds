#!/usr/bin/env bash
#
# recut_declared_r0575.sh - R0575: re-cuts R0575's DECLARED PATCHES of src/hal/rpi4/am_fb_rpi4.c and am_fb_rpi4.h (the frozen-view layer, tests/r0542_frozen_view.py's R0575_DECLARED, the EIGHTEENTH layer, the first
# to come off) against the base B = 770167b9 (main after R0573's merge, which carries R0572's and R0573's), as R0573's was cut ("git diff --abbrev=7 against B's text"), writes them to
# releases/R0575_Menu_Frame/tests/host/declared/src__hal__rpi4__am_fb_rpi4.{c,h}.patch and prints the sha256 that R0575_DECLARED reads as its pin. R0575's edits of these two files are NOT under an option (the panel's
# constants and the frame's draw), so the earlier releases' structure checks (R0567's, R0568's), which compare them with their own bases, need them reverse-applied first. It must be RE-CUT in any commit that edits either file,
# and the pin moves with it. With --pin it also rewrites the pins in tests/r0542_frozen_view.py. Usage: bash recut_declared_r0575.sh [--pin] [<base commit, default 770167b9>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-770167b9}"
mkdir -p "${HERE}/declared"
for ext in c h; do
    P="${HERE}/declared/src__hal__rpi4__am_fb_rpi4.${ext}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "src/hal/rpi4/am_fb_rpi4.${ext}" > "${P}"
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${S}" "${ext}" <<'PY'
import re, sys
p, s, ext = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0575_DECLARED\s*=\s*\{[^}]*"src/hal/rpi4/am_fb_rpi4\.%s":\s*")[0-9a-f]{64}(")' % ext, r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0575_DECLARED's pin for am_fb_rpi4.%s is not in %s" % (ext, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written")
PY
    fi
done
