#!/usr/bin/env bash
#
# recut_declared_r0577.sh - R0577 (ADR-0090 Amendment A6, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md section 7 items 1-2, 16.2;
# a copy of R0576's recut_declared_r0576.sh, which it does not edit): re-cuts R0577's DECLARED PATCHES - the frozen-view layer, tests/r0542_frozen_view.py's R0577_DECLARED, the TWENTIETH layer, the first
# to come off - of the TWO files R0577 edits: src/hal/rpi4/CMakeLists.txt (the computed defaults of the four USB options, the drives' deny term gone, R0572-1 deleted, R0568-2 and R0568-4 widened, the
# comments) and src/hal/rpi4/main.c (the one call usb0_status_field() in the no-flip branch of the status line, DS-5.9; SPEC 7 item 2, C-3: the declared-patch chain is pinned with zero fuzz and the hunk
# sits next to R0568's own AM_CORES_USB hunk), against the base B = 68bfb0a5 (main after R0576's merge: Gate 3's base), "git diff --abbrev=7 against B's text", writes them to
# releases/R0577_USB_Default_Switch/tests/host/declared/<rel with / as __>.patch and prints the sha256 each pin reads. It must be RE-CUT in any commit that edits either file (the R0572-R0576 rule).
# With --pin it also rewrites the two pins in tests/r0542_frozen_view.py.
# Usage: bash recut_declared_r0577.sh [--pin] [<base commit, default 68bfb0a5>]
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(git -C "${HERE}" rev-parse --show-toplevel)"
PIN=0; [ "${1:-}" = "--pin" ] && { PIN=1; shift; }
B="${1:-68bfb0a5}"
mkdir -p "${HERE}/declared"
for REL in src/hal/rpi4/CMakeLists.txt src/hal/rpi4/main.c; do
    P="${HERE}/declared/${REL//\//__}.patch"
    git -C "${ROOT}" diff --abbrev=7 "${B}" -- "${REL}" > "${P}"
    [ -s "${P}" ] || { echo "${REL}: the patch is EMPTY (no R0577 edit against ${B})"; exit 1; }
    S="$(sha256sum "${P}" | cut -d' ' -f1)"
    echo "${P}: $(grep -c '^@@' "${P}") hunks, sha256 ${S}"
    if [ "${PIN}" = 1 ]; then
        python3 -I -B - "${ROOT}/tests/r0542_frozen_view.py" "${REL}" "${S}" <<'PY'
import re, sys
p, rel, s = sys.argv[1], sys.argv[2], sys.argv[3]
t = open(p, encoding="utf-8").read()
n = re.subn(r'(R0577_DECLARED\s*=\s*\{[^}]*"%s":\s*")[0-9a-f]{64}(")' % re.escape(rel), r"\g<1>%s\g<2>" % s, t)
if n[1] != 1: sys.exit("R0577_DECLARED's pin for %s is not in %s" % (rel, p))
open(p, "w", encoding="utf-8").write(n[0]); print("pin written for " + rel)
PY
    fi
done
